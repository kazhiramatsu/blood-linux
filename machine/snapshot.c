// A kernel that has booted, kept in a file, and started again from there.
//
// LINUX_SAVE names the file to write: the kernel boots, takes its console input to the end, and is written when it has
// nothing left to do. LINUX_SNAPSHOT names one to go on from. Its pages are mapped, not read, so that a machine costs what
// it touches. The code that the translator made for the guest is kept behind the pages.
//
// A machine that goes on writes to the same pages every time, and to get each one by a fault of its own is slow. So a new
// snapshot is tried once: that machine gets an empty line, or what LINUX_TRY says. When it comes to rest or ends, it notes
// which pages it has written, puts the code that it has translated into the snapshot, and is thrown away. All later ones get
// these pages at once.
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include "kernel_id.h" // KERNEL_ID, GLOBALS

#ifndef MAP_NORESERVE
#define MAP_NORESERVE 0
#endif

enum { PAGE = 4096, PART = 16384, HEAD = 65536, RUNS = 2000, NEAR = 32, SPANS = 1800 };
enum { IRQ_SNAPSHOT = 8, IRQ_DROP_CACHES = 11 };

typedef struct { uint64_t at, size, from; } run;
typedef struct { uint32_t page, pages; } span;
typedef struct {
    char magic[16], id[72];
    uint64_t length, clock, runs, translated; // `translated`: where that code is, or 0
    uint64_t globals[32];
    run run[RUNS];
    uint64_t spans;
    span span[SPANS]; // The pages that a machine writes first.
} head;
_Static_assert(sizeof(head) <= HEAD, "the head of a snapshot");

uint64_t wasm2blood_guest_save(int f, uint64_t at);
void wasm2blood_guest_load(int f, uint64_t at), wasm2blood_resume(uint8_t *m, size_t len, void *g);
void wasm2blood_reset(uint8_t *m, size_t len, void *g, uint64_t cpu);
extern uint64_t wasm2blood_start, wasm2blood_irq_word, wasm2blood_processor;

static union { head h; uint8_t bytes[HEAD]; } file __attribute__((aligned(16)));
static uint64_t globals[32]; // Of the kernel that goes on.
static int asked;
static const uint8_t *restored; // The memory of a machine that goes on.

// LINUX_TIME: when things happened, from the start of the program. First the stages, then what the kernel wrote, read and
// waited for.
static struct { const char *what; uint64_t at; } stamps[16];
static struct { const char *what; uint64_t at, took, wanted; char text[41]; } events[4000];
static int stamped, happened;
static uint64_t now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (uint64_t)t.tv_sec * 1000000000u + (uint64_t)t.tv_nsec; }
void wasm2blood_stamp(const char *what) {
    for (int i = 0; i < stamped; i++) if (stamps[i].what == what) return;
    if (stamped < 16) { stamps[stamped].what = what; stamps[stamped++].at = now(); }
}
int wasm2blood_restoring(void);
int wasm2blood_timing(void) { static int on = -1; if (on < 0) on = getenv("LINUX_TIME") != NULL; return on; }
uint64_t wasm2blood_now(void) { return now(); }
void wasm2blood_event(const char *what, uint64_t since, uint64_t wanted, const uint8_t *text, size_t size) {
    if (happened == 4000) return;
    events[happened].what = what; events[happened].at = since; events[happened].took = now() - since; events[happened].wanted = wanted;
    for (size_t i = 0; i < size && i < 40; i++) events[happened].text[i] = text[i] < 32 || text[i] > 126 ? '.' : (char)text[i];
    happened++;
}
void wasm2blood_stamps(void) {
    if (!wasm2blood_timing()) return;
    for (int i = 0; i < happened; i++) {
        fprintf(stderr, "%9.3f ms %-5s %8.3f ms", (double)(events[i].at - stamps[0].at) / 1e6, events[i].what, (double)events[i].took / 1e6);
        if (events[i].wanted) fprintf(stderr, " of %.3f", events[i].wanted == UINT64_MAX ? -1 : (double)events[i].wanted / 1e6);
        fprintf(stderr, " %s\n", events[i].text);
    }
    for (int i = 0; i < stamped; i++) fprintf(stderr, "%s%s %.3f ms", i ? ", " : "stamps: ", stamps[i].what, (double)(stamps[i].at - stamps[0].at) / 1e6);
    fprintf(stderr, ", end %.3f ms\n", (double)(now() - stamps[0].at) / 1e6);
    if (strcmp(getenv("LINUX_TIME"), "maps")) return;
    int maps = open("/proc/self/maps", O_RDONLY | O_CLOEXEC);
    char part[4096];
    for (ssize_t n; maps >= 0 && (n = read(maps, part, sizeof part)) > 0;) fwrite(part, 1, (size_t)n, stderr);
}

int wasm2blood_restoring(void) { return getenv("LINUX_SNAPSHOT") != NULL; }

// The console has no more input and the kernel would wait: asks it, once, to bring its tasks to rest.
int wasm2blood_ask_snapshot(uint8_t *m) {
    if (asked || !wasm2blood_irq_word || !getenv("LINUX_SAVE")) return 0;
    asked = 1;
    __atomic_fetch_or((uint32_t *)(m + wasm2blood_irq_word), 1u << IRQ_SNAPSHOT | 1u << IRQ_DROP_CACHES, __ATOMIC_SEQ_CST);
    return 1;
}

int wasm2blood_learning(void) { static int on = -1; if (on < 0) on = getenv("LINUX_LEARN") != NULL && getenv("LINUX_SNAPSHOT") != NULL; return on; }

static _Noreturn void fail(const char *what) { fprintf(stderr, "snapshot: %s: %s\n", what, strerror(errno)); exit(5); }

static void put(int f, const uint8_t *p, size_t n, uint64_t at) {
    while (n) {
        ssize_t w = pwrite(f, p, n, (off_t)at);
        if (w < 0) { if (errno == EINTR) continue; fail("write"); }
        p += w; n -= (size_t)w; at += (uint64_t)w;
    }
}

static int held(const uint8_t *m, uint64_t page, const uint8_t *map, uint64_t bits) {
    static const uint8_t zero[PAGE];
    if (page < bits && map[page / 8] >> (page % 8) & 1) return 0;
    return memcmp(m + page * PAGE, zero, PAGE) != 0;
}

// This program becomes a machine that goes on from the new snapshot and learns what it writes.
static _Noreturn void try(const char *path) {
#if defined(__linux__)
    int line[2], nothing = open("/dev/null", O_WRONLY | O_CLOEXEC);
    const char *input = getenv("LINUX_TRY");
    size_t size = input && *input ? strlen(input) : 0;
    if (!size || size > 4096) { input = "\n"; size = 1; } // More might not fit into the pipe.
    if (nothing < 0 || pipe(line) || write(line[1], input, size) != (ssize_t)size) fail("try");
    close(line[1]);
    unsetenv("LINUX_SAVE");
    setenv("LINUX_SNAPSHOT", path, 1);
    setenv("LINUX_LEARN", "1", 1);
    dup2(line[0], 0);
    dup2(nothing, 1);
    char *args[] = {"blood-linux", NULL};
    execv("/proc/self/exe", args);
    fail("try");
#endif
    exit(0);
}

// Every task is at rest: what is in memory is the whole machine.
int32_t wasm2blood_snapshot(uint8_t *m, size_t len, void *g, int32_t result, int64_t blocker, int64_t map, int64_t bits) {
    const char *path = getenv("LINUX_SAVE");
    if (!path || !asked) return -16;
    if (result) { fprintf(stderr, "snapshot: a task did not come to rest: %.64s (%d)\n", (const char *)m + blocker, result); exit(5); }
    wasm2blood_reset(m, len, g, wasm2blood_processor); // Instead of in every machine that goes on from here.
    head *h = &file.h;
    int32_t pages64;
    memcpy(&pages64, g, 4);
    uint64_t parts = (uint64_t)pages64 * 65536 / PART, at = HEAD, last = 0;
    memset(h, 0, sizeof *h);
    memcpy(h->magic, "blood-linux 3", 14);
    strncpy(h->id, KERNEL_ID, sizeof h->id - 1);
    h->length = len;
    h->clock = now() - wasm2blood_start;
    memcpy(h->globals, g, GLOBALS);
    char next[4096];
    snprintf(next, sizeof next, "%s.%d", path, (int)getpid());
    int f = open(next, O_RDWR | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
    if (f < 0) fail(next);
    static uint8_t part[PART];
    for (uint64_t i = 0; i < parts; i++) {
        int any = 0;
        memset(part, 0, PART);
        for (int k = 0; k < PART / PAGE; k++)
            if (held(m, i * (PART / PAGE) + k, m + map, map ? (uint64_t)bits : 0)) { any = 1; memcpy(part + k * PAGE, m + i * PART + k * PAGE, PAGE); }
        if (!any) continue;
        run *r = h->runs ? &h->run[h->runs - 1] : NULL;
        // A small hole is cheaper than another mapping.
        if (r && (i - last <= NEAR || h->runs == RUNS)) { at += (i - last - 1) * PART; r->size = (i + 1) * PART - r->at; }
        else { r = &h->run[h->runs++]; r->at = i * PART; r->size = PART; r->from = at; }
        put(f, part, PART, at);
        at += PART;
        last = i;
    }
    uint64_t code = wasm2blood_guest_save(f, at);
    if (code) { h->translated = at; at += code; }
    put(f, file.bytes, HEAD, 0);
    if (close(f) || rename(next, path)) fail(path);
    fprintf(stderr, "snapshot: %.1f MB in %llu parts, %.1f MB of it translated code\n", (double)at / 1e6, (unsigned long long)h->runs, (double)code / 1e6);
    try(path);
}

#if defined(__linux__)
// The snapshot in `f` with this machine's translated code, as a new file, which is not what this machine has mapped.
static int with_new_code(int f, const char *path, char *next, size_t size) {
    head *h = &file.h;
    snprintf(next, size, "%s.%d", path, (int)getpid());
    int to = open(next, O_RDWR | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
    if (to < 0) fail(next);
    static uint8_t part[PART]; // With larger parts, more of the file would be there for each page that is needed.
    for (uint64_t at = 0; at < h->translated;) {
        ssize_t n = pread(f, part, h->translated - at < sizeof part ? h->translated - at : sizeof part, (off_t)at);
        if (n <= 0) fail("read");
        put(to, part, (size_t)n, at);
        at += (uint64_t)n;
    }
    if (!wasm2blood_guest_save(to, h->translated)) fail("the translated code");
    return to;
}
#endif

// Notes which pages of the memory were written since they were mapped, in the snapshot that this machine came from.
void wasm2blood_learn(void) {
#if defined(__linux__)
    head *h = &file.h;
    const uint8_t *m = restored;
    const char *path = getenv("LINUX_SNAPSHOT");
    char next[4096];
    int f = open(path, O_RDWR | O_CLOEXEC);
    if (f < 0 || pread(f, file.bytes, HEAD, 0) != HEAD) fail("the new snapshot");
    uint64_t size = (uint64_t)sysconf(_SC_PAGESIZE), n = h->length / size;
    int pages = open("/proc/self/pagemap", O_RDONLY | O_CLOEXEC);
    static uint64_t entry[4096];
    static span all[1 << 17];
    uint64_t found = 0;
    for (uint64_t i = 0; pages >= 0 && i < n; i += 4096) {
        ssize_t got = pread(pages, entry, sizeof entry, (off_t)(((uint64_t)m / size + i) * 8));
        if (got <= 0) break;
        for (uint64_t k = 0; k < (uint64_t)got / 8 && i + k < n; k++) {
            if (!(entry[k] >> 62) || entry[k] >> 61 & 1) continue; // Not there, or still the file's.
            uint32_t at = (uint32_t)((i + k) * (size / PAGE)), count = (uint32_t)(size / PAGE);
            if (found && all[found - 1].page + all[found - 1].pages == at) all[found - 1].pages += count;
            else if (found < sizeof all / sizeof *all) all[found++] = (span){at, count};
        }
    }
    // If there are too many, those that lie nearest to each other become one.
    for (uint32_t gap = 1; found > SPANS; gap++) {
        uint64_t kept = 0;
        for (uint64_t i = 1; i < found; i++) {
            if (all[i].page - (all[kept].page + all[kept].pages) <= gap) all[kept].pages = all[i].page + all[i].pages - all[kept].page;
            else all[++kept] = all[i];
        }
        found = kept + 1;
    }
    h->spans = found;
    memcpy(h->span, all, found * sizeof *all);
    int again = h->translated != 0;
    if (again) f = with_new_code(f, path, next, sizeof next);
    put(f, file.bytes, HEAD, 0);
    if (close(f) || (again && rename(next, path))) fail(path);
    uint64_t sum = 0;
    for (uint64_t i = 0; i < found; i++) sum += all[i].pages;
    fprintf(stderr, "snapshot: a start writes %.1f MB in %llu parts\n", (double)sum * PAGE / 1e6, (unsigned long long)found);
#endif
    exit(0);
}

#if defined(__linux__)
// The memory of a machine that boots. Blood asks calloc for it, which puts 16 bytes of its own in front of what it returns.
// Then a page of the guest lies on two of the host, and none can be guarded. So this one comes from mmap. It never grows.
void *__real_calloc(size_t count, size_t size);
void __real_free(void *p);
static void *memory;
static int memory_is_next;
void *__wrap_calloc(size_t count, size_t size) {
    if (!memory_is_next || count * size < 64 << 20) return __real_calloc(count, size);
    memory_is_next = 0;
    memory = mmap(NULL, count * size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON | MAP_NORESERVE, -1, 0);
    return memory == MAP_FAILED ? NULL : memory;
}
void __wrap_free(void *p) {
    if (!p || p != memory) __real_free(p);
}

// Before main, the C library finds out where this program lies and where shared libraries would be. Nothing here loads any.
const char *__wrap__dl_get_origin(void) { return (const char *)-1; }
void __wrap__dl_init_paths(const char *path, const char *source, const char *first, const char *mask) {}
#endif

void wasm2blood_restore(void) {
    const char *path = getenv("LINUX_SNAPSHOT");
#if defined(__linux__)
    memory_is_next = !path;
#endif
    if (!path) return;
    int f = open(path, O_RDONLY | O_CLOEXEC);
    struct stat s;
    if (f < 0 || fstat(f, &s)) fail(path);
    const head *h = s.st_size < HEAD ? NULL : mmap(NULL, HEAD, PROT_READ, MAP_PRIVATE, f, 0);
    if (h == MAP_FAILED) fail(path);
    if (!h || strcmp(h->magic, "blood-linux 3") || h->runs > RUNS) { fprintf(stderr, "snapshot: %s is not one\n", path); exit(5); }
    if (strcmp(h->id, KERNEL_ID)) { fprintf(stderr, "snapshot: %s belongs to another kernel\n", path); exit(5); }
    uint8_t *m = mmap(NULL, h->length, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON | MAP_NORESERVE, -1, 0);
    if (m == MAP_FAILED) fail("memory");
    int maps = sysconf(_SC_PAGESIZE) <= PART;
    for (uint64_t i = 0; i < h->runs; i++) {
        run r = h->run[i];
        if (r.at > h->length || r.size > h->length - r.at || r.from > (uint64_t)s.st_size || r.size > (uint64_t)s.st_size - r.from || r.at % PART || r.from % PART) { fprintf(stderr, "snapshot: %s is damaged\n", path); exit(5); }
        if (maps) { if (mmap(m + r.at, r.size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_FIXED, f, (off_t)r.from) == MAP_FAILED) fail("map"); }
        else for (uint64_t done = 0; done < r.size;) {
            ssize_t n = pread(f, m + r.at + done, r.size - done, (off_t)(r.from + done));
            if (n <= 0) fail("read");
            done += (uint64_t)n;
        }
    }
#if defined(MADV_POPULATE_WRITE)
    // Where the system cannot do this, the pages come one by one.
    const char *hot = getenv("LINUX_HOT");
    if (h->spans <= SPANS && !(hot && *hot == '0'))
        for (uint64_t i = 0; i < h->spans; i++) {
            uint64_t at = (uint64_t)h->span[i].page * PAGE, size = (uint64_t)h->span[i].pages * PAGE;
            if (at + size > h->length || madvise(m + at, size, MADV_POPULATE_WRITE)) break;
        }
#endif
    if (h->translated) wasm2blood_guest_load(f, h->translated);
    else close(f);
    wasm2blood_start = now() - h->clock;
    wasm2blood_stamp("mapped");
    memcpy(globals, h->globals, sizeof globals);
    restored = m;
    wasm2blood_resume(m, h->length, globals);
    fprintf(stderr, "the kernel returned\n");
    abort();
}
