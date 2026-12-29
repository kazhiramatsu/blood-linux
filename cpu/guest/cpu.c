// The guest's processor: memory for translated code, and the ways into it and back.
#include <errno.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#if defined(__APPLE__)
#include <libkern/OSCacheControl.h>
#include <pthread.h>
#elif defined(__aarch64__)
#include <sys/auxv.h>
#endif

enum { STATE_WORDS = 61440, CODE_WORDS = 16 << 20, PAGES = 4096, TABLE_WORDS = 32768 + PAGES * 1024 + PAGES * 67 };
enum { MEMORY = 46, CODE = 47, HOST = 48, NEXT_WORD = 49, NEXT_PAGE = 50, ROUND = 51, CODE_ADDRESS = 54, ITSELF = 61, TABLES = 62, COUNTS = 53248, NOWHERE = COUNTS + 8 };
enum { STARTS_AT = 32768, CAREFUL_AT = 4227072, WANDERS_AT = 4358144, LINES_AT = 4489216 }; // Of the tables, as in block.blood.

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

// The same at a multiple of `by`.
static void *map_at(size_t by, size_t size, int prot) {
    uint8_t *p = map(size + by, prot, 0);
    return p + (-(uintptr_t)p & (by - 1));
}

#if defined(__linux__)
// Translated code kept in a file, each part at a multiple of PART: this head with the code that all blocks share, then all
// the code, the pages and where their code starts, the marks behind them, and the copies of the pages.
enum { PART = 16384, SHARED = 2048 };
typedef struct {
    char magic[16];
    uint64_t host, next_word, next_page, round, shared;
    uint32_t code[SHARED];
} kept;
_Static_assert(sizeof(kept) <= PART, "the head of kept code");
static union { kept h; uint8_t bytes[PART]; } head;
static int kept_file = -1;
static uint64_t kept_at;
static int loaded;

static uint64_t up(uint64_t n) { return (n + PART - 1) & ~(uint64_t)(PART - 1); }

typedef struct { void *to; uint64_t size; } piece;
enum { PIECES = 6 };
static void pieces(piece p[PIECES]) {
    p[0] = (piece){code, up(head.h.next_word * 4)};
    p[1] = (piece){tables, up((STARTS_AT + head.h.next_page * 1024) * 4)};
    p[2] = (piece){tables + CAREFUL_AT, up(head.h.next_page * 32 * 4)};
    p[3] = (piece){copies, up(head.h.next_page * 4096)};
    p[4] = (piece){tables + WANDERS_AT, up(head.h.next_page * 32 * 4)};
    p[5] = (piece){tables + LINES_AT, up(head.h.next_page * 2 * 4)};
}


/// Writes the translated code to the file `f` at `at`. Returns how many bytes that takes, or 0 if there is nothing to keep.
uint64_t wasm2blood_guest_save(int f, uint64_t at) {
    if (ready <= 0 || (state[CODE] >> 32 & 0xffff) > SHARED) return 0;
    memset(&head, 0, sizeof head);
    kept *h = &head.h;
    memcpy(h->magic, "translated 1", 13);
    h->host = state[HOST]; h->next_word = state[NEXT_WORD]; h->next_page = state[NEXT_PAGE]; h->round = state[ROUND];
    h->shared = state[CODE] >> 32 & 0xffff;
    memcpy(h->code, code, h->shared * 4);
    piece p[PIECES];
    pieces(p);
    uint64_t to = at + PART;
    for (int i = 0; i < PIECES; i++)
        for (uint64_t done = 0; done < p[i].size;) {
            ssize_t n = pwrite(f, (uint8_t *)p[i].to + done, p[i].size - done, (off_t)to);
            if (n <= 0) return 0;
            done += (uint64_t)n; to += (uint64_t)n;
        }
    return pwrite(f, &head, PART, (off_t)at) == PART ? to - at : 0;
}

/// There is translated code in the file `f` at `at`. It is used if this translator would make the same.
void wasm2blood_guest_load(int f, uint64_t at) { kept_file = f; kept_at = at; }

static void load(void) {
    if (kept_file < 0 || sysconf(_SC_PAGESIZE) > PART) return;
    kept *h = &head.h;
    uint64_t shared = state[CODE] >> 32 & 0xffff;
    if (pread(kept_file, &head, PART, (off_t)kept_at) != PART || strcmp(h->magic, "translated 1") || h->host != state[HOST] || h->shared != shared
        || shared > SHARED || memcmp(h->code, code, shared * 4) || h->next_word >= CODE_WORDS || h->next_page > PAGES) { close(kept_file); return; }
    piece p[PIECES];
    pieces(p);
    uint64_t from = kept_at + PART;
    for (int i = 0; i < PIECES; i++) {
        if (!p[i].size) continue;
        if (mmap(p[i].to, p[i].size, PROT_READ | PROT_WRITE | (i ? 0 : PROT_EXEC), MAP_PRIVATE | MAP_FIXED, kept_file, (off_t)from) == MAP_FAILED) { perror("translated code"); abort(); }
        from += p[i].size;
    }
    close(kept_file);
    state[NEXT_WORD] = h->next_word; state[NEXT_PAGE] = h->next_page;
    loaded = 1;
    state[ROUND] = h->round + 1; // Every page is compared with its copy before its code runs.
}
#else // Memory for code cannot be a file's here.
uint64_t wasm2blood_guest_save(int f, uint64_t at) { return 0; }
void wasm2blood_guest_load(int f, uint64_t at) { close(f); }
static void load(void) {}
#endif

// Asks for large pages for the code. Not before the code of a snapshot is in its place: the first words that are written
// would clear a whole large page, only to lose it to the file.
static void large_code(void) {
#if defined(__linux__)
    const char *small = getenv("LINUX_SMALL");
    size_t files = loaded ? up(head.h.next_word * 4) : 0; // This much is the file's.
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
    if (f) { fwrite(code, 4, state[NEXT_WORD], f); fclose(f); }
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
#if defined(__aarch64__)
    if (!state) {
        state = map(STATE_WORDS * 8, PROT_READ | PROT_WRITE, 0);
        // Parts of a file at the same places of the windows in which the system maps files. The tables never have large pages: a
        // machine that goes on from a snapshot touches little of them, and to clear a large page takes a while.
        tables = map_at(65536, TABLE_WORDS * 4ul, PROT_READ | PROT_WRITE);
        copies = map_at(65536, PAGES * 4096ul, PROT_READ | PROT_WRITE);
#if defined(__APPLE__)
        code = map(CODE_WORDS * 4ul, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_JIT);
#else
        code = map_at(2ul << 20, CODE_WORDS * 4ul, PROT_READ | PROT_WRITE | PROT_EXEC); // Where a large page can begin.
#endif
    }
#endif
    at[0] = state; at[1] = tables; at[2] = copies; at[3] = code;
    size[0] = STATE_WORDS * 8; size[1] = TABLE_WORDS * 4ul; size[2] = PAGES * 4096ul; size[3] = CODE_WORDS * 4ul;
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
#if defined(__aarch64__)
    if (wanted && *wanted == '0') return;
    void *at[4];
    uint64_t size[4];
    wasm2blood_guest_memory(at, size);
#if defined(__APPLE__)
    state[HOST] = 1 | 2 | 4 | 8 | 16;
#else
    unsigned long has = getauxval(AT_HWCAP);
    state[HOST] = (has >> 7 & 1) | (has >> 8 & 1) << 1 | (has >> 3 & 1) << 2 | (has >> 6 & has >> 5 & 1) << 3 | (has >> 20 & 1) << 4;
#endif
    state[MEMORY] = (uint64_t)m;
    state[CODE_ADDRESS] = (uint64_t)code;
    state[ITSELF] = (uint64_t)state;
    state[TABLES] = (uint64_t)tables;
    static uint8_t nobodys[4096] __attribute__((aligned(4096)));
    state[NOWHERE] = (uint64_t)nobodys - EMPTY;
    wasm2blood_cpu_begin(state, STATE_WORDS, code, CODE_WORDS, tables, TABLE_WORDS);
    load();
    large_code();
    ready = 1;
    if (getenv("LINUX_COUNTS")) { counting = 1; atexit(counts); signal(SIGTERM, on_end); }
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
    sys_icache_invalidate(c + from, (to - from) * 4);
#else
    __builtin___clear_cache((char *)(c + from), (char *)(c + to));
#endif
}

void wasm2blood_cpu_enter(uint8_t *m, size_t mn, uint64_t *s, size_t sn, uint32_t *c, size_t cn, uint64_t at, uint64_t then) {
    ((void (*)(uint64_t *, uint32_t *, uint32_t *))c)(s, c + at, c + then);
    note(s[35], s[32], at);
}

// What the emulator was needed for: instructions, by the bits that say which one it is, and what happened then.
static struct { uint32_t word, event, one; unsigned long long times; } handed[256];
static void count_handed(uint32_t w, uint64_t budget, uint32_t event) {
    uint32_t kind = (w & 0xffc00000) == 0xd5000000 ? w & ~31u : w & 0xffe0fc00; // System instructions with their register.
    for (int i = 0; i < 256; i++) {
        if (!handed[i].times) { handed[i].word = kind; handed[i].event = event; handed[i].one = budget == 1; }
        if (handed[i].word == kind && handed[i].event == event && handed[i].one == (budget == 1)) { handed[i].times++; return; }
    }
}
static void say_handed(void) {
    for (int i = 0; i < 256 && handed[i].times; i++)
        fprintf(stderr, "handed over: %08x %llu times%s, event %u\n", handed[i].word, handed[i].times, handed[i].one ? "" : " with more", handed[i].event);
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
static struct { uint32_t number, asked; } *guards;
static uint8_t *broken; // How often
static size_t memory_size;
static struct sigaction others[2];

static void on_write(int signal, siginfo_t *info, void *context) {
    uint64_t at = (uint64_t)info->si_addr - (uint64_t)memory, page = at / page_size;
    if (at < memory_size && page < GUARDED && guards[page].number) {
        guards[page].number = 0;
        guards[page].asked = 0;
        ended_guards++;
        if (broken[page] < 20) broken[page]++;
        mprotect(memory + page * page_size, page_size, PROT_READ | PROT_WRITE);
    } else {
        sigaction(signal, &others[signal == SIGBUS], NULL); // The same happens again, and is not for us.
    }
}

static int guarding(void) {
    static int on = -1;
    if (on >= 0) return on;
    const char *wanted = getenv("LINUX_GUARD");
    on = 0;
    page_size = (uint64_t)sysconf(_SC_PAGESIZE);
    if ((wanted && *wanted == '0') || (uint64_t)memory % page_size) return 0;
    guards = map(GUARDED * sizeof *guards, PROT_READ | PROT_WRITE, 0);
    broken = map(GUARDED, PROT_READ | PROT_WRITE, 0);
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

uint32_t wasm2blood_cpu_guarded(uint64_t at) { return guards && at / page_size < GUARDED ? part_of(guards[at / page_size].number, at) : 0; }

uint32_t wasm2blood_cpu_guard(uint64_t at) {
    asked_guards++;
    if (!guarding()) return 0;
    uint64_t page = at / page_size;
    if (page >= GUARDED || ++guards[page].asked < 8u << broken[page]) return 0;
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
int wasm2blood_guest_flush(uint64_t from, uint64_t to) {
    enum { CHANGED = COUNTS + 12, CHANGES = 54288, MOST = 64 }; // As in cpu.blood.
    if (ready <= 0) return 0;
    uint64_t n = state[CHANGED], *change = state + CHANGES + 2 * n;
    if (n > MOST) return 1;
    if (to >> 48) state[CHANGED] = MOST + 1;
    else if (n && change[-1] == from) change[-1] = to;
    else if (n == MOST) state[CHANGED] = MOST + 1;
    else { change[0] = from; change[1] = to; state[CHANGED] = n + 1; }
    return 1;
}
