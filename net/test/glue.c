// The network without a kernel: a library has functions with these names, and a program ends by itself when it goes wrong.
#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <poll.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>
#if defined(__APPLE__)
#include <sys/random.h>
#endif

// Connections begin with a number that nobody can guess. Here it is one that starts over at 0 after 4096 bytes.
static int soon_over(void *to, size_t size) {
    const uint32_t number = 0xfffff000;
    memcpy(to, &number, size < sizeof number ? size : sizeof number);
    return 0;
}

// Nothing that this test sends may leave the host. Who asks a name server gets to the test's own socket for UDP instead.
static struct sockaddr_in own;
static int only_here(int f, const struct sockaddr *to, socklen_t size) {
    if (to->sa_family == AF_UNIX) return connect(f, to, size);
    struct sockaddr_in a = {0};
    if (to->sa_family == AF_INET) memcpy(&a, to, sizeof a);
    if (a.sin_port == htons(53)) return connect(f, (struct sockaddr *)&own, sizeof own);
    if (a.sin_addr.s_addr != htonl(INADDR_LOOPBACK)) { fprintf(stderr, "wrong: this test must not reach other hosts\n"); exit(9); }
    return connect(f, to, size);
}

// How many times as fast the clock goes.
static int speed(void) { const char *n = getenv("SPEED"); return n ? atoi(n) : 1; }
static int clock_of_test(clockid_t c, struct timespec *t) {
    int error = clock_gettime(c, t);
    uint64_t ns = ((uint64_t)t->tv_sec * 1000000000 + (uint64_t)t->tv_nsec) * (uint64_t)speed();
    t->tv_sec = (time_t)(ns / 1000000000);
    t->tv_nsec = (long)(ns % 1000000000);
    return error;
}

// How often the network has looked whether there is something to do.
static _Atomic uint32_t looks;
static int counted(struct pollfd *all, nfds_t n, int ms) { looks++; return poll(all, n, ms > 0 ? (ms + speed() - 1) / speed() : ms); }
uint32_t wasm2blood_test_looks(void) { return looks; }

// There is no translator in this test. Count the first-payload notification.
static uint32_t boot_replies;
void wasm2blood_boot_code(void) { boot_replies++; }
uint32_t wasm2blood_test_boot_replies(void) { return boot_replies; }

// When the guest is switched off, the network cannot send any more.
static _Atomic int gone;
static ssize_t until_gone(int f, const void *from, size_t size, int flags) {
    if (gone) { errno = EPIPE; return -1; }
    return send(f, from, size, flags);
}

#define getentropy soon_over
#define send until_gone
#define clock_gettime clock_of_test
#define poll counted
#define connect only_here
#define NAMES_FROM "nameserver 192.0.2.1\n"
#include "../../machine/net.c"
#undef clock_gettime
#undef send
#undef connect
#undef poll
int32_t net_last_trap_code(void) { return 0; }
const char *net_last_trap_msg(void) { return ""; }

// A socket for UDP at a port of 127.0.0.1 that gives back whatever it gets.
int32_t wasm2blood_test_datagrams(uint32_t port) {
    own = (struct sockaddr_in){.sin_family = AF_INET, .sin_port = htons((uint16_t)port), .sin_addr.s_addr = htonl(INADDR_LOOPBACK)};
    int f = socket(AF_INET, SOCK_DGRAM, 0);
    if (f < 0 || bind(f, (struct sockaddr *)&own, sizeof own)) return -1;
    quiet(f);
    return f;
}
void wasm2blood_test_return(int32_t f) {
    static uint8_t some[65536];
    struct sockaddr_in a;
    socklen_t size = sizeof a;
    ssize_t n = recvfrom(f, some, sizeof some, 0, (struct sockaddr *)&a, &size);
    if (n >= 0) sendto(f, some, (size_t)n, 0, (struct sockaddr *)&a, size);
}

// Where the network tells the kernel of interrupts. The kernel is made for one processor: it reads the word and then writes 0 there,
// and the processor may do that later than what comes next. Here it is always as late as can be.
static uint32_t word;
static int late;
static void now_zero(void) { if (late) __atomic_store_n(&word, 0, __ATOMIC_RELAXED); late = 0; }
// The interrupts that have come since the last time.
uint32_t wasm2blood_test_interrupts(void) {
    now_zero();
    wasm2blood_net_interrupts(&word);
    uint32_t there = __atomic_load_n(&word, __ATOMIC_RELAXED);
    late = there != 0;
    return there;
}
void wasm2blood_test_wait(uint64_t ns) {
    for (uint64_t end = wasm2blood_net_host_now() + 3000; late && wasm2blood_net_host_now() < end;) {}
    now_zero();
    wasm2blood_net_wait(ns, 0);
}

// A Unix socket at LINUX_VSOCK with `_port` behind it, as somebody who wants to hear from the guest makes it.
int32_t wasm2blood_test_listen_at(uint32_t port) {
    struct sockaddr_un a = {.sun_family = AF_UNIX};
    snprintf(a.sun_path, sizeof a.sun_path, "%s_%u", getenv("LINUX_VSOCK"), port);
    unlink(a.sun_path);
    int f = socket(AF_UNIX, SOCK_STREAM, 0);
    if (f < 0 || bind(f, (struct sockaddr *)&a, sizeof a) || listen(f, 64)) return -1;
    quiet(f);
    return f;
}

// Somebody on the host who begins late to take what comes at a socket, and takes it slowly.
static struct taker { pthread_t thread; int f; uint8_t *all; size_t size; } takers[4];
static void *take(void *which) {
    struct taker *t = which;
    const struct timespec late = {0, 100000000}, pause = {0, 200000};
    nanosleep(&late, NULL);
    for (int quiet = 0; quiet < 2000 && t->size < 1 << 25; nanosleep(&pause, NULL)) {
        ssize_t n = recv(t->f, t->all + t->size, 32768, 0);
        if (n > 0) t->size += (size_t)n;
        if (n == 0 || (n < 0 && errno != EAGAIN)) break;
        quiet = n < 0 && gone ? quiet + 1 : 0;
    }
    return NULL;
}
void wasm2blood_test_take(uint32_t k, int32_t f) {
    takers[k] = (struct taker){.f = f, .all = malloc((1 << 25) + 32768)};
    if (!takers[k].all || pthread_create(&takers[k].thread, NULL, take, &takers[k])) abort();
}
// All that it has taken in the end.
uint64_t wasm2blood_test_taken(uint32_t k, uint8_t *to, size_t size) {
    pthread_join(takers[k].thread, NULL);
    memcpy(to, takers[k].all, takers[k].size < size ? takers[k].size : size);
    return takers[k].size;
}
void wasm2blood_test_leave(void) { wasm2blood_net_leave(); gone = 1; }
