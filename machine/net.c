// Between the kernel, the network and AF_VSOCK in `net/`, and the sockets of the host. What these do is written there, in Blood. It
// runs in a thread. Frames and packets go between that one and the kernel through rings, and each side wakes the other only if it
// sleeps.
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>
#if defined(__APPLE__)
#include <sys/random.h>
#endif

#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif
#ifndef MAP_NORESERVE
#define MAP_NORESERVE 0
#endif

void wasm2blood_net_work(void);
int32_t net_last_trap_code(void);
const char *net_last_trap_msg(void);

enum { SLOTS = 256, LARGEST = 65536 + 64, IRQ_NET = 2, IRQ_VSOCK = 6, SECOND = 1000000000 };
enum { NETWORK = 1, VSOCK = 2, HEAD = 44 };

typedef struct { uint32_t size; uint8_t frame[LARGEST]; } slot;
// Who fills it moves `head`, who empties it moves `tail`.
typedef struct { _Atomic uint32_t head, tail; slot at[SLOTS]; } ring;
typedef struct { int read, write; _Atomic int asleep; } sleeper;

// Of frames, and of packets.
typedef struct { ring from_guest, to_guest; _Atomic int full; } way; // `full`: there was more for the guest than fits.
static way *frames, *packets;
static sleeper network = {-1, -1, 0}, kernel = {-1, -1, 0}, end = {-1, -1, 0};
static _Atomic int leaving, asked; // The guest is switched off, and the network has not seen that yet.
static _Atomic uint64_t passed; // How many bytes the host has taken.
static _Atomic(uint32_t *) interrupts;
static uint32_t unsaid; // The interrupts that the network has not told of yet,
static _Atomic uint32_t raised; // and those that the kernel's thread has not put there yet.
static _Atomic int refused; // The kernel has a packet that did not fit.
static _Atomic uint32_t largest = LARGEST; // The largest packet that it takes.
static const char *words, *vsock;
static pid_t live_owner;

// A local SAVE request is handed from the network thread to the CPU.
// No socket is serviced and no device can modify RAM during the copy.
// The network owns the client descriptor until the CPU drops this lock.
static struct {
    pthread_mutex_t lock;
    pthread_cond_t done;
    int client;
    char token[17];
} checkpoint = {PTHREAD_MUTEX_INITIALIZER, PTHREAD_COND_INITIALIZER, -1, {0}};

static _Noreturn void fail(const char *what, const char *why) { fprintf(stderr, "network: %s: %s\n", what, why); exit(7); }

static void quiet(int f) { fcntl(f, F_SETFL, fcntl(f, F_GETFL) | O_NONBLOCK); fcntl(f, F_SETFD, FD_CLOEXEC); }

static void sleeps(sleeper *s) {
    int both[2];
    if (pipe(both)) fail("pipe", strerror(errno));
    quiet(both[0]);
    quiet(both[1]);
    s->read = both[0];
    s->write = both[1];
}

static void wake(sleeper *s) {
    atomic_thread_fence(memory_order_seq_cst); // What this side has written is there before it looks whether the other one sleeps.
    if (atomic_exchange(&s->asleep, 0)) { ssize_t n = write(s->write, "", 1); (void)n; }
}

static void awake(sleeper *s) {
    char some[64];
    atomic_store(&s->asleep, 0);
    while (read(s->read, some, sizeof some) > 0) {}
}

// The place for the next frame, or NULL if there is none.
static slot *room(ring *r) {
    uint32_t head = atomic_load_explicit(&r->head, memory_order_relaxed);
    return head - atomic_load_explicit(&r->tail, memory_order_acquire) < SLOTS ? &r->at[head % SLOTS] : NULL;
}
static void push(ring *r) { atomic_store_explicit(&r->head, atomic_load_explicit(&r->head, memory_order_relaxed) + 1, memory_order_release); }

// The oldest frame, or NULL.
static slot *oldest(ring *r) {
    uint32_t tail = atomic_load_explicit(&r->tail, memory_order_relaxed);
    return tail != atomic_load_explicit(&r->head, memory_order_acquire) ? &r->at[tail % SLOTS] : NULL;
}
static void pop(ring *r) { atomic_store_explicit(&r->tail, atomic_load_explicit(&r->tail, memory_order_relaxed) + 1, memory_order_release); }

// What the network calls, in its thread.

static uint64_t next(way *w, uint8_t *to, size_t size) {
    slot *s = oldest(&w->from_guest);
    if (!s) return 0;
    uint32_t n = s->size < size ? s->size : (uint32_t)size;
    memcpy(to, s->frame, n);
    pop(&w->from_guest);
    return n;
}

static bool fits(way *w) {
    if (room(&w->to_guest)) return true;
    atomic_store(&w->full, 1);
    return false;
}

static bool put(ring *r, const uint8_t *head, size_t head_size, const uint8_t *data, size_t size) {
    slot *s = room(r);
    if (!s || head_size + size > LARGEST) return false;
    memcpy(s->frame, head, head_size);
    memcpy(s->frame + head_size, data, size);
    s->size = (uint32_t)(head_size + size);
    push(r);
    return true;
}

static bool give(way *w, uint32_t irq, const uint8_t *frame, size_t size) {
    if (!fits(w) || !put(&w->to_guest, frame, 0, frame, size)) return false;
    unsaid |= 1u << irq;
    return true;
}

uint64_t wasm2blood_net_host_next(uint8_t *to, size_t size) { return next(frames, to, size); }
bool wasm2blood_net_host_room(void) { return fits(frames); }
bool wasm2blood_net_host_give(const uint8_t *frame, size_t size) { return give(frames, IRQ_NET, frame, size); }

uint64_t wasm2blood_net_host_next_packet(uint8_t *to, size_t size) { return next(packets, to, size); }
bool wasm2blood_net_host_room_for_packet(void) { return fits(packets); }
bool wasm2blood_net_host_give_packet(const uint8_t *packet, size_t size) { return give(packets, IRQ_VSOCK, packet, size); }
uint32_t wasm2blood_net_host_largest_packet(void) { return atomic_load(&largest); }

static bool goes_on(way *w) { return oldest(&w->from_guest) || (atomic_load(&w->full) && room(&w->to_guest)); }
static void went_on(way *w) { if (room(&w->to_guest)) atomic_store(&w->full, 0); }

static int queued(void) {
    return oldest(&frames->to_guest) || oldest(&packets->to_guest) ||
           oldest(&frames->from_guest) || oldest(&packets->from_guest) || atomic_load(&refused);
}

void wasm2blood_net_host_checkpoint(int fd, const uint8_t *token, size_t size) {
    uint32_t *word = atomic_load(&interrupts);
    if (!word || !getenv("LINUX_LIVE") || size != 16) return;
    for (size_t i = 0; i < size; ++i)
        if (!(token[i] >= '0' && token[i] <= '9') && !(token[i] >= 'a' && token[i] <= 'f')) return;
    if (unsaid || queued()) { send(fd, "B", 1, MSG_NOSIGNAL); return; }
    pthread_mutex_lock(&checkpoint.lock);
    memcpy(checkpoint.token, token, size);
    checkpoint.client = fd;
    const uint32_t request = 1u << 8; // IRQ_SNAPSHOT
    atomic_fetch_or(&raised, request);
    __atomic_fetch_or(word, request, __ATOMIC_SEQ_CST);
    wake(&kernel);
    struct timespec until;
    clock_gettime(CLOCK_REALTIME, &until);
    until.tv_sec += 10;
    while (checkpoint.client >= 0) {
        if (pthread_cond_timedwait(&checkpoint.done, &checkpoint.lock, &until) && checkpoint.client >= 0) {
            checkpoint.client = -1;
            send(fd, "T", 1, MSG_NOSIGNAL);
        }
    }
    pthread_mutex_unlock(&checkpoint.lock);
}

// A successful call holds the network lock until checkpoint_done.
int wasm2blood_checkpoint_take(char token[17]) {
    pthread_mutex_lock(&checkpoint.lock);
    int fd = checkpoint.client;
    if (fd < 0) { pthread_mutex_unlock(&checkpoint.lock); return -1; }
    memcpy(token, checkpoint.token, 17);
    // A task may have written a packet on its way to the park point.
    if (queued()) token[0] = 0;
    return fd;
}

void wasm2blood_checkpoint_done(void) {
    checkpoint.client = -1;
    pthread_cond_signal(&checkpoint.done);
    pthread_mutex_unlock(&checkpoint.lock);
}

// Waits for the sockets in `all`, for frames, and for room for some if there was none. The first place in `all` is for this.
int32_t wasm2blood_net_host_wait(struct pollfd *all, size_t n, int32_t ms) {
    // A killed relay must not leave a machine holding disks or ports.
    // A regular shutdown is initiated by the relay after guest unmount.
    if (live_owner) {
        if (getppid() != live_owner) _exit(125);
        if (ms < 0 || ms > 1000) ms = 1000;
    }
    if (room(&packets->from_guest) && atomic_exchange(&refused, 0)) unsaid |= 1u << IRQ_VSOCK; // The kernel tries again then.
    if (unsaid) {
        uint32_t *word = atomic_load(&interrupts);
        atomic_fetch_or(&raised, unsaid);
        if (word) __atomic_fetch_or(word, unsaid, __ATOMIC_SEQ_CST); // The guest's program stops for it, if one runs.
        wake(&kernel);
        unsaid = 0;
    }
    all[0] = (struct pollfd){network.read, POLLIN, 0};
    atomic_store(&network.asleep, 1);
    atomic_thread_fence(memory_order_seq_cst);
    int ready = goes_on(frames) || goes_on(packets) || atomic_load(&refused) || atomic_exchange(&asked, 0);
    int found = poll(all, (nfds_t)n, ready ? 0 : ms);
    awake(&network);
    went_on(frames);
    went_on(packets);
    return found;
}

uint64_t wasm2blood_net_host_now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (uint64_t)t.tv_sec * SECOND + (uint64_t)t.tv_nsec; }
uint32_t wasm2blood_net_host_random(void) { uint32_t v; if (getentropy(&v, 4)) abort(); return v; }

static uint64_t text(const char *from, uint8_t *to, size_t size) {
    size_t n = strlen(from);
    if (n > size) n = size;
    memcpy(to, from, n);
    return n;
}
uint64_t wasm2blood_net_host_words(uint8_t *to, size_t size) { return text(words, to, size); }
uint64_t wasm2blood_net_host_vsock(uint8_t *to, size_t size) { return text(vsock, to, size); }
void wasm2blood_net_host_refuse(const uint8_t *why, size_t size) { fprintf(stderr, "network: %.*s\n", (int)size, (const char *)why); exit(7); }

// What the host says about its own name servers.
uint64_t wasm2blood_net_host_names(uint8_t *to, size_t size) {
#if defined(NAMES_FROM)
    return text(NAMES_FROM, to, size); // For the test.
#endif
    int f = open("/etc/resolv.conf", O_RDONLY | O_CLOEXEC);
    ssize_t n = f < 0 ? 0 : read(f, to, size);
    if (f >= 0) close(f);
    return n < 0 ? 0 : (uint64_t)n;
}

enum { REFUSED = -1, UNREACHABLE = -2, LATER = -1, GONE = -2 };
static int why(int error) { return error == EHOSTUNREACH || error == ENETUNREACH ? UNREACHABLE : REFUSED; }

static void prepare(int f) {
    int yes = 1;
    quiet(f);
    setsockopt(f, IPPROTO_TCP, TCP_NODELAY, &yes, sizeof yes);
#if defined(SO_NOSIGPIPE)
    setsockopt(f, SOL_SOCKET, SO_NOSIGPIPE, &yes, sizeof yes);
#endif
}

// A socket that is connected to `port` at `name`, or at `address` if there is no name, or will be: `outcome` says it. `kind` is the
// number of the protocol in IP.
int32_t wasm2blood_net_host_open(uint32_t kind, uint32_t address, uint32_t port, const uint8_t *name, size_t size) {
    struct sockaddr_in a = {.sin_family = AF_INET, .sin_port = htons((uint16_t)port), .sin_addr.s_addr = htonl(address)};
    struct sockaddr_in6 b = {.sin6_family = AF_INET6, .sin6_port = htons((uint16_t)port)};
    char spelled[INET6_ADDRSTRLEN] = {0};
    int six = 0;
    if (size) {
        if (size >= sizeof spelled) return REFUSED;
        memcpy(spelled, name, size);
        if (inet_pton(AF_INET, spelled, &a.sin_addr) != 1 && !(six = inet_pton(AF_INET6, spelled, &b.sin6_addr) == 1)) return REFUSED;
    }
    int f = socket(six ? AF_INET6 : AF_INET, kind == IPPROTO_TCP ? SOCK_STREAM : SOCK_DGRAM, kind == IPPROTO_ICMP ? IPPROTO_ICMP : 0);
    if (f < 0) return REFUSED;
    if (kind == IPPROTO_TCP) prepare(f); else quiet(f);
    if (!connect(f, six ? (struct sockaddr *)&b : (struct sockaddr *)&a, six ? sizeof b : sizeof a) || errno == EINPROGRESS) return f;
    int answer = why(errno);
    close(f);
    return answer;
}

int32_t wasm2blood_net_host_outcome(int32_t f) {
    int error = 0;
    socklen_t size = sizeof error;
    if (getsockopt(f, SOL_SOCKET, SO_ERROR, &error, &size)) error = errno;
    return error ? why(error) : 0;
}

// Private two-CPU diagnostic. Observe direction changes on the
// forwarded socket without seeing the input or output buffer.
uint64_t wasm2blood_plug_turn(uint32_t);
static int listener = -1, observed = -1, turns_fd = -1, position, full_clients;
static char ops_path[4096];
static uint64_t marks[9][32];
static void mark_turn(int f, int direction) {
    if (f != observed || f < 0 || position >= 9 || (position & 1) != direction) return;
    struct timespec t;
    uint64_t *v = marks[position++];
    v[0] = wasm2blood_net_host_now();
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &t);
    v[1] = t.tv_sec * UINT64_C(1000000000) + t.tv_nsec;
    for (unsigned k = 0; k < 6; ++k) v[2 + k] = wasm2blood_plug_turn(k);
    for (unsigned k = 0; k < 24; ++k)
        v[8 + k] = wasm2blood_plug_turn(6 + 2 * k) + wasm2blood_plug_turn(7 + 2 * k);
    if (position == 9) {
        for (int i = 0; i < 9; i++) {
            uint64_t *a = marks[i];
            if (dprintf(turns_fd, "%d", i) < 0) abort();
            for (int c = 0; c < 32; c++)
                if (dprintf(turns_fd, " %llu", (unsigned long long)a[c]) < 0) abort();
            if (dprintf(turns_fd, "\n") < 0) abort();
        }
        if (ops_path[0] && full_clients < 2) {
            int ofd = open(ops_path, O_CREAT | O_WRONLY | O_APPEND, 0600);
            if (ofd >= 0) {
                for (unsigned k = 0; k < 32; k++) {
                    uint64_t cnt = wasm2blood_plug_turn(101 + 2 * k);
                    if (!cnt) break;
                    uint64_t ke = wasm2blood_plug_turn(100 + 2 * k);
                    if (dprintf(ofd, "c%d %08x %u %llu\n", full_clients, (unsigned)(ke >> 32), (unsigned)(ke & 0xffffffffu),
                        (unsigned long long)cnt) < 0) break;
                }
                close(ofd);
            }
        }
        full_clients++;
    }
}

int32_t wasm2blood_net_host_listen(uint32_t port) {
    struct sockaddr_in a = {.sin_family = AF_INET, .sin_port = htons((uint16_t)port), .sin_addr.s_addr = htonl(INADDR_LOOPBACK)};
    int f = socket(AF_INET, SOCK_STREAM, 0), yes = 1;
    if (f < 0) return REFUSED;
    quiet(f);
    if (setsockopt(f, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes) || bind(f, (struct sockaddr *)&a, sizeof a) || listen(f, 64)) { close(f); return REFUSED; }
    const char *range = getenv("LINUX_JIT_RANGE");
    if (range && turns_fd < 0) {
        char path[4096];
        if (snprintf(path, sizeof path, "%s.turns", range) >= (int)sizeof path) abort();
        if (snprintf(ops_path, sizeof ops_path, "%s.ops", range) >= (int)sizeof ops_path) abort();
        turns_fd = open(path, O_CREAT | O_WRONLY | O_EXCL, 0600);
        if (turns_fd < 0) abort();
        listener = f;
    }
    return f;
}

int32_t wasm2blood_net_host_accept(int32_t f) {
    int one = accept(f, NULL, NULL);
    if (one >= 0) prepare(one);
    if (one >= 0 && f == listener) {
        position = 0;
        observed = one;
        wasm2blood_plug_turn(99);
        mark_turn(one, 0);
    }
    return one;
}

static bool local(struct sockaddr_un *a, const uint8_t *path, size_t size) {
    memset(a, 0, sizeof *a);
    a->sun_family = AF_UNIX;
    if (size >= sizeof a->sun_path) return false;
    memcpy(a->sun_path, path, size);
    return true;
}

int32_t wasm2blood_net_host_open_at(const uint8_t *path, size_t size) {
    struct sockaddr_un a;
    int f = local(&a, path, size) ? socket(AF_UNIX, SOCK_STREAM, 0) : -1;
    if (f < 0) return REFUSED;
    prepare(f);
    if (!connect(f, (struct sockaddr *)&a, sizeof a)) return f;
    close(f);
    return REFUSED;
}

static struct sockaddr_un here;
static void leave(void) { unlink(here.sun_path); }

int32_t wasm2blood_net_host_listen_at(const uint8_t *path, size_t size) {
    struct stat s;
    int f = local(&here, path, size) ? socket(AF_UNIX, SOCK_STREAM, 0) : -1;
    if (f < 0) return REFUSED;
    quiet(f);
    // A machine that was killed leaves its socket behind, at which nobody listens any more.
    if (!lstat(here.sun_path, &s) && S_ISSOCK(s.st_mode)) {
        int other = wasm2blood_net_host_open_at(path, size);
        if (other >= 0) close(other);
        else if (errno == ECONNREFUSED) unlink(here.sun_path);
    }
    if (bind(f, (struct sockaddr *)&here, sizeof here) || listen(f, 64)) { close(f); return REFUSED; }
    atexit(leave);
    return f;
}

static int64_t moved(ssize_t n) { return n >= 0 ? n : errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR ? LATER : GONE; }
int64_t wasm2blood_net_host_send(int32_t f, const uint8_t *from, size_t size) {
    ssize_t n = send(f, from, size, MSG_NOSIGNAL);
    if (n > 0) mark_turn(f, 0);
    if (n > 0) atomic_fetch_add_explicit(&passed, (uint64_t)n, memory_order_relaxed);
    return n < 0 && (errno == EMSGSIZE || errno == ENOBUFS) ? LATER : moved(n); // The host cannot send it, but nothing has ended.
}
int64_t wasm2blood_net_host_recv(int32_t f, uint8_t *to, size_t size) {
    ssize_t n = recv(f, to, size, 0);
    if (n > 0) mark_turn(f, 1);
    return moved(n);
}
void wasm2blood_net_host_finish(int32_t f) { shutdown(f, SHUT_WR); }
// `at_once`: the other end learns that this was not the regular end.
void wasm2blood_net_host_close(int32_t f, bool at_once) {
    if (f == observed) observed = -1;
    struct linger now = {1, 0};
    if (at_once) setsockopt(f, SOL_SOCKET, SO_LINGER, &now, sizeof now);
    close(f);
}

// Whether the guest is switched off, and nothing that it has sent waits in the rings any more.
bool wasm2blood_net_host_leaving(void) { return atomic_load(&leaving) && !oldest(&frames->from_guest) && !oldest(&packets->from_guest); }
void wasm2blood_net_host_left(void) { if (atomic_exchange(&leaving, 0)) { ssize_t n = write(end.write, "", 1); (void)n; } }

static void *work(void *nothing) {
    wasm2blood_net_work();
    fprintf(stderr, "network: it has stopped: %s\n", net_last_trap_code() ? net_last_trap_msg() : "it returned");
    return nothing;
}

// What the kernel calls.

static int wanted(void) {
    words = getenv("LINUX_NET");
    vsock = getenv("LINUX_VSOCK");
    if (!words) words = "";
    if (!vsock) vsock = "";
    return (*words ? NETWORK : 0) | (*vsock ? VSOCK : 0);
}

/// What a snapshot has to know: what of this the machine is to have, and what its kernel said about it.
void wasm2blood_net_known(uint64_t known[2]) { known[0] = (uint64_t)wanted(); known[1] = atomic_load(&largest); }
/// The machine goes on from a snapshot that knows this. False: it was made for another one.
int wasm2blood_net_again(const uint64_t known[2]) { atomic_store(&largest, (uint32_t)known[1]); return known[0] == (uint64_t)wanted(); }

/// Which of the network and AF_VSOCK the machine has. The first time, that starts them.
int wasm2blood_net(void) {
    static int on = -1;
    if (on >= 0) return on;
    on = wanted();
    if (!on) return 0;
    if (getenv("LINUX_LIVE")) {
        const char *owner = getenv("LINUX_LIVE_OWNER");
        if (!owner || (live_owner = (pid_t)strtol(owner, NULL, 10)) <= 0 || live_owner != getppid())
            fail("live container", "missing session owner");
    }
    sleeps(&network);
    sleeps(&kernel);
    sleeps(&end);
    frames = mmap(NULL, 2 * sizeof *frames, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON | MAP_NORESERVE, -1, 0);
    if (frames == MAP_FAILED) fail("memory", strerror(errno));
    packets = frames + 1;
    pthread_t thread;
    if (pthread_create(&thread, NULL, work, NULL)) fail("thread", strerror(errno));
    return on;
}

#if defined(BLOOD_SHARED)
// The network never retains a pointer into shared Wasm memory. A Blood
// worker takes the pending bits and posts them under the RAM lock.
int32_t wasm2blood_next_irq(void) {
    struct pollfd p = {kernel.read, POLLIN, 0};
    for (;;) {
        atomic_store(&kernel.asleep, 1);
        if (!atomic_load(&raised)) poll(&p, 1, -1);
        awake(&kernel);
        uint32_t bits = atomic_exchange(&raised, 0);
        if (bits) return (int32_t)bits;
    }
}

// CPU 0 also waits for interrupts from other CPUs, even without a network.
// Remember a notification arriving between its guest check and pselect.
static sleeper idle;
static _Atomic int signalled;

void wasm2blood_idle_init(void) { sleeps(&idle); }

void wasm2blood_wake_idle(void) {
    atomic_store(&signalled, 1);
    wake(&idle);
}

void wasm2blood_idle_wait(uint64_t ns, int input) {
    const struct timespec t = {(time_t)(ns / SECOND), (long)(ns % SECOND)};
    fd_set in;
    FD_ZERO(&in);
    FD_SET(idle.read, &in);
    if (input) FD_SET(0, &in);
    atomic_store(&idle.asleep, 1);
    if (!atomic_exchange(&signalled, 0))
        pselect(idle.read + 1, &in, NULL, NULL, ns / SECOND < 1000000 ? &t : NULL, NULL);
    awake(&idle);
}
#endif

/// Puts the interrupts into `word`, where the kernel looks for them. This is for the kernel's thread, before the first program of the
/// guest, whenever one stops, and when the kernel sleeps: it is made for one processor and takes them with a load and a store of 0.
/// When that 0 arrives, one that another thread has written there in the meantime is lost, and maybe nothing else ever comes.
void wasm2blood_net_interrupts(uint32_t *word) {
    if (!atomic_load_explicit(&interrupts, memory_order_relaxed)) atomic_store(&interrupts, word);
    if (atomic_load_explicit(&raised, memory_order_relaxed)) __atomic_fetch_or(word, atomic_exchange(&raised, 0), __ATOMIC_SEQ_CST);
}

/// The guest is switched off. It believes that what waits here has arrived. So that goes on first, unless the host takes nothing for
/// two seconds.
void wasm2blood_net_leave(void) {
    if (!frames) return;
    struct pollfd left = {end.read, POLLIN, 0};
    uint64_t before = atomic_load(&passed), since = wasm2blood_net_host_now();
    atomic_store(&leaving, 1);
    atomic_store(&asked, 1);
    wake(&network);
    while (poll(&left, 1, 100) == 0) {
        uint64_t now = wasm2blood_net_host_now(), all = atomic_load(&passed);
        if (all != before) { before = all; since = now; }
        if (now - since > 2 * (uint64_t)SECOND) return;
    }
}

/// Waits for `ns`, or until there is an interrupt or, with `input`, something to read from the console.
void wasm2blood_net_wait(uint64_t ns, int input) {
    const struct timespec t = {(time_t)(ns / SECOND), (long)(ns % SECOND)};
    uint32_t *word = atomic_load(&interrupts);
    fd_set in;
    FD_ZERO(&in);
    FD_SET(kernel.read, &in);
    if (input) FD_SET(0, &in);
    atomic_store(&kernel.asleep, 1);
    atomic_thread_fence(memory_order_seq_cst);
    if (!word || !(atomic_load(&raised) | __atomic_load_n(word, __ATOMIC_SEQ_CST))) pselect(kernel.read + 1, &in, NULL, NULL, ns / SECOND < 1000000 ? &t : NULL, NULL);
    awake(&kernel);
    if (word) wasm2blood_net_interrupts(word);
}

int64_t wasm2blood_net_init(uint8_t *m, size_t len, uint64_t mac) {
    static const uint8_t own[6] = {0x52, 0x54, 0, 0x12, 0x34, 0x56}; // As in net/packet.blood.
    if (!(wasm2blood_net() & NETWORK)) return -1;
    if (mac > len || len - mac < sizeof own) abort();
    memcpy(m + mac, own, sizeof own);
    return 0;
}

int64_t wasm2blood_net_send(uint8_t *m, size_t len, uint64_t at, uint64_t size) {
    if (at > len || size > len - at) abort();
    // Without room it is lost, as may happen in any other network.
    if (wasm2blood_net() && put(&frames->from_guest, m, 0, m + at, size)) wake(&network);
    return (int64_t)size;
}

static uint32_t waiting(way *w) { slot *s = oldest(&w->to_guest); return s ? s->size : 0; }

static uint32_t hand_over(way *w, uint8_t *m, size_t len, uint64_t at, uint64_t most) {
    slot *s = oldest(&w->to_guest);
    if (!s) return 0;
    uint32_t size = s->size, n = size < most ? size : (uint32_t)most;
    if (at) { // Otherwise the kernel does not want it.
        if (at > len || n > len - at) abort();
        memcpy(m + at, s->frame, n);
    }
    pop(&w->to_guest);
    atomic_thread_fence(memory_order_seq_cst); // Either the network finds the room, or this finds that it waits for some.
    if (atomic_load(&w->full)) wake(&network);
    return size;
}

int64_t wasm2blood_net_rx_len(void) { return wasm2blood_net() ? waiting(frames) : 0; }
int64_t wasm2blood_net_recv(uint8_t *m, size_t len, uint64_t at, uint64_t most) { return wasm2blood_net() ? hand_over(frames, m, len, at, most) : 0; }

int32_t wasm2blood_vsock_init(uint32_t guest, uint32_t most) {
    if (!(wasm2blood_net() & VSOCK) || most <= HEAD) return -19; // No such device.
    (void)guest; // It is always 3.
    if (most < LARGEST) atomic_store(&largest, most);
    return 0;
}

// The head and the data are apart. Not 0: there is no room, and the kernel tries again after an interrupt.
int32_t wasm2blood_vsock_send(uint8_t *m, size_t len, uint64_t head, uint64_t data, uint32_t size) {
    if (head > len || HEAD > len - head || data > len || size > len - data || size > LARGEST - HEAD || !wasm2blood_net()) abort();
    // The first nonempty reply in a container comes from the mount session.
    // No image command has run yet.
    static int replied;
    if (!replied && size) {
        extern void wasm2blood_boot_code(void);
        replied = 1;
        wasm2blood_boot_code();
    }
    ring *r = &packets->from_guest;
    if (!put(r, m + head, HEAD, m + data, size)) {
        atomic_store(&refused, 1);
        wake(&network);
        return -11;
    }
    wake(&network);
    return 0;
}

int32_t wasm2blood_vsock_rx_len(void) { return wasm2blood_net() ? (int32_t)waiting(packets) : 0; }
int32_t wasm2blood_vsock_recv(uint8_t *m, size_t len, uint64_t at, uint32_t most) { return wasm2blood_net() ? (int32_t)hand_over(packets, m, len, at, most) : 0; }
