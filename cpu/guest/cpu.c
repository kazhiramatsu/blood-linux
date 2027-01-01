// The guest's processor: memory for translated code, and the ways into it and back.
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#if defined(__APPLE__)
#include <libkern/OSCacheControl.h>
#include <pthread.h>
#elif defined(__aarch64__)
#include <sys/auxv.h>
#endif
#if defined(__x86_64__)
#include <cpuid.h>
#endif
// Offsets into the code count its instructions, or bytes where those differ in length.
#if defined(__aarch64__)
enum { UNIT = 4 };
#else
enum { UNIT = 1 };
#endif

enum { STATE_WORDS = 61440, CODE_WORDS = 16 << 20, PAGES = 4096, TABLE_WORDS = 327680 + PAGES * 1024 };
// Words 46 to 49 hold stack mappings within reach of LDP. The build metadata follows the slots.
enum { MEMORY = 4064, CODE = 4065, HOST = 4066, NEXT_WORD = 4067, NEXT_PAGE = 50, ROUND = 51, ROOT_WORD = 55, PHYSICAL_WORD = 56, WALKS = 53254, FINDS = 53255, CODE_ADDRESS = 54, ITSELF = 61, TABLES = 62, NOBODYS = 63, COUNTS = 53248, NEXT_SLOT = COUNTS + 9, HANDED_WORD = COUNTS + 10, SLOTS_READY = COUNTS + 11 };
// The shared machine reserves the gap before the TLB for the bounds
// and the three words polled on every edge into a native block.
enum { SHARED = 1024, RAM_SIZE = 4068, IRQ = 4069, CLOSED = 4070, EPOCH = 4071, SEEN = 4072, FRAME_TABLE = 4076, STALE = 54416 };
enum { GUARDS_AT = 303104, STARTS_AT = 327680 }; // Of the tables, as in block.blood. All that is before it has the same size however many pages there are.

void wasm2blood_cpu_slots(uint64_t *s, size_t sn, uint64_t count);
void wasm2blood_cpu_empty(uint64_t *s, size_t sn);
void wasm2blood_cpu_begin(uint64_t *s, size_t sn, uint32_t *c, size_t cn, uint32_t *p, size_t pn);
uint32_t wasm2blood_cpu_run(uint8_t *m, size_t mn, uint64_t *s, size_t sn, uint32_t *c, size_t cn, uint32_t *p, size_t pn, uint8_t *k, size_t kn, uint64_t cpu, uint64_t regs);
uint32_t wasm2blood_kw_run(uint8_t *m, size_t mn, void *g, uint64_t cpu, uint64_t regs);

static const uint64_t EMPTY = 0xa55a0000000000; // As in cpu.blood.
static uint64_t *state;
static uint32_t *code, *tables;
static uint8_t *copies;
static void *globals;
static int ready; // 1: translated code runs, -1: it does not

static void *map(size_t size, int prot, int flags) {
    void *p = mmap(NULL, size, prot, MAP_PRIVATE | MAP_ANON | flags, -1, 0);
    if (p == MAP_FAILED) { perror("memory for translated code"); abort(); }
    return p;
}

enum { WINDOW = 65536 };

// The same at a multiple of `by`: at `place` if that is free, so that what one machine keeps there fits another one.
static void *map_at(uint64_t place, size_t by, size_t size, int prot) {
#if defined(__linux__)
    void *there = mmap((void *)place, size, prot, MAP_PRIVATE | MAP_ANON, -1, 0);
    if (there == (void *)place) return there;
    if (there != MAP_FAILED) munmap(there, size);
#endif
    uint8_t *p = map(size + by, prot, 0);
    return p + (-(uintptr_t)p & (by - 1));
}

// Translated code kept in a file, each part at a multiple of PART: this head, then all the code, the tables up to where the code of
// the last page starts and the copies of the pages. Each is one mapping. The file has to be
// from this build, which whoever names it sees to: then the code that all blocks share is what this one would make.
enum { PART = 16384, SLOT_COUNT = 4000 }; // SLOT_COUNT as in emit.blood.
#define TRANSLATED "translated 28"
typedef struct {
    char magic[16];
    uint64_t host, next_word, next_page, round, next_slot, slots, common, walks, finds;
} kept;
_Static_assert(sizeof(kept) <= PART, "the head of kept code");
static kept head;
static int loaded;

static uint64_t up(uint64_t n) { return (n + PART - 1) & ~(uint64_t)(PART - 1); }

typedef struct { void *to; uint64_t size; } piece;
enum { PIECES = 3 };
static void pieces(piece p[PIECES]) {
    p[0] = (piece){code, up(head.next_word * UNIT)};
    p[1] = (piece){tables, up((STARTS_AT + head.next_page * 1024) * 4)};
    p[2] = (piece){copies, up(head.next_page * 4096)};
}

/// Writes the translated code to the file `f` at `at`. Returns how many bytes that takes, or 0 if there is nothing to keep.
uint64_t wasm2blood_guest_save(int f, uint64_t at) {
    if (ready <= 0) return 0;
    memset(&head, 0, sizeof head);
    head = (kept){TRANSLATED, state[HOST], state[NEXT_WORD], state[NEXT_PAGE], state[ROUND], state[NEXT_SLOT], state[SLOTS_READY], state[CODE], state[WALKS], state[FINDS]};
    piece p[PIECES];
    pieces(p);
    uint64_t to = at + PART;
    for (int i = 0; i < PIECES; i++)
        for (uint64_t done = 0; done < p[i].size; done += PART, to += PART) {
            static const uint8_t zero[PART];
            const uint8_t *part = (uint8_t *)p[i].to + done;
            if (done + PART < p[i].size && !memcmp(part, zero, PART)) continue; // A hole in the file, but not at its end.
            if (pwrite(f, part, PART, (off_t)to) != PART) return 0;
        }
    return pwrite(f, &head, sizeof head, (off_t)at) == sizeof head ? to - at : 0;
}

static uint64_t features(void);
void wasm2blood_guest_memory(void *at[4], uint64_t size[4]);

// The part of the file `f` at `from` becomes what is in `p`.
static int take(int f, uint64_t from, piece p, int runs) {
#if defined(__APPLE__)
    // Memory for code cannot be a file's here, nor may the system write to it. So everything is copied, but for the holes.
    static uint8_t part[PART];
    int done = 1;
    if (runs) pthread_jit_write_protect_np(0);
    for (uint64_t at = 0; done && at < p.size; at += PART) {
        static const uint8_t zero[PART];
        done = pread(f, part, PART, (off_t)(from + at)) == PART;
        if (done && memcmp(part, zero, PART)) memcpy((uint8_t *)p.to + at, part, PART);
    }
    if (runs) { pthread_jit_write_protect_np(1); sys_icache_invalidate(p.to, p.size); }
    return done;
#else
    return mmap(p.to, p.size, PROT_READ | PROT_WRITE | (runs ? PROT_EXEC : 0), MAP_PRIVATE | MAP_FIXED, f, (off_t)from) != MAP_FAILED;
#endif
}

/// Takes the translated code in the file `f` at `at`, if it is for a processor like this one. Before `begin`.
void wasm2blood_guest_load(int f, uint64_t at) {
    const char *wanted = getenv("LINUX_JIT");
    struct stat file;
    if (ready || (wanted && *wanted == '0') || sysconf(_SC_PAGESIZE) > PART || fstat(f, &file) || file.st_size < PART
        || at > (uint64_t)file.st_size - PART || pread(f, &head, sizeof head, (off_t)at) != sizeof head
        || memcmp(head.magic, TRANSLATED, sizeof TRANSLATED) || head.host != features()
        || !head.next_word || head.next_word >= CODE_WORDS * 4ul / UNIT || head.next_page > PAGES
        || head.next_slot > head.slots || head.slots > SLOT_COUNT) { close(f); return; }
    void *memory[4];
    uint64_t size[4], from = at + PART;
    wasm2blood_guest_memory(memory, size);
    if (!state) { close(f); return; }
    piece p[PIECES];
    pieces(p);
    // mmap can succeed beyond the end of a short file and then fault
    // on the first access. Check all pieces before replacing any pages.
    uint64_t end = from;
    for (int i = 0; i < PIECES; i++) end += p[i].size;
    if (end > (uint64_t)file.st_size) { close(f); return; }
    for (int i = 0; i < PIECES; i++) {
        if (p[i].size && !take(f, from, p[i], !i)) {
#if defined(__linux__)
            // A daemon's temporary directory may be mounted noexec. Failure
            // to map the first piece leaves all the anonymous mappings intact.
            if (!i) { close(f); return; }
#endif
            perror("translated code");
            abort();
        }
        from += p[i].size;
    }
    close(f);
    loaded = 1;
}

static void take_loaded(void) {
    // Guard numbers belong to the previous process. The new process may
    // assign the same numbers to pages containing entirely different code.
    memset(tables + GUARDS_AT, 0, head.next_page * sizeof *tables);
    state[NEXT_WORD] = head.next_word; state[NEXT_PAGE] = head.next_page; state[NEXT_SLOT] = head.next_slot;
    state[CODE] = head.common; state[WALKS] = head.walks; state[FINDS] = head.finds;
    // A fresh TLB still has zero tags outside the buckets for page
    // zero. A saved slot could point at any of them, so start with
    // the same empty pairs used for newly translated accesses.
    wasm2blood_cpu_slots(state, STATE_WORDS, head.slots);
    state[ROUND] = head.round + 1; // Every page is compared with its copy before its code runs.
}

// Asks for large pages for the code. Not before the code of a snapshot is in its place: the first words that are written
// would clear a whole large page, only to lose it to the file.
static void large_code(void) {
#if defined(__linux__)
    const char *small = getenv("LINUX_SMALL");
    size_t files = loaded ? up(head.next_word * UNIT) : 0; // This much is the file's.
    if (!small || !*small) madvise((uint8_t *)code + files, CODE_WORDS * 4ul - files, MADV_HUGEPAGE);
#endif
}

static uint32_t last_guard, ended_guards, asked_guards; static int guard_error; static uint8_t *memory; static uint64_t page_size; // See below.

static int counting;
static void say_handed(void);
static void counts(void) {
    say_handed();
    fprintf(stderr, "\ncode at %p", (void *)code);
    fprintf(stderr, "\ncpu: entered %llu, interpreted %llu, translated %llu, filled %llu, flushed %llu; %llu words, %llu pages\n",
        (unsigned long long)state[COUNTS], (unsigned long long)state[COUNTS + 1], (unsigned long long)state[COUNTS + 2],
        (unsigned long long)state[COUNTS + 3], (unsigned long long)state[COUNTS + 4], (unsigned long long)state[NEXT_WORD],
        (unsigned long long)state[NEXT_PAGE]);
    fprintf(stderr, "guards: %u, ended %u; asked %u times, last error %d, memory at %p\n", page_size ? last_guard / (uint32_t)(page_size / 4096) : 0, ended_guards, asked_guards, guard_error, (void *)memory);
    const char *path = getenv("LINUX_DUMP");
    FILE *f = path ? fopen(path, "wb") : NULL;
    if (f) { fwrite(code, UNIT, state[NEXT_WORD], f); fclose(f); }
}

// The last things that happened: why translated code came back, or what the kernel's emulator said, and where.
static struct { uint64_t kind, pc, at; } last[64];
static unsigned long long lasts;
static void note(uint64_t kind, uint64_t pc, uint64_t at) { last[lasts % 64].kind = kind; last[lasts % 64].pc = pc; last[lasts++ % 64].at = at; }

static void on_end(int signal) {
    counts();
    for (int i = 0; i < 32; i++) fprintf(stderr, "x%d %llx%s", i, (unsigned long long)state[i], i % 8 == 7 ? "\n" : ", ");
    for (unsigned long long i = lasts > 64 ? lasts - 64 : 0; i < lasts; i++)
        fprintf(stderr, "%s%llx pc %llx (%llx)%s", last[i % 64].kind >> 63 ? "event " : "why ", (unsigned long long)last[i % 64].kind << 1 >> 1, (unsigned long long)last[i % 64].pc, (unsigned long long)last[i % 64].at, i % 3 == 2 ? "\n" : "; ");
    fprintf(stderr, "\n");
    _exit(1);
}

// LINUX_TRACE names a file for what every run of the guest began and ended with, to compare two boots that should be the
// same. The run with the number LINUX_TRACE_AT is done in steps of LINUX_TRACE_STEP instructions, each one written.
static FILE *trace;
static uint64_t runs, trace_at, trace_step;
typedef struct { uint64_t number, pc, before, event, after_pc, after, budget, left; } traced;

/// Where the translator's memory lies: the state, the tables, the copies of pages, the code. It is mapped here, but holds
/// nothing before `begin`.
void wasm2blood_guest_memory(void *at[4], uint64_t size[4]) {
#if defined(__aarch64__) || defined(__x86_64__)
    if (!state) {
        // Parts of a file at the same places of the windows in which the system maps files. These never have large pages: a machine
        // that goes on from a snapshot touches little of them, and to clear a large page takes a while.
        enum { STATE_PART = 8 * WINDOW, TABLES_PART = TABLE_WORDS * 4 };
        _Static_assert(STATE_WORDS * 8 <= STATE_PART && TABLES_PART % WINDOW == 0, "the parts of the translator's memory");
        uint8_t *all = map_at(0x2800000000u, WINDOW, STATE_PART + TABLES_PART + PAGES * 4096ul, PROT_READ | PROT_WRITE);
        state = (uint64_t *)all;
        tables = (uint32_t *)(all + STATE_PART);
        copies = all + STATE_PART + TABLES_PART;
#if defined(__APPLE__)
        code = map(CODE_WORDS * 4ul, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_JIT);
#else
        code = map_at(0x2900000000u, 2ul << 20, CODE_WORDS * 4ul, PROT_READ | PROT_WRITE | PROT_EXEC); // Where a large page can begin.
#endif
    }
#endif
    at[0] = state; at[1] = tables; at[2] = copies; at[3] = code;
    size[0] = STATE_WORDS * 8; size[1] = TABLE_WORDS * 4ul; size[2] = PAGES * 4096ul; size[3] = CODE_WORDS * 4ul;
}

#if defined(__aarch64__)
// What the processor can do, as `HOST`.
static uint64_t features(void) {
#if defined(__APPLE__)
    return 1 | 2 | 4 | 8 | 16 | 32 | 64 | 128 | 512;
#else
    unsigned long has = getauxval(AT_HWCAP);
    return (has >> 7 & 1) | (has >> 8 & 1) << 1 | (has >> 3 & 1) << 2 | (has >> 6 & has >> 5 & 1) << 3 | (has >> 20 & 1) << 4 | (has >> 4 & 1) << 5
        | (has >> 21 & 1) << 6 | (has >> 17 & 1) << 7 | (has >> 13 & 1) << 9;
#endif
}
#elif defined(__x86_64__)
// 0 if the processor lacks something that all translated code needs, which is what x86-64-v3 has.
static uint64_t features(void) {
    unsigned a, b, c, d, more, extra, own;
    if (!__get_cpuid(1, &a, &b, &c, &d)) return 0;
    if (!__get_cpuid_count(7, 0, &a, &more, &extra, &d) || !__get_cpuid(0x80000001, &a, &b, &own, &d)) return 0;
    unsigned saves = 0;
    if (c >> 27 & 1) __asm__("xgetbv" : "=a"(saves), "=d"(d) : "c"(0)); // The system keeps the whole vector registers.
    int fits = (c >> 29 & c >> 28 & c >> 20 & c >> 12 & 1) && (more >> 3 & more >> 5 & more >> 8 & 1) && (own & own >> 5 & 1) && (saves & 6) == 6; // F16C, AVX, SSE4.2, FMA; BMI1, AVX2, BMI2; LAHF, LZCNT.
    const char *trust = getenv("LINUX_X64"); // Rosetta runs all this, but does not say so.
    // PCLMULQDQ and SHA are not part of that. Without the second, the guest's instructions for hashes are the emulator's.
    return fits || (trust && *trust == '1') ? 1 | 2 | 4 | (more >> 29 & 1) << 3 | 16 | (c >> 1 & 1) << 5 | 64 | 128 | 512 | 256 : 0;
}
#else
static uint64_t features(void) { return 0; }
#endif

static void init_state(uint64_t *s, uint32_t *c, uint32_t *p, uint8_t *m, uint64_t host) {
    s[HOST] = host;
    s[MEMORY] = (uintptr_t)m;
    s[CODE_ADDRESS] = (uintptr_t)c;
    s[ITSELF] = (uintptr_t)s;
    s[TABLES] = (uintptr_t)p;
    static uint8_t nobodys[4096] __attribute__((aligned(4096)));
    s[NOBODYS] = (uintptr_t)nobodys - EMPTY;
    wasm2blood_cpu_empty(s, STATE_WORDS);
}

// A profile must never report interpreter fallback as a JIT result.
static void fallback(const char *wanted, const char *reason) {
    if (wanted && !strcmp(wanted, "required")) {
        fprintf(stderr, "error: guest JIT unavailable (%s)\n", reason);
        exit(1);
    }
}

/// Before the first program runs, in the memory `m`.
void wasm2blood_guest_begin(uint8_t *m) {
    if (ready) return;
    const char *wanted = getenv("LINUX_JIT"), *path = getenv("LINUX_TRACE");
    if (path) {
        trace = fopen(path, "wb");
        trace_at = getenv("LINUX_TRACE_AT") ? strtoull(getenv("LINUX_TRACE_AT"), NULL, 0) : 0;
        trace_step = getenv("LINUX_TRACE_STEP") ? strtoull(getenv("LINUX_TRACE_STEP"), NULL, 0) : 0;
    }
    ready = -1;
#if defined(__aarch64__) || defined(__x86_64__)
    if (wanted && *wanted == '0') return;
    if (!features()) { fallback(wanted, "host CPU features"); return; }
    void *at[4];
    uint64_t size[4];
    wasm2blood_guest_memory(at, size);
    init_state(state, code, tables, m, features());
    if (loaded) take_loaded(); else wasm2blood_cpu_begin(state, STATE_WORDS, code, CODE_WORDS, tables, TABLE_WORDS);
    large_code();
    ready = 1;
    if (getenv("LINUX_COUNTS")) { counting = 1; atexit(counts); signal(SIGTERM, on_end); }
#else
    fallback(wanted, "host architecture");
#endif
}

void wasm2blood_cpu_open(void) {
#if defined(__APPLE__)
    pthread_jit_write_protect_np(0);
#endif
}

void wasm2blood_cpu_close(uint32_t *c, size_t cn, uint64_t from, uint64_t to) {
#if defined(__APPLE__)
    pthread_jit_write_protect_np(1);
    sys_icache_invalidate((char *)c + from * UNIT, (to - from) * UNIT);
#elif defined(__aarch64__)
    __builtin___clear_cache((char *)(c + from), (char *)(c + to));
#endif
}

void wasm2blood_cpu_enter(uint8_t *m, size_t mn, uint64_t *s, size_t sn, uint32_t *c, size_t cn, uint64_t at, uint64_t then) {
    ((void (*)(uint64_t *, char *, char *))c)(s, (char *)c + at * UNIT, (char *)c + then * UNIT);
    if (!(s[HOST] & SHARED)) note(s[35], s[32], at);
}

// What the emulator was needed for: instructions, by the bits that say which one it is, and what happened then.
enum { HANDED = 4096 };
static struct handed { uint32_t word, event, one; unsigned long long times; } handed[HANDED];
static void count_handed(uint32_t w, uint64_t budget, uint32_t event) {
    uint32_t kind = (w & 0xffc00000) == 0xd5000000 ? w & ~31u : w & 0xffe0fc00; // System instructions with their register.
    uint32_t at = (kind ^ event ^ (uint32_t)(budget == 1) << 31) * 2654435769u >> 20;
    for (int i = 0; i < HANDED; i++, at = (at + 1) % HANDED) {
        if (!handed[at].times) { handed[at].word = kind; handed[at].event = event; handed[at].one = budget == 1; }
        if (handed[at].word == kind && handed[at].event == event && handed[at].one == (budget == 1)) { handed[at].times++; return; }
    }
}
static int more_often(const void *a, const void *b) {
    uint64_t x = ((const struct handed *)a)->times, y = ((const struct handed *)b)->times;
    return (x < y) - (x > y);
}
static void say_handed(void) {
    qsort(handed, HANDED, sizeof *handed, more_often);
    for (int i = 0; i < HANDED && i < 256 && handed[i].times; i++)
        fprintf(stderr, "handed over: %08x %llu times%s, event %u\n", handed[i].word, (unsigned long long)handed[i].times, handed[i].one ? "" : " with more", handed[i].event);
}

uint32_t wasm2blood_cpu_interpret(uint8_t *m, size_t mn, uint64_t cpu, uint64_t regs) {
    uint64_t pc = *(uint64_t *)(m + regs + 256);
    uint64_t budget = *(uint64_t *)(m + cpu + 24);
    uint32_t event = wasm2blood_kw_run(m, mn, globals, cpu, regs);
    if (counting) count_handed((uint32_t)state[COUNTS + 10], budget, event);
    note(1ull << 63 | event, pc, *(uint64_t *)(m + regs + 256));
    return event;
}

// Pages that hold translated code have to be compared with their copies again and again, as the kernel may write to them
// and does not tell. One that never changes gets a guard after a while: the host does not let anybody write there, and
// the first one to try ends the guard. Pages are the host's here, which may hold several of the guest's.
enum { GUARDED = 1 << 20 };
static struct { uint32_t number, asked : 24, broken : 8; } guards[GUARDED]; // `broken`: how often
static size_t memory_size;
static struct sigaction others[2];

static void on_write(int signal, siginfo_t *info, void *context) {
    uint64_t at = (uint64_t)info->si_addr - (uint64_t)memory, page = at / page_size;
    if (at < memory_size && page < GUARDED && guards[page].number) {
        guards[page].number = 0;
        guards[page].asked = 0;
        ended_guards++;
        if (guards[page].broken < 20) guards[page].broken++;
        mprotect(memory + page * page_size, page_size, PROT_READ | PROT_WRITE);
    } else {
        sigaction(signal, &others[signal == SIGBUS], NULL); // The same happens again, and is not for us.
    }
}

static int guarding(void) {
    static int on = -1;
    if (on >= 0) return on;
    const char *wanted = getenv("LINUX_GUARD");
    page_size = (uint64_t)sysconf(_SC_PAGESIZE);
    return on = !(wanted && *wanted == '0') && (uint64_t)memory % page_size == 0;
}

// Before the first guard. Most machines end before they need one.
static int watch(void) {
    static int on = -1;
    if (on >= 0) return on;
    on = 0;
    // The guest's stack pointer is the host's while its code runs, so a signal needs another stack.
    stack_t stack;
    if (sigaltstack(NULL, &stack) || stack.ss_flags & SS_DISABLE) {
        stack = (stack_t){.ss_sp = map(65536, PROT_READ | PROT_WRITE, 0), .ss_size = 65536};
        if (sigaltstack(&stack, NULL)) return 0;
    }
    struct sigaction ours = {.sa_sigaction = on_write, .sa_flags = SA_SIGINFO | SA_ONSTACK};
    return on = !sigaction(SIGSEGV, &ours, &others[0]) && !sigaction(SIGBUS, &ours, &others[1]);
}

// One guard may cover several pages of the guest. Each has a number of its own: that of another page says nothing about it.
static uint32_t part_of(uint32_t number, uint64_t at) { return number ? number + (uint32_t)(at % page_size / 4096) : 0; }

uint32_t wasm2blood_cpu_guarded(uint64_t at) { return last_guard && at / page_size < GUARDED ? part_of(guards[at / page_size].number, at) : 0; }

uint32_t wasm2blood_cpu_guard(uint64_t at) {
    asked_guards++;
    if (!guarding()) return 0;
    uint64_t page = at / page_size;
    if (page >= GUARDED || ++guards[page].asked < 8u << guards[page].broken) return 0;
    if (!watch()) return 0;
    if (mprotect(memory + page * page_size, page_size, PROT_READ)) { guard_error = errno; return 0; }
    last_guard += (uint32_t)(page_size / 4096);
    return part_of(guards[page].number = last_guard, at);
}

static uint64_t digest(const uint8_t *r) {
    uint64_t h = 1469598103934665603ull;
    for (int i = 0; i < 100; i++) { uint64_t v; memcpy(&v, r + i * 8, 8); if (i == 34) v &= 0xffffffff00000000; h = (h ^ v) * 1099511628211ull; h ^= h >> 29; }
    return h;
}

static uint32_t run(uint8_t *m, size_t mn, void *g, uint64_t cpu, uint64_t regs) {
    if (ready < 0) return wasm2blood_kw_run(m, mn, g, cpu, regs);
    globals = g; memory = m; memory_size = mn;
    return wasm2blood_cpu_run(m, mn, state, STATE_WORDS, code, CODE_WORDS, tables, TABLE_WORDS, copies, PAGES * 4096ul, cpu, regs);
}

static void show_code(const uint8_t *m, uint64_t cpu, uint64_t pc) {
    uint64_t physical, table, e = 0;
    memcpy(&physical, m + cpu, 8); memcpy(&table, m + cpu + 8, 8);
    for (int shift = 39; shift >= 12; shift -= 9) { memcpy(&e, m + physical + table + (pc >> shift & 511) * 8, 8); if (!(e & 1)) return; table = (e >> 10 & 0xfffffffffff) << 12; }
    fprintf(stderr, "code");
    for (uint64_t at = pc & 4095, n = 0; n < 24 && at < 4096; n++, at += 4) { uint32_t w; memcpy(&w, m + physical + table + at, 4); fprintf(stderr, " %08x", w); }
    fprintf(stderr, "\n");
}

static uint32_t run_traced(uint8_t *m, size_t mn, void *g, uint64_t cpu, uint64_t regs) {
    uint64_t *budget = (uint64_t *)(m + cpu + 24), rest = *budget;
    uint8_t *r = m + regs;
    uint32_t event;
    runs++;
    do {
        uint64_t step = trace_at == runs && trace_step && rest > trace_step ? trace_step : rest;
        traced t = {runs, *(uint64_t *)(r + 256), digest(r), 0, 0, 0, step, 0};
        if (trace_at == runs) show_code(m, cpu, t.pc);
        *budget = step;
        event = run(m, mn, g, cpu, regs);
        rest = rest - step + *budget;
        t.event = event; t.after_pc = *(uint64_t *)(r + 256); t.after = digest(r); t.left = *budget;
        fwrite(&t, sizeof t, 1, trace);
        if (trace_at == runs) {
            for (int i = 0; i < 36; i++) fprintf(stderr, "%s%d=%llx%s", i < 32 ? "x" : "s", i, (unsigned long long)((uint64_t *)r)[i], i % 9 == 8 ? "\n" : " ");
            for (int i = 36; i < 100; i++) fprintf(stderr, "v%d.%d=%llx%s", (i - 36) / 2, i % 2, (unsigned long long)((uint64_t *)r)[i], i % 8 == 3 ? "\n" : " ");
            fprintf(stderr, "(%llu instructions, event %u, pc %llx)\n", (unsigned long long)(step - *budget), event, (unsigned long long)t.after_pc);
        }
    } while (event == 0 && rest);
    *budget = rest;
    fflush(trace);
    return event;
}

/// The kernel runs a program.
uint32_t wasm2blood_guest_run(uint8_t *m, size_t mn, void *g, uint64_t cpu, uint64_t regs) {
    if (!ready) wasm2blood_guest_begin(m);
    return trace ? run_traced(m, mn, g, cpu, regs) : run(m, mn, g, cpu, regs);
}

/// The kernel changed what is mapped from `from` to `to`. It often says so for hundreds of pages between two runs of the guest,
/// and all that matters is that the translator knows before the next one. Returns 0 if it does not run at all.
static int record_flush(uint64_t *state, uint64_t from, uint64_t to) {
    enum { CHANGED = COUNTS + 12, CHANGES = 54288, MOST = 64 }; // As in cpu.blood.
    uint64_t n = state[CHANGED], *change = state + CHANGES + 2 * n;
    if (n > MOST) return 1;
    if (to >> 48) state[CHANGED] = MOST + 1;
    else if (n && change[-1] == from) change[-1] = to;
    else if (n == MOST) state[CHANGED] = MOST + 1;
    else { change[0] = from; change[1] = to; state[CHANGED] = n + 1; }
    return 1;
}

int wasm2blood_guest_flush(uint64_t from, uint64_t to) {
    return ready > 0 && record_flush(state, from, to);
}

// One worker per guest CPU. Task migration changes registers, never
// ownership of this CPU's code, mappings, jump sites or instruction log.
// 'local' holds only the public CPU fields, registers, a page for the
// decoder and one tracking byte per physical frame. No mutable slice of
// the shared address space is lent to the translator.
enum { REGS_AT = 64, REG_WORDS = 100, VECTORS = 39, LOCAL_BYTES = 8192 };
typedef struct {
    uint64_t *state;
    uint32_t *code, *tables;
    uint8_t *copies, *local;
    uint64_t last_pgd, prev_pages, prev_round;
    _Atomic uint64_t retired, translations, interpreted, invalidations;
    _Atomic uint64_t entries, fills, matches, lines, slices;
    _Atomic uint64_t rounds, inv_all, inv_pgd_same, inv_pgd_diff;
    _Atomic uint64_t inv_rng_small, inv_rng_big, inv_rng_hi, inv_ovf;
    _Atomic uint64_t root_chg, epoch_chg, ev0, ev1, ev2, ev7, ev9;
    _Atomic uint64_t match_fail, stale_after, page_allocs;
} processor;
static processor *processors;
static unsigned total;
static size_t local_bytes;
static int statistics;

enum { SMP_OPS = 32 };
static pthread_mutex_t smp_ops_lock = PTHREAD_MUTEX_INITIALIZER;
static struct { uint32_t kind, event; uint64_t count; } smp_ops[SMP_OPS];
static void note_smp_op(uint32_t w, uint32_t event) {
    uint32_t kind = w ? ((w & 0xffc00000) == 0xd5000000 ? w & ~31u : w & 0xffe0fc00) : 0;
    pthread_mutex_lock(&smp_ops_lock);
    for (int i = 0; i < SMP_OPS; i++) {
        if (!smp_ops[i].count) {
            smp_ops[i].kind = kind;
            smp_ops[i].event = event;
            smp_ops[i].count = 1;
            break;
        }
        if (smp_ops[i].kind == kind && smp_ops[i].event == event) {
            smp_ops[i].count++;
            break;
        }
    }
    pthread_mutex_unlock(&smp_ops_lock);
}

static _Thread_local uint64_t compared_pages, compared_lines, compared_fails;
static _Atomic int login_ready;
// Diagnostic only. The network worker reads the published counts,
// never registers, RAM or a translator's private state.
uint64_t wasm2blood_guest_turn(uint32_t counter) {
    if (!atomic_load(&login_ready)) return 0;
    if (counter == 99) {
        pthread_mutex_lock(&smp_ops_lock);
        memset(smp_ops, 0, sizeof smp_ops);
        pthread_mutex_unlock(&smp_ops_lock);
        return 0;
    }
    if (counter >= 100 && counter < 100 + 2 * SMP_OPS) {
        unsigned idx = (counter - 100) / 2;
        uint64_t out;
        pthread_mutex_lock(&smp_ops_lock);
        out = ((counter - 100) & 1) ? smp_ops[idx].count
            : (((uint64_t)smp_ops[idx].kind << 32) | smp_ops[idx].event);
        pthread_mutex_unlock(&smp_ops_lock);
        return out;
    }
    if (counter >= 54) return 0;
    processor *p = processors + (counter & 1);
    switch (counter >> 1) {
    case 0: return atomic_load(&p->translations);
    case 1: return atomic_load(&p->invalidations);
    case 2: return atomic_load(&p->retired);
    case 3: return atomic_load(&p->entries);
    case 4: return atomic_load(&p->fills);
    case 5: return atomic_load(&p->matches);
    case 6: return atomic_load(&p->lines);
    case 7: return atomic_load(&p->interpreted);
    case 8: return atomic_load(&p->slices);
    case 9: return atomic_load(&p->rounds);
    case 10: return atomic_load(&p->inv_all);
    case 11: return atomic_load(&p->inv_pgd_same);
    case 12: return atomic_load(&p->inv_pgd_diff);
    case 13: return atomic_load(&p->inv_rng_small);
    case 14: return atomic_load(&p->inv_rng_big);
    case 15: return atomic_load(&p->inv_rng_hi);
    case 16: return atomic_load(&p->inv_ovf);
    case 17: return atomic_load(&p->root_chg);
    case 18: return atomic_load(&p->epoch_chg);
    case 19: return atomic_load(&p->ev0);
    case 20: return atomic_load(&p->ev1);
    case 21: return atomic_load(&p->ev2);
    case 22: return atomic_load(&p->ev7);
    case 23: return atomic_load(&p->ev9);
    case 24: return atomic_load(&p->match_fail);
    case 25: return atomic_load(&p->stale_after);
    case 26: return atomic_load(&p->page_allocs);
    default: return 0;
    }
}

static void report_processors(void) {
    for (unsigned i = 0; i < total; i++) {
        processor *p = processors + i;
        fprintf(stderr, "smp-jit: cpu %u, native %llu, translations %llu, steps %llu, flushes %llu\n",
                i, (unsigned long long)atomic_load(&p->retired), (unsigned long long)atomic_load(&p->translations),
                (unsigned long long)atomic_load(&p->interpreted), (unsigned long long)atomic_load(&p->invalidations));
    }
}

// Called once, before starting any workers. In particular, macOS uses
// a single MAP_JIT region with disjoint, page-aligned partitions.
// Only the owner writes its partition and write protection is per thread.
void wasm2blood_guest_pool(uint32_t n, uint64_t address, uint64_t len, uint64_t closed, uint64_t epoch) {
    uint8_t *m = (uint8_t *)address;
    const char *wanted = getenv("LINUX_JIT");
    uint64_t host = features();
    if (wanted && *wanted == '0') return;
    if (!host) { fallback(wanted, "host CPU features"); return; }
    if (processors || !n || n > 32 || (len & 4095) || (epoch & 7) || epoch >= len) abort();
    uint32_t *arena = mmap(NULL, n * (CODE_WORDS * 4ul), PROT_READ | PROT_WRITE | PROT_EXEC,
                           MAP_PRIVATE | MAP_ANON
#ifdef __APPLE__
                           | MAP_JIT
#endif
                           , -1, 0);
    if (arena == MAP_FAILED) { fallback(wanted, "executable memory"); return; }
    // Optional metadata for the database sampler. Never dump code.
    const char *range = getenv("LINUX_JIT_RANGE");
    if (range) {
        int fd = open(range, O_WRONLY | O_CREAT | O_EXCL, 0600);
        if (fd < 0 || dprintf(fd, "%ld %llu %llu\n", (long)getpid(), (unsigned long long)(uintptr_t)arena,
                              (unsigned long long)(uintptr_t)(arena + n * (size_t)CODE_WORDS)) < 0 || close(fd)) {
            perror("recording the guest JIT range");
            exit(1);
        }
    }
    processors = calloc(n, sizeof *processors);
    if (!processors) abort();
    total = n;
    local_bytes = LOCAL_BYTES + (len >> 12);
    for (unsigned i = 0; i < n; i++) {
        processor *p = processors + i;
        p->code = arena + (size_t)i * CODE_WORDS;
        size_t bytes = STATE_WORDS * 8ul + TABLE_WORDS * 4ul + PAGES * 4096ul + local_bytes;
        uint8_t *area = map(bytes, PROT_READ | PROT_WRITE, 0);
        p->state = (uint64_t *)area;
        p->tables = (uint32_t *)(area + STATE_WORDS * 8ul);
        p->copies = (uint8_t *)(p->tables + TABLE_WORDS);
        p->local = p->copies + PAGES * 4096ul;
        init_state(p->state, p->code, p->tables, m, host | SHARED);
        p->state[RAM_SIZE] = len;
        p->state[CLOSED] = closed;
        p->state[EPOCH] = (uintptr_t)(m + epoch);
        p->state[VECTORS] = (uintptr_t)(p->local + REGS_AT + 288);
        wasm2blood_cpu_begin(p->state, STATE_WORDS, p->code, CODE_WORDS, p->tables, TABLE_WORDS);
    }
    statistics = range != NULL || getenv("LINUX_COUNTS") != NULL;
    if (statistics) atexit(report_processors);
    if (range && total == 2) atomic_store(&login_ready, 1);
}

void wasm2blood_guest_invalidate(uint64_t index, int64_t from, int64_t to) {
    if (index >= total) return;
    processor *p = processors + index;
    uint64_t ufrom = (uint64_t)from, uto = (uint64_t)to;
    if (to == -3) {
        if (statistics) atomic_fetch_add(&p->inv_all, 1);
        record_flush(p->state, 0, ~UINT64_C(0));
        return;
    }
    if (to == -2) {
        if (statistics) {
            if (p->last_pgd && p->last_pgd == ufrom) atomic_fetch_add(&p->inv_pgd_same, 1);
            else atomic_fetch_add(&p->inv_pgd_diff, 1);
            p->last_pgd = ufrom;
        }
        record_flush(p->state, 0, ~UINT64_C(0));
        return;
    }
    if (statistics) {
        enum { CHANGED = COUNTS + 12, MOST = 64 };
        if (uto >> 48) atomic_fetch_add(&p->inv_rng_hi, 1);
        else {
            uint64_t first = ufrom >> 12;
            uint64_t pages = ((uto + 4095) >> 12) - first;
            if (pages <= 64) atomic_fetch_add(&p->inv_rng_small, 1);
            else atomic_fetch_add(&p->inv_rng_big, 1);
            if (p->state[CHANGED] == MOST) atomic_fetch_add(&p->inv_ovf, 1);
        }
    }
    record_flush(p->state, ufrom, uto);
}

// Read only naturally aligned words of shared RAM. The caller checks
// bounds before a walk or before staging a whole instruction page.
typedef uint64_t lane __attribute__((may_alias));
uint64_t wasm2blood_cpu_word(uint64_t address) {
    return __atomic_load_n((lane *)address, __ATOMIC_ACQUIRE);
}

void wasm2blood_cpu_copy(uint8_t *dest, size_t size, uint64_t address) {
    for (size_t i = 0; i < size; i += 8) {
        uint64_t v = __atomic_load_n((lane *)(address + i), __ATOMIC_RELAXED);
        memcpy(dest + i, &v, 8);
    }
}

// Check exactly the 64-byte lines used by this translation. Avoid
// copying the whole page into the decoder on a cache hit. All access
// to shared memory stays inside the current worker's RAM slot.
uint32_t wasm2blood_cpu_matches(const uint8_t *saved, size_t size, uint64_t address, uint64_t lines) {
    if (size != 4096) abort();
    compared_pages++;
    while (lines) {
        compared_lines++;
        size_t start = (size_t)__builtin_ctzll(lines) * 64;
        uint64_t difference = 0;
        for (size_t at = start; at < start + 64; at += 8) {
            uint64_t word;
            memcpy(&word, saved + at, 8);
            difference |= word ^ __atomic_load_n((lane *)(address + at), __ATOMIC_RELAXED);
        }
        if (difference) { compared_fails++; return 0; }
        lines &= lines - 1;
    }
    return 1;
}

static void publish(uint8_t *to, const uint8_t *from, size_t size) {
    for (size_t i = 0; i < size; i += 8) {
        uint64_t v;
        memcpy(&v, from + i, 8);
        __atomic_store_n((lane *)(to + i), v, __ATOMIC_RELAXED);
    }
}

// Called only inside an active RAM slot. A poll can return 7 to yield
// the slot. The SMP emulator handles one step for 8 or the rest of the
// current budget for 9 (an exclusive sequence).
int64_t wasm2blood_guest_shared(uint64_t index, uint64_t cpu, uint64_t regs) {
    if (index >= total) return -1;
    processor *p = processors + index;
    uint64_t *s = p->state;
    uint8_t *mem = (uint8_t *)s[MEMORY], *m = p->local;
    if ((cpu | regs) & 7 || cpu > s[RAM_SIZE] - REGS_AT || regs > s[RAM_SIZE] - 8 * REG_WORDS) return -1;
    wasm2blood_cpu_copy(m, REGS_AT, (uintptr_t)(mem + cpu));
    const lane *fields = (const lane *)m;
    uint64_t irq = fields[2], budget = fields[3];
    if (!budget || budget >> 62 || !irq || (irq & 3) || irq > s[RAM_SIZE] - 4 ||
        (fields[0] | fields[1]) & 4095 || fields[0] >= s[RAM_SIZE] || fields[1] >= s[RAM_SIZE] - fields[0]) return -1;
    // Page table entries hold frame numbers relative to the start
    // of physical RAM. Bias the private table by that same amount.
    s[FRAME_TABLE] = (uintptr_t)(m + LOCAL_BYTES + (fields[0] >> 12));
    s[IRQ] = (uintptr_t)(mem + irq);
    uint64_t pending = wasm2blood_cpu_word((uintptr_t)(mem + (irq & ~UINT64_C(7))));
    if ((uint32_t)(pending >> ((irq & 4) * 8))) return -1;
    uint64_t epoch = wasm2blood_cpu_word(s[EPOCH]);
    if (s[SEEN] != epoch) {
        s[SEEN] = epoch;
        s[STALE] = 1;
        if (statistics) atomic_fetch_add(&p->epoch_chg, 1);
    }
    if (statistics && s[ROOT_WORD] != 0 &&
        (s[ROOT_WORD] != (uintptr_t)(mem + fields[0] + fields[1]) || s[PHYSICAL_WORD] != (uintptr_t)(mem + fields[0]))) {
        atomic_fetch_add(&p->root_chg, 1);
    }
    wasm2blood_cpu_copy(m + REGS_AT, 8 * REG_WORDS, (uintptr_t)(mem + regs));
    uint32_t event = wasm2blood_cpu_run(m, local_bytes, s, STATE_WORDS, p->code, CODE_WORDS, p->tables, TABLE_WORDS,
                                       p->copies, PAGES * 4096ul, 0, REGS_AT);
    publish(mem + regs, m + REGS_AT, 8 * REG_WORDS);
    publish(mem + cpu + 24, m + 24, event >= 7 ? 16 : 40);
    if (statistics) {
        atomic_fetch_add(&p->retired, budget - fields[3]);
        atomic_store(&p->translations, s[COUNTS + 2]);
        atomic_store(&p->entries, s[COUNTS]);
        atomic_store(&p->fills, s[COUNTS + 3]);
        atomic_store(&p->matches, compared_pages);
        atomic_store(&p->lines, compared_lines);
        atomic_store(&p->match_fail, compared_fails);
        atomic_fetch_add(&p->slices, 1);
        atomic_store(&p->invalidations, s[COUNTS + 4]);
        uint64_t rd = s[ROUND];
        if (rd > p->prev_round) atomic_fetch_add(&p->rounds, rd - p->prev_round);
        else if (rd < p->prev_round) atomic_fetch_add(&p->rounds, rd);
        p->prev_round = rd;
        if (s[STALE]) atomic_fetch_add(&p->stale_after, 1);
        uint64_t np = s[NEXT_PAGE];
        if (np > p->prev_pages) atomic_fetch_add(&p->page_allocs, np - p->prev_pages);
        else if (np < p->prev_pages) atomic_fetch_add(&p->page_allocs, np);
        p->prev_pages = np;
        if (event == 0) atomic_fetch_add(&p->ev0, 1);
        else if (event == 1) atomic_fetch_add(&p->ev1, 1);
        else if (event == 2) atomic_fetch_add(&p->ev2, 1);
        else if (event == 7) atomic_fetch_add(&p->ev7, 1);
        else if (event == 8) { atomic_fetch_add(&p->interpreted, 1); note_smp_op((uint32_t)s[HANDED_WORD], 8); }
        else if (event == 9) { atomic_fetch_add(&p->ev9, 1); note_smp_op((uint32_t)s[HANDED_WORD], 9); }
    }
    return event;
}
