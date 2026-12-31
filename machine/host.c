// What the kernel asks of its host: a console, clocks, random numbers, its initramfs, and waiting.
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#if defined(__APPLE__)
#include <sys/random.h>
#endif
#if defined(__linux__)
#define ALL_AT_ONCE MAP_POPULATE
#else
#define ALL_AT_ONCE 0
#endif

enum { OK = 0, AGAIN = 6, BADF = 8, INVAL = 28, NOENT = 44, NOTDIR = 54, ROFS = 69 };
enum { PREOPEN = 3, INITRD = 4 };

static const uint8_t *initrd, *image;
#if defined(BLOOD_SHARED)
// A processor may poll a private copy of the subscriptions while a
// second one reads the console or changes the initramfs descriptor.
static size_t initrd_size, prefix_size;
static _Atomic size_t initrd_at;
static _Atomic int initrd_open, input_ended;
#else
static size_t initrd_size, initrd_at, prefix_size;
static int initrd_open, input_ended;
#endif
// The initramfs of unkernel turns random addresses off, so that programs find the code again that was translated for earlier ones.
// `norandmaps` does that for the program that turns them off, too. `kw.aslr=1` in place of it turns them on.
static const char *args[2] = {"vmlinux", "console=hvc0 rdinit=/init norandmaps"};
uint64_t wasm2blood_start;
#define start wasm2blood_start
int wasm2blood_restoring(void), wasm2blood_ask_snapshot(uint8_t *m);
void wasm2blood_stamp(const char *what), wasm2blood_stamps(void), wasm2blood_event(const char *what, uint64_t since, uint64_t wanted, const uint8_t *text, size_t size);
int wasm2blood_timing(void), wasm2blood_learning(void);
void wasm2blood_learn(void), wasm2blood_leave_code(void), wasm2blood_output(void);
extern int wasm2blood_watching;
int wasm2blood_net(void);
void wasm2blood_net_leave(void);
void wasm2blood_net_wait(uint64_t ns, int input);
void wasm2blood_idle_wait(uint64_t ns, int input);
uint64_t wasm2blood_now(void);

static uint32_t get32(const uint8_t *p) { uint32_t v; memcpy(&v, p, 4); return v; }
static uint64_t get64(const uint8_t *p) { uint64_t v; memcpy(&v, p, 8); return v; }
static void put32(uint8_t *p, uint32_t v) { memcpy(p, &v, 4); }
static void put64(uint8_t *p, uint64_t v) { memcpy(p, &v, 8); }

// The kernel sizes guest RAM from memory.size. Memory has already been
// reserved up to the Wasm maximum. Only the initial visible page count changes.
int32_t wasm2blood_memory_pages(void) {
    const char *value = getenv("LINUX_MEMORY_MIB");
    if (!value || !*value) return 4096;
    char *end;
    unsigned long mib = strtoul(value, &end, 10);
    if (*end || mib < 128 || mib > 4095) {
        fprintf(stderr, "LINUX_MEMORY_MIB must be between 128 and 4095\n");
        exit(2);
    }
    return (int32_t)(mib * 16);
}

static uint64_t now(clockid_t id) {
    struct timespec t;
    clock_gettime(id, &t);
    return (uint64_t)t.tv_sec * 1000000000u + (uint64_t)t.tv_nsec;
}

static uint64_t clock_ns(int32_t id) { return id == 0 ? now(CLOCK_REALTIME) : now(CLOCK_MONOTONIC) - start; }

// This part of a file is not needed any more. The system may have the memory; it reads the file again if it is, after all.
static void drop(const uint8_t *from, const uint8_t *to) {
    uintptr_t page = (uintptr_t)sysconf(_SC_PAGESIZE), a = ((uintptr_t)from + page - 1) & -page, b = (uintptr_t)to & -page;
    if (b > a) madvise((void *)a, b - a, MADV_DONTNEED);
}

__attribute__((constructor)) static void begin(void) {
    start = now(CLOCK_MONOTONIC);
    wasm2blood_stamp("program");
    if (wasm2blood_restoring()) return;
    if (getenv("LINUX_CMDLINE")) args[1] = getenv("LINUX_CMDLINE");
    const char *path = getenv("LINUX_INITRD");
    int f = open(path ? path : "initrd", O_RDONLY | O_CLOEXEC);
    struct stat s;
    if (f < 0) return;
    if (!fstat(f, &s) && s.st_size) {
        void *p = mmap(NULL, (size_t)s.st_size, PROT_READ, MAP_PRIVATE | ALL_AT_ONCE, f, 0);
        if (p != MAP_FAILED) { initrd = p; initrd_size = (size_t)s.st_size; }
    }
    close(f);
    prefix_size = initrd_size;
    // The harness has already checked this exact open file. Its name may
    // have been replaced in the store since then. Never reopen it by name.
    const char *part = getenv("LINUX_IMAGE_FD");
    if (!part || !*part) return;
    if ((part[0] != '3' && part[0] != '4') || part[1] != ':' || !initrd) exit(2);
    f = part[0] - '0';
    char *end;
    unsigned long size = strtoul(part + 2, &end, 10);
    if (*end || !size || size > (512u << 20) || size > SIZE_MAX - prefix_size ||
        fstat(f, &s) || !S_ISREG(s.st_mode) || s.st_size != (off_t)size) exit(2);
    image = mmap(NULL, size, PROT_READ, MAP_PRIVATE | ALL_AT_ONCE, f, 0);
    close(f);
    if (image == MAP_FAILED) exit(2);
    initrd_size += size;
}

// The kernel's data, as the harness has written it: how many pieces there are, the address and the size of each, and then all of
// them. The program has them as bytes, not as the text that they are in the kernel's source.
__asm__(
#if defined(__APPLE__)
    ".section __TEXT,__const\n.globl _wasm2blood_pieces\n.p2align 14\n_wasm2blood_pieces:\n"
#else
    ".section .rodata.pieces,\"a\",%progbits\n.globl wasm2blood_pieces\n.p2align 14\nwasm2blood_pieces:\n"
#endif
    ".incbin \"data\"\n.text\n");
extern const uint8_t wasm2blood_pieces[];

void wasm2blood_data(uint8_t *m, size_t len) {
    uint64_t n = get64(wasm2blood_pieces);
    const uint8_t *piece = wasm2blood_pieces + 8, *from = piece + 16 * n;
    for (; n; n--, piece += 16) {
        uint64_t at = get64(piece), size = get64(piece + 8);
        if (at > len || size > len - at) abort();
        memcpy(m + at, from, size);
        from += size;
    }
    drop(wasm2blood_pieces, from);
    wasm2blood_stamp("data");
}

int32_t wasm2blood_args_sizes_get(uint8_t *m, size_t len, uint32_t count, uint32_t size) {
    put32(m + count, 2);
    put32(m + size, (uint32_t)(strlen(args[0]) + strlen(args[1]) + 2));
    return OK;
}

int32_t wasm2blood_args_get(uint8_t *m, size_t len, uint32_t argv, uint32_t buf) {
    for (int i = 0; i < 2; i++) {
        put32(m + argv + 4 * i, buf);
        strcpy((char *)m + buf, args[i]);
        buf += (uint32_t)strlen(args[i]) + 1;
    }
    return OK;
}

int32_t wasm2blood_clock_time_get(uint8_t *m, size_t len, int32_t id, uint32_t out) {
    if (id < 0 || id > 3) return INVAL;
    put64(m + out, clock_ns(id));
    return OK;
}

int32_t wasm2blood_random_get(uint8_t *m, size_t len, uint32_t buf, uint32_t n) {
    while (n) {
        uint32_t part = n < 256 ? n : 256;
        uint8_t bytes[256];
        if (getentropy(bytes, part)) abort();
        memcpy(m + buf, bytes, part);
        buf += part;
        n -= part;
    }
    return OK;
}

static void put_out(int fd, const uint8_t *p, size_t left) {
    while (left) {
        ssize_t w = write(fd, p, left);
        if (w < 0) { if (errno == EINTR || errno == EAGAIN) continue; break; }
        p += w;
        left -= (size_t)w;
    }
}

// The kernel echoes its input byte by byte, and every write wakes who reads it, which takes longer than all that the kernel does for
// the line. So output waits here until its line is complete, a program goes on, or the kernel has nothing to do.
#if defined(BLOOD_SHARED)
// Polling and shutdown can run outside the shared memory lock. Leave no
// process-wide buffer for another processor to flush concurrently.
void wasm2blood_flush_output(void) {}
#else
static uint8_t line[256];
static uint32_t held;
void wasm2blood_flush_output(void) {
    if (!held) return;
    put_out(1, line, held);
    held = 0;
}
#endif

int32_t wasm2blood_fd_write(uint8_t *m, size_t len, int32_t fd, uint32_t iovs, uint32_t n, uint32_t written) {
    if (fd != 1 && fd != 2) return BADF;
    wasm2blood_stamp("output");
    uint32_t total = 0;
    for (uint32_t i = 0; i < n; i++) {
        const uint8_t *p = m + get32(m + iovs + 8 * i);
        uint32_t size = get32(m + iovs + 8 * i + 4);
        if (!size) continue;
        total += size;
        uint64_t since = wasm2blood_timing() ? wasm2blood_now() : 0;
#if defined(BLOOD_SHARED)
        put_out(fd, p, size);
#else
        if (fd != 1 || size > sizeof line - held) wasm2blood_flush_output();
        if (fd != 1 || size > sizeof line) put_out(fd, p, size);
        else {
            memcpy(line + held, p, size);
            held += size;
            if (p[size - 1] == '\n') wasm2blood_flush_output();
        }
#endif
        if (since) wasm2blood_event("write", since, 0, p, size);
    }
    put32(m + written, total);
    if (wasm2blood_watching && total) wasm2blood_output();
    return OK;
}

static int input_ready(int ms) {
    struct pollfd p = {0, POLLIN, 0};
    if (input_ended) p.fd = -1;
    return poll(&p, 1, ms) > 0 && !input_ended;
}

int32_t wasm2blood_fd_read(uint8_t *m, size_t len, int32_t fd, uint32_t iovs, uint32_t n, uint32_t nread) {
    uint32_t total = 0;
    if (fd != 0 && !(fd == INITRD && initrd_open)) return BADF;
    for (uint32_t i = 0; i < n; i++) {
        uint8_t *to = m + get32(m + iovs + 8 * i);
        uint32_t size = get32(m + iovs + 8 * i + 4), got = 0;
        if (fd == 0) {
            if (size && input_ready(0)) {
                // Not directly: the system does not write to a page that has a guard (cpu.c).
                uint8_t part[4096];
                ssize_t r = read(0, part, size < sizeof part ? size : sizeof part);
                if (r > 0) memcpy(to, part, (size_t)r);
                if (wasm2blood_timing()) wasm2blood_event("read", wasm2blood_now(), 0, to, r > 0 ? (size_t)r : 0);
                if (r <= 0) input_ended = 1; else got = (uint32_t)r;
            }
        } else {
            got = initrd_size - initrd_at < size ? (uint32_t)(initrd_size - initrd_at) : size;
            // The guest sees a single archive even if a read straddles
            // the boundary between the fresh prefix and the user image.
            size_t first = initrd_at < prefix_size ? prefix_size - initrd_at : 0;
            if (first > got) first = got;
            if (first) memcpy(to, initrd + initrd_at, first);
            if (first < got) memcpy(to + first, image + (initrd_at + first - prefix_size), got - first);
            initrd_at += got;
        }
        total += got;
        if (got < size) break;
    }
    if (fd == 0 && total == 0 && n) return AGAIN;
    put32(m + nread, total);
    return OK;
}

int32_t wasm2blood_fd_close(int32_t fd) {
    if (fd != INITRD || !initrd_open) return BADF;
    wasm2blood_stamp("loaded");
    initrd_open = 0;
    drop(initrd, initrd + prefix_size);
    if (image) drop(image, image + (initrd_size - prefix_size));
    return OK;
}

int32_t wasm2blood_fd_filestat_get(uint8_t *m, size_t len, int32_t fd, uint32_t buf) {
    if (fd < 0 || fd > INITRD || (fd == INITRD && !initrd_open)) return BADF;
    memset(m + buf, 0, 64);
    m[buf + 16] = fd < PREOPEN ? 2 : fd == PREOPEN ? 3 : 4;
    put64(m + buf + 24, 1);
    put64(m + buf + 32, fd == INITRD ? initrd_size : 0);
    return OK;
}

int32_t wasm2blood_fd_prestat_get(uint8_t *m, size_t len, int32_t fd, uint32_t buf) {
    if (fd != PREOPEN) return BADF;
    put32(m + buf, 0);
    put32(m + buf + 4, 1);
    return OK;
}

int32_t wasm2blood_path_open(uint8_t *m, size_t len, int32_t dir, uint32_t path, uint32_t size, int32_t flags, uint32_t opened) {
    if (dir != PREOPEN) return dir >= 0 && dir <= INITRD ? NOTDIR : BADF;
    if (flags & (1 | 8)) return ROFS;
    const char *p = (const char *)m + path;
    while (size) {
        if (*p == '/') { p++; size--; } else if (size >= 2 && p[0] == '.' && p[1] == '/') { p += 2; size -= 2; } else break;
    }
    if (!initrd || size != 6 || memcmp(p, "initrd", 6)) return NOENT;
    if (flags & 2) return NOTDIR;
    wasm2blood_stamp("initrd");
    initrd_open = 1;
    initrd_at = 0;
    put32(m + opened, INITRD);
    return OK;
}

// The events of the `n` subscriptions that are ready. `wait` becomes the time to the next one, in ns.
static uint32_t ready(uint8_t *m, uint32_t in, uint32_t out, uint32_t n, uint64_t *deadlines, uint64_t *wait) {
    uint32_t found = 0;
    *wait = UINT64_MAX;
    for (uint32_t i = 0; i < n; i++) {
        uint8_t *s = m + in + 48 * i;
        uint64_t user = get64(s), bytes = 0;
        uint8_t kind = s[8];
        uint16_t error = 0;
        if (kind == 0) {
            uint64_t t = clock_ns((int32_t)get32(s + 16));
            if (t < deadlines[i]) {
                if (deadlines[i] - t < *wait) *wait = deadlines[i] - t;
                continue;
            }
        } else {
            uint32_t fd = get32(s + 16);
            if (kind == 1 && fd == 0) {
                if (!input_ready(0)) continue;
                bytes = 1;
            } else if (kind == 1 && fd == INITRD && initrd_open) {
                bytes = initrd_size - initrd_at;
            } else if (!(kind == 2 && (fd == 1 || fd == 2))) {
                error = BADF;
            }
        }
        uint8_t *e = m + out + 32 * found++;
        memset(e, 0, 32);
        put64(e, user);
        memcpy(e + 8, &error, 2);
        e[10] = kind;
        put64(e + 16, bytes);
    }
    return found;
}

int32_t wasm2blood_poll_oneoff(uint8_t *m, size_t len, uint32_t in, uint32_t out, uint32_t n, uint32_t nevents) {
    uint64_t deadlines[64], wait;
    if (n == 0 || n > 64) return INVAL;
    int input = 0;
    for (uint32_t i = 0; i < n; i++) {
        uint8_t *s = m + in + 48 * i;
        uint16_t flags;
        memcpy(&flags, s + 40, 2);
        deadlines[i] = s[8] ? 0 : get64(s + 24) + (flags & 1 ? 0 : clock_ns((int32_t)get32(s + 16)));
        if (s[8] == 1 && get32(s + 16) == 0) input = 1;
    }
    uint32_t found = ready(m, in, out, n, deadlines, &wait);
    if (!found) wasm2blood_flush_output();
    if (!found && input_ended && wait > 1000000 && wasm2blood_learning()) wasm2blood_learn();
    if (!found && input_ended && wait > 20000000 && wasm2blood_ask_snapshot(m)) found = 0;
    else if (!found) {
#if defined(BLOOD_SHARED)
        // Other CPUs can post an interrupt even with no devices attached.
        wasm2blood_idle_wait(wait, input && !input_ended);
#else
        if (wait == UINT64_MAX && (!input || input_ended) && !wasm2blood_net()) { fprintf(stderr, "the kernel waits for something that cannot come\n"); exit(3); }
        // Whole milliseconds for poll, the rest with nanosleep, so that short timers stay short. Input that the kernel
        // does not wait for may be there already, and must not end this.
        uint64_t since = wasm2blood_timing() ? wasm2blood_now() : 0;
        if (wasm2blood_net()) wasm2blood_net_wait(wait, input && !input_ended);
        else if (wait >= 1000000 && input) input_ready(wait == UINT64_MAX ? -1 : wait / 1000000 > 1000000 ? 1000000 : (int)(wait / 1000000));
        else { struct timespec t = {(time_t)(wait / 1000000000), (long)(wait % 1000000000)}; nanosleep(&t, NULL); }
        if (since) wasm2blood_event(input ? "input" : "wait", since, wait, NULL, 0);
#endif
        found = ready(m, in, out, n, deadlines, &wait);
    }
    put32(m + nevents, found);
    return OK;
}

void wasm2blood_proc_exit(int32_t code) {
    wasm2blood_flush_output();
    wasm2blood_net_leave();
    if (wasm2blood_learning()) wasm2blood_learn();
    wasm2blood_leave_code();
    wasm2blood_stamps();
    exit(code);
}

void wasm2blood_dump_stacktrace(uint8_t *m, size_t len, uint64_t buf, uint64_t max) {
    if (max) m[buf] = 0;
}
