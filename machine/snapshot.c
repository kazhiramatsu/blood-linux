// A kernel that has booted, kept in a file, and started again from there.
//
// LINUX_SAVE names the file to write: the kernel boots, takes its console input to the end, and is written when it has
// nothing left to do. LINUX_SNAPSHOT names one to go on from. Its pages are mapped, not read, so that a machine costs what
// it touches. The code that the translator made for the guest is kept behind the pages.
//
// Machines that go on from the same file write to the same pages first, and to get each one by a fault of its own is slow. So
// a new snapshot is tried by two machines that are thrown away. They run `echo` and a small program, or what LINUX_TRY says.
// - The first translates all code again. That takes the place of the code in the snapshot, most of which only the boot has
//   needed.
// - The second does only the first line, and notes which pages it has written: of its memory, of this program's data and of
//   what the translator has. All later machines get these at once. To do the same for pages that are only read is no faster.
//
// When the kernel lets its memory be copied, every task has parked: what it was doing is in that memory alone. A machine that goes
// on from there has to start each of them again, thirty and more, and they all look for work and go back to sleep. Where the
// addresses of this program are fixed, that is done once: another machine goes on from the first snapshot, and when all its tasks
// sleep, it is written again, with their stacks. The task that would now park the others has stopped just before that. In a machine
// that goes on from there it does instead what it does after any snapshot: it sets the clock, gets new random numbers, and so on.
//
// LINUX_CODE names a file for the translated code of machines that boot. One that finds none there, or that of another build,
// writes it when it ends. The others need not translate the same programs again. Each page of code is compared before it is
// used, as in a machine that goes on.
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
#if defined(__linux__)
#include <elf.h>
#endif
#include "kernel_id.h" // KERNEL_ID, GLOBALS

#ifndef MAP_NORESERVE
#define MAP_NORESERVE 0
#endif

enum { PAGE = 4096, PART = 16384, HEAD = 65536, RUNS = 1000, NEAR = 32, SPANS = 2000, STACKS = 500 };
enum { IRQ_SNAPSHOT = 8, IRQ_DROP_CACHES = 11 };

typedef struct { uint64_t at, size, from; } run;
typedef struct { uint32_t page, pages; } span; // The page's number in its area, of which there are eight: AREA * area + page.
enum { AREA = 1 << 29 };
typedef struct {
    char magic[16], id[72];
    uint8_t build[24];
    uint64_t length, clock, runs, translated; // `translated`: where that code is, or 0
    uint64_t globals[32];
    run run[RUNS];
    uint64_t spans;
    span span[SPANS]; // The pages that a machine writes first.
    uint64_t stacks, stacks_size, stacks_from; // How many stacks there are, or 0; how much memory for them, and where that is.
    int64_t stack[STACKS][3];
} head;
_Static_assert(sizeof(head) <= HEAD, "the head of a snapshot");

uint64_t wasm2blood_guest_save(int f, uint64_t at);
void wasm2blood_guest_load(int f, uint64_t at), wasm2blood_guest_begin(uint8_t *m), wasm2blood_guest_memory(void *at[4], uint64_t size[4]);
void wasm2blood_resume(uint8_t *m, size_t len, void *g);
void wasm2blood_reset(uint8_t *m, size_t len, void *g, uint64_t cpu);
extern uint64_t wasm2blood_start, wasm2blood_irq_word, wasm2blood_processor;
int wasm2blood_learning(void);

static union { head h; uint8_t bytes[HEAD]; } file __attribute__((aligned(16)));
static uint64_t globals[32]; // Of the kernel that goes on.
static int asked;
static struct { uint8_t *at; uint64_t size; } area[7]; // Of a machine that goes on: its memory, this program, what the translator has, its stacks.
enum { FREEZE = 1, TRANSLATE, NOTE }; // What the machines do that try a new snapshot.

int wasm2blood_stacks(int64_t at[][3], int most, uint64_t *size);
void *wasm2blood_stacks_at(void);
uint64_t wasm2blood_stack_end(int64_t stack);
_Noreturn void wasm2blood_stacks_go(int64_t (*at)[3], int n, uint64_t size);
void wasm2blood_aside(void (*then)(void)), wasm2blood_run(void (*first)(void));
// Where a machine has its memory that goes on from a snapshot. Its stacks refer to these addresses.
#define MEMORY 0x3000000000u

// LINUX_TIME: when things happened, from the start of the program. First the stages, then what the kernel wrote, read and
// waited for.
int wasm2blood_timing(void) { static int on = -1; if (on < 0) on = getenv("LINUX_TIME") != NULL; return on; }
static struct { const char *what; uint64_t at; } stamps[16];
static struct { const char *what; uint64_t at, took, wanted; char text[41]; } events[4000];
static int stamped, happened;
static uint64_t now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (uint64_t)t.tv_sec * 1000000000u + (uint64_t)t.tv_nsec; }
void wasm2blood_stamp(const char *what) {
    if (!wasm2blood_timing()) return;
    for (int i = 0; i < stamped; i++) if (stamps[i].what == what) return;
    if (stamped < 16) { stamps[stamped].what = what; stamps[stamped++].at = now(); }
}
int wasm2blood_restoring(void);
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

#if defined(__linux__)
extern const Elf64_Ehdr __ehdr_start; // From the linker, as these.
extern char __executable_start[], _end[];
#endif

// Tells the builds of this program apart. What a machine leaves in a file only fits the build that it ran.
static const uint8_t *build(void) {
    static uint8_t id[24];
#if defined(__linux__)
    const Elf64_Phdr *p = (const Elf64_Phdr *)((const uint8_t *)&__ehdr_start + __ehdr_start.e_phoff);
    for (int i = 0; i < __ehdr_start.e_phnum && !id[0]; i++)
        for (uint64_t at = p[i].p_vaddr, end = at + p[i].p_memsz; p[i].p_type == PT_NOTE && at + sizeof(Elf64_Nhdr) < end;) {
            const Elf64_Nhdr *n = (const Elf64_Nhdr *)at;
            const uint8_t *text = (const uint8_t *)(n + 1) + ((n->n_namesz + 3) & ~3u);
            if (n->n_type == NT_GNU_BUILD_ID && n->n_descsz < sizeof id) { id[0] = (uint8_t)n->n_descsz; memcpy(id + 1, text, n->n_descsz); }
            at = (uint64_t)text + ((n->n_descsz + 3) & ~3u);
        }
#endif
    return id;
}

// The console has no more input and the kernel would wait: asks it, once, to bring its tasks to rest.
int wasm2blood_ask_snapshot(uint8_t *m) {
    int freeze = wasm2blood_learning() == FREEZE;
    if (asked || !wasm2blood_irq_word || !(freeze || getenv("LINUX_SAVE"))) return 0;
    asked = 1;
    __atomic_fetch_or((uint32_t *)(m + wasm2blood_irq_word), 1u << IRQ_SNAPSHOT | (freeze ? 0 : 1u << IRQ_DROP_CACHES), __ATOMIC_SEQ_CST);
    return 1;
}

// Which of the machines this is that try a new snapshot, or 0.
int wasm2blood_learning(void) {
    static int which = -1;
    if (which < 0) which = getenv("LINUX_LEARN") && getenv("LINUX_SNAPSHOT") ? atoi(getenv("LINUX_LEARN")) : 0;
    return which;
}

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

// This program becomes the machine `which` that tries the new snapshot.
static _Noreturn void try(const char *path, int which) {
#if defined(__linux__)
    int line[2], nothing = open("/dev/null", O_WRONLY | O_CLOEXEC);
    const char *input = getenv("LINUX_TRY");
    size_t size = input && *input ? strlen(input) : 0;
    if (!size || size > 4096) { input = "echo 'a' \"b\"\nuname -a\n"; size = strlen(input); } // More might not fit into the pipe.
    const char *end = strchr(input, '\n');
    if (which == FREEZE) size = 0;
    if (which == NOTE && end) size = (size_t)(end + 1 - input);
    char number[2] = {(char)('0' + which), 0};
    if (nothing < 0 || pipe(line) || (size && write(line[1], input, size) != (ssize_t)size)) fail("try");
    close(line[1]);
    unsetenv("LINUX_SAVE");
    setenv("LINUX_SNAPSHOT", path, 1);
    setenv("LINUX_LEARN", number, 1);
    dup2(line[0], 0);
    dup2(nothing, 1);
    char *args[] = {"blood-linux", NULL};
    execv("/proc/self/exe", args);
    fail("try");
#endif
    exit(0);
}

static int new_file(const char *path, char *next, size_t size) {
    snprintf(next, size, "%s.%d", path, (int)getpid());
    int f = open(next, O_RDWR | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
    if (f < 0) fail(next);
    return f;
}

// Writes the machine's memory. The bits in `map` say which pages are free. Returns where the file goes on.
static uint64_t put_memory(int f, const uint8_t *m, size_t len, const void *g, const uint8_t *map, uint64_t bits) {
    head *h = &file.h;
    int32_t pages64;
    memcpy(&pages64, g, 4);
    uint64_t parts = (uint64_t)pages64 * 65536 / PART, at = HEAD, last = 0;
    memset(h, 0, sizeof *h);
    memcpy(h->magic, "blood-linux 5", 14);
    strncpy(h->id, KERNEL_ID, sizeof h->id - 1);
    memcpy(h->build, build(), sizeof h->build);
    h->length = len;
    h->clock = now() - wasm2blood_start;
    memcpy(h->globals, g, GLOBALS);
    static uint8_t part[PART];
    for (uint64_t i = 0; i < parts; i++) {
        int any = 0;
        memset(part, 0, PART);
        for (int k = 0; k < PART / PAGE; k++)
            if (held(m, i * (PART / PAGE) + k, map, map ? bits : 0)) { any = 1; memcpy(part + k * PAGE, m + i * PART + k * PAGE, PAGE); }
        if (!any) continue;
        run *r = h->runs ? &h->run[h->runs - 1] : NULL;
        // A small hole is cheaper than another mapping.
        if (r && (i - last <= NEAR || h->runs == RUNS)) { at += (i - last - 1) * PART; r->size = (i + 1) * PART - r->at; }
        else { r = &h->run[h->runs++]; r->at = i * PART; r->size = PART; r->from = at; }
        put(f, part, PART, at);
        at += PART;
        last = i;
    }
    return at;
}

static uint64_t put_code(int f, uint64_t at) {
    uint64_t code = wasm2blood_guest_save(f, at);
    if (code) file.h.translated = at;
    return code;
}

static void finish(int f, const char *next, const char *path) {
    put(f, file.bytes, HEAD, 0);
    if (close(f) || rename(next, path)) fail(path);
}

static void say(const char *what, uint64_t size, uint64_t code) {
    fprintf(stderr, "snapshot: %s%.1f MB in %llu parts, %.1f MB of it translated code\n", what, (double)size / 1e6, (unsigned long long)file.h.runs, (double)code / 1e6);
}

// Whether what a stack holds is right in another process as well: all of this program is where it was.
static int fixed(void) {
#if defined(__linux__)
    return sysconf(_SC_PAGESIZE) == PAGE;
#else
    return 0;
#endif
}

static struct { uint8_t *m; size_t len; void *g; } cold;

// All tasks sleep, and this is a stack of its own. The file has the memory, the stacks at the offsets that they have from the first
// one, and the code.
static _Noreturn void put_all(void) {
    const char *path = getenv("LINUX_SNAPSHOT");
    head *h = &file.h;
    char next[4096];
    int f = new_file(path, next, sizeof next);
    uint64_t at = put_memory(f, cold.m, cold.len, cold.g, NULL, 0), end = at, size = 0, first = (uint64_t)wasm2blood_stacks_at();
    int n = cold.m == (uint8_t *)MEMORY ? wasm2blood_stacks(h->stack, STACKS, &size) : 0;
    if (!n) { // The first snapshot is still there.
        fprintf(stderr, "snapshot: cannot keep the stacks\n");
        unlink(next);
        try(path, TRANSLATE);
    }
    for (int i = 0; i < n; i++) {
        uint64_t from = (uint64_t)h->stack[i][1] & -(uint64_t)PAGE, to = wasm2blood_stack_end(h->stack[i][2]);
        put(f, (uint8_t *)from, to - from, at + from - first);
        if (at + to - first > end) end = at + to - first;
    }
    h->stacks = (uint64_t)n; h->stacks_size = end - at; h->stacks_from = at;
    uint64_t code = put_code(f, end);
    finish(f, next, path);
    say("with stacks, ", end + code, code);
    try(path, TRANSLATE);
}

// The kernel's task calls this that parks the others, when it is about to do so. Returns 1 in a machine that goes on from here.
int32_t wasm2blood_freeze(uint8_t *m, size_t len, void *g) {
    if (wasm2blood_learning() != FREEZE || !asked) return 0;
    wasm2blood_reset(m, len, g, wasm2blood_processor);
    cold.m = m; cold.len = len; cold.g = g;
    wasm2blood_aside(put_all);
    return 1;
}

// Every task is at rest: what is in memory is the whole machine.
int32_t wasm2blood_snapshot(uint8_t *m, size_t len, void *g, int32_t result, int64_t blocker, int64_t map, int64_t bits) {
    const char *path = getenv("LINUX_SAVE");
    if (!path || !asked) return -16;
    if (result) { fprintf(stderr, "snapshot: a task did not come to rest: %.64s (%d)\n", (const char *)m + blocker, result); exit(5); }
    wasm2blood_reset(m, len, g, wasm2blood_processor); // Instead of in every machine that goes on from here.
    char next[4096];
    int f = new_file(path, next, sizeof next);
    uint64_t at = put_memory(f, m, len, g, map ? m + map : NULL, (uint64_t)bits), code = put_code(f, at);
    finish(f, next, path);
    say("", at + code, code);
    try(path, fixed() ? FREEZE : TRANSLATE);
}

#if defined(__linux__)
// The snapshot in `f` with this machine's translated code, as a new file, which is not what this machine has mapped.
static int with_new_code(int f, const char *path, char *next, size_t size) {
    head *h = &file.h;
    int to = new_file(path, next, size);
    static uint8_t part[PART]; // With larger parts, more of the file would be there for each page that is needed.
    for (uint64_t at = 0; at < h->translated;) {
        ssize_t n = pread(f, part, h->translated - at < sizeof part ? h->translated - at : sizeof part, (off_t)at);
        if (n <= 0) fail("read");
        for (ssize_t i = 0; i < n; i++) if (part[i]) { put(to, part, (size_t)n, at); break; } // Holes stay holes.
        at += (uint64_t)n;
    }
    if (!wasm2blood_guest_save(to, h->translated)) fail("the translated code");
    return to;
}
#endif

#if defined(__linux__)
static void *memory_for(size_t size) {
    void *p = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
    if (p == MAP_FAILED) fail("memory");
    return p;
}

// Notes the pages that were written since they were mapped. Those with fewer than `gap` between them count as one part.
static int note(head *h, uint64_t entry[4096], uint32_t gap) {
    int pages = open("/proc/self/pagemap", O_RDONLY | O_CLOEXEC);
    h->spans = 0;
    for (uint32_t a = 0; pages >= 0 && a < sizeof area / sizeof *area; a++)
        for (uint64_t i = 0, n = area[a].size / PAGE; i < n; i += 4096) {
            ssize_t got = pread(pages, entry, 4096 * sizeof *entry, (off_t)(((uint64_t)area[a].at / PAGE + i) * 8));
            for (uint64_t k = 0; got > 0 && k < (uint64_t)got / 8 && i + k < n; k++) {
                if (!(entry[k] >> 62) || entry[k] >> 61 & 1) continue; // Not there, or still the file's.
                uint32_t at = a * AREA + (uint32_t)(i + k);
                if (madvise(area[a].at + (i + k) * PAGE, PAGE, MADV_POPULATE_WRITE)) continue; // Must not be written any more.
                span *last = h->spans ? &h->span[h->spans - 1] : NULL;
                if (last && last->page / AREA == a && at - (last->page + last->pages) < gap) last->pages = at + 1 - last->page;
                else if (h->spans == SPANS) { close(pages); return 0; }
                else h->span[h->spans++] = (span){at, 1};
            }
        }
    if (pages >= 0) close(pages);
    return 1;
}

// Gets the pages at once that are known to be needed. Where the system cannot do this, they
// come one by one.
static void populate(const head *h) {
    if (sysconf(_SC_PAGESIZE) != PAGE) return;
    for (uint64_t i = 0; i < h->spans; i++) {
        uint32_t in = h->span[i].page / AREA;
        uint64_t at = (uint64_t)(h->span[i].page % AREA) * PAGE, size = (uint64_t)h->span[i].pages * PAGE;
        if (at + size <= area[in].size && madvise(area[in].at + at, size, MADV_POPULATE_WRITE)) return;
    }
}
#endif

// Puts what this machine has learned into the snapshot that it came from.
void wasm2blood_learn(void) {
#if defined(__linux__)
    int which = wasm2blood_learning();
    if (which == FREEZE) return;
    head *h = &file.h, *found = memory_for(sizeof *found); // Not in this program's own data, which is noted as well.
    uint64_t *entry = memory_for(4096 * sizeof *entry);
    if (which == NOTE && sysconf(_SC_PAGESIZE) == PAGE) for (uint32_t gap = 1; !note(found, entry, gap); gap *= 2) {}
    const char *path = getenv("LINUX_SNAPSHOT");
    int f = open(path, O_RDWR | O_CLOEXEC);
    if (f < 0 || pread(f, file.bytes, HEAD, 0) != HEAD) fail("the new snapshot");
    if (which == TRANSLATE) {
        char next[4096];
        int again = h->translated && wasm2blood_processor; // If no program ran, because all of them slept on, the code there stays.
        if (again) f = with_new_code(f, path, next, sizeof next);
        put(f, file.bytes, HEAD, 0);
        off_t end = lseek(f, 0, SEEK_END);
        if (close(f) || (again && rename(next, path))) fail(path);
        if (again) fprintf(stderr, "snapshot: a start needs %.1f MB of translated code\n", (double)((uint64_t)end - h->translated) / 1e6);
        try(path, NOTE);
    }
    h->spans = found->spans;
    memcpy(h->span, found->span, sizeof found->span);
    put(f, file.bytes, HEAD, 0);
    if (close(f)) fail(path);
    uint64_t sum = 0;
    for (uint64_t i = 0; i < h->spans; i++) sum += h->span[i].pages;
    fprintf(stderr, "snapshot: a start writes %.1f MB in %llu parts\n", (double)sum * PAGE / 1e6, (unsigned long long)h->spans);
#endif
    exit(0);
}

#if defined(__linux__)
// The memory of a machine that boots. Blood asks calloc for it, which puts 16 bytes of its own in front of what it returns.
// Then a page of the guest lies on two of the host, and none can be guarded. So this one comes from mmap. It never grows.
void *__real_calloc(size_t count, size_t size);
void __real_free(void *p);
void *__real__dl_early_allocate(size_t size);
static void *memory;
static int memory_is_next;
void *__wrap_calloc(size_t count, size_t size) {
    if (!memory_is_next || count * size < 64 << 20) return __real_calloc(count, size);
    memory_is_next = 0;
    // It begins where a large page can. So the large pages hold the same parts of the guest's memory in every machine, and where the
    // guest's memory is full, so are they.
    const size_t large = 2 << 20;
    void *p = mmap(NULL, count * size + large, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON | MAP_NORESERVE, -1, 0);
    if (p == MAP_FAILED) return NULL;
    memory = (void *)(((uintptr_t)p + large - 1) & -(uintptr_t)large);
    // A machine that boots writes to thousands of pages. With large ones it takes a tenth more memory, and a sixth less time.
    const char *small = getenv("LINUX_SMALL");
    if (!small || !*small) madvise(memory, count * size, MADV_HUGEPAGE);
    return memory;
}
void __wrap_free(void *p) {
    if (!p || p != memory) __real_free(p);
}

// The C library gets the memory for thread-local variables from the end of the heap, which is at another place in every process.
// The stacks in a snapshot refer to them.
void *__wrap__dl_early_allocate(size_t size) {
    static char locals[16384] __attribute__((aligned(4096)));
    return size <= sizeof locals ? locals : __real__dl_early_allocate(size);
}

// Before main, the C library finds out where this program lies and where shared libraries would be. Nothing here loads any.
const char *__wrap__dl_get_origin(void) { return (const char *)-1; }
void __wrap__dl_init_paths(const char *path, const char *source, const char *first, const char *mask) {}
#endif

// Clears a part of the kernel's memory. When it boots, whole large pages go back to the system instead, which has them ready as 0 if
// they are ever needed.
void wasm2blood_clear(uint8_t *m, size_t len, int64_t at, int64_t size) {
    uint8_t *from = m + at, *to = from + size;
#if defined(__linux__)
    const uintptr_t large = 2 << 20;
    uint8_t *a = (uint8_t *)(((uintptr_t)from + large - 1) & -large), *b = (uint8_t *)((uintptr_t)to & -large);
    if (m == memory && a < b && !madvise(a, (size_t)(b - a), MADV_DONTNEED)) {
        memset(from, 0, (size_t)(a - from));
        from = b;
    }
#endif
    memset(from, 0, (size_t)(to - from));
}

// The code that machines have translated which boot. `code_path`: where this one has to leave its own.
typedef struct { char magic[16]; uint8_t build[24]; } code_head;
static const char CODE[16] = "linux code 1";
static const char *code_path;
static void take_code(void) {
#if defined(__linux__)
    const char *path = getenv("LINUX_CODE");
    if (!path || !*path) return;
    code_head h;
    int f = open(path, O_RDONLY | O_CLOEXEC);
    if (f >= 0 && pread(f, &h, sizeof h, 0) == sizeof h && !memcmp(h.magic, CODE, sizeof CODE) && !memcmp(h.build, build(), sizeof h.build)) {
        wasm2blood_guest_load(f, PART);
        return;
    }
    if (f >= 0) close(f);
    code_path = path;
#endif
}

void wasm2blood_leave_code(void) {
    if (!code_path) return;
    char next[4096];
    snprintf(next, sizeof next, "%s.%d", code_path, (int)getpid());
    int f = open(next, O_RDWR | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
    code_head h;
    memcpy(h.magic, CODE, sizeof CODE);
    memcpy(h.build, build(), sizeof h.build);
    if (f < 0) { fprintf(stderr, "translated code: %s: %s\n", next, strerror(errno)); return; }
    int done = wasm2blood_guest_save(f, PART) && pwrite(f, &h, sizeof h, 0) == sizeof h;
    if (close(f) || !done || rename(next, code_path)) unlink(next); // Or nothing was translated.
}

static _Noreturn void go_on(void) {
    wasm2blood_resume(cold.m, cold.len, globals);
    fprintf(stderr, "the kernel returned\n");
    abort();
}

void wasm2blood_restore(void) {
    const char *path = getenv("LINUX_SNAPSHOT");
#if defined(__linux__)
    memory_is_next = !path;
#endif
    if (!path) { take_code(); return; }
    int f = open(path, O_RDONLY | O_CLOEXEC);
    struct stat s;
    if (f < 0 || fstat(f, &s)) fail(path);
    const head *h = s.st_size < HEAD ? NULL : mmap(NULL, HEAD, PROT_READ, MAP_PRIVATE, f, 0);
    if (h == MAP_FAILED) fail(path);
    if (!h || strcmp(h->magic, "blood-linux 5") || h->runs > RUNS || h->stacks > STACKS) { fprintf(stderr, "snapshot: %s is not one\n", path); exit(5); }
    if (strcmp(h->id, KERNEL_ID) || memcmp(h->build, build(), sizeof h->build)) { fprintf(stderr, "snapshot: %s belongs to another build\n", path); exit(5); }
    uint8_t *m = mmap((void *)MEMORY, h->length, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON | MAP_NORESERVE, -1, 0);
    if (m == MAP_FAILED) fail("memory");
    if (h->stacks) {
        void *at = wasm2blood_stacks_at();
        uint8_t *stacks = mmap(at, h->stacks_size, PROT_READ | PROT_WRITE, MAP_PRIVATE, f, (off_t)h->stacks_from);
        if (m != (uint8_t *)MEMORY || stacks != at || !fixed()) { fprintf(stderr, "snapshot: its addresses are not free\n"); exit(5); }
        area[6].at = stacks;
        area[6].size = h->stacks_size;
    }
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
    area[0].at = m;
    area[0].size = h->length;
    int translated = h->translated && wasm2blood_learning() != TRANSLATE;
#if defined(__linux__)
    const char *hot = getenv("LINUX_HOT");
    int known = !(hot && *hot == '0') && h->spans <= SPANS;
    area[1].at = (uint8_t *)__executable_start;
    area[1].size = (uint64_t)(_end - __executable_start);
    if (translated) {
        void *at[4];
        uint64_t size[4];
        wasm2blood_guest_memory(at, size);
        for (int i = 0; i < 4; i++) { area[2 + i].at = at[i]; area[2 + i].size = at[i] ? size[i] : 0; }
    }
#endif
    if (translated) wasm2blood_guest_load(f, h->translated);
    else close(f);
#if defined(__linux__)
    if (known) populate(h);
#endif
    if (translated) wasm2blood_guest_begin(m);
    wasm2blood_start = now() - h->clock;
    wasm2blood_stamp("mapped");
    memcpy(globals, h->globals, sizeof globals);
    if (h->stacks) {
        static int64_t stack[STACKS][3];
        memcpy(stack, h->stack, h->stacks * sizeof *stack);
        wasm2blood_stacks_go(stack, (int)h->stacks, h->stacks_size);
    }
    cold.m = m; cold.len = h->length;
    wasm2blood_run(go_on);
}
