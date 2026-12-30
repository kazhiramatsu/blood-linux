#define _GNU_SOURCE
#include <fcntl.h>
#include <pthread.h>
#include <sched.h>
#include <unistd.h>
#include <setjmp.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>
#if defined(__APPLE__)
#include <libkern/OSCacheControl.h>
#include <mach-o/dyld.h>
#include <mach-o/getsect.h>
#else
#include <link.h>
#endif
typedef uint64_t u64; typedef uint32_t u32; typedef uint8_t u8;
typedef struct { u64 x[31], sp, pc; u32 nzcv, fpcr, fpsr, pad; u64 tpidr; u64 v[32][2]; } regs_t;
enum { SIZE = 64 << 20, CPU = 4096, REGS = 8192, PGD = 0x10000, CODE = 0x200000, SEVERAL_AT = 0x300000, IRQS_AT = 0x320000, DATA = 0x400000, STACK = 0x800000, IMAGE = 0x1000000 };
u32 wasm2blood_guest_run(u8 *m, size_t mn, void *g, u64 cpu, u64 regs);
int wasm2blood_guest_flush(u64 from, u64 to);
void wasm2blood_guest_begin(u8 *m);
u32 wasm2blood_test_plan(u32 w, u32 host);
static u8 *m; static u64 tables_at = PGD + 4096; static u64 handed;
static int program; // a whole program runs
static int moving; // code may be missing
static int parallel; // several processors run
static u32 one_instruction(u64 cpu, regs_t *r);
u64 wasm2blood_guest_save(int f, u64 at); void wasm2blood_guest_load(int f, u64 at);
static u32 cache_only(u64 cpu, regs_t *r);
u32 wasm2blood_kw_run(u8 *mm, size_t mn, void *g, u64 cpu, u64 regs) { if (parallel) return cache_only(cpu, (regs_t *)(mm + regs)); handed++; return program ? one_instruction(cpu, (regs_t *)(mm + regs)) : 1; }
static u64 *q(u64 at) { return (u64 *)(m + at); }
static void map_page(u64 va, u64 pa, u64 flags) {
    u64 t = PGD;
    for (int s = 39; s > 12; s -= 9) {
        u64 *e = q(t + (va >> s & 511) * 8);
        if (!*e) { *e = tables_at >> 12 << 10 | 1; tables_at += 4096; }
        t = *e >> 10 << 12;
    }
    *q(t + (va >> 12 & 511) * 8) = pa >> 12 << 10 | flags;
}
static int free_register(u32 w); static int field(u32 w, int at);
static u64 seed = 88172645463325252ull;
static u64 rnd(void) { seed ^= seed << 13; seed ^= seed >> 7; seed ^= seed << 17; return seed * 0x2545F4914F6CDD1Dull; }
static u32 *nat;
static void jit(int w) {
#if defined(__APPLE__)
    pthread_jit_write_protect_np(!w);
#endif
}
static sigjmp_buf back; static volatile sig_atomic_t caught;
static void on_signal(int s, siginfo_t *i, void *c) { caught = s; siglongjmp(back, 1); }
// The guest's code can only run on a processor that knows it. RECORD=file writes down there what it did, and REPLAY=file compares a
// translator for another processor with that. Both run the same tests with the same random numbers, and ask in the same order.
static FILE *record, *replay;
static void known(void *data, size_t size) {
    if (record) fwrite(data, 1, size, record);
    if (replay && fread(data, 1, size, replay) != size) { printf("the record ends early\n"); exit(1); }
}
static u64 agreed(u64 v) { known(&v, sizeof v); return v; }
static u64 digest(const u8 *p, size_t size) { u64 h = 1469598103934665603ull; for (size_t i = 0; i < size; i += 8) { h = (h ^ *(const u64 *)(p + i)) * 1099511628211ull; h ^= h >> 29; } return h; }
static int native_all(regs_t *r, const u32 *w, int count);
// Runs instructions on the processor, or says what it did: the registers that changed.
static int native_known(regs_t *r, const u32 *w, int count) {
    regs_t was = *r; u8 head[2] = {0, 0}, at[100]; u64 *before = (u64 *)&was, *now = (u64 *)r;
    if (!replay) head[0] = (u8)native_all(r, w, count);
    if (!record && !replay) return head[0];
    for (int i = 0; !head[0] && i < 100; i++) if (now[i] != before[i]) at[head[1]++] = (u8)i;
    known(head, 2);
    if (head[0]) return head[0];
    known(at, head[1]);
    for (int i = 0; i < head[1]; i++) known(&now[at[i]], 8);
    return 0;
}
#if !defined(__aarch64__)
static int native_all(regs_t *r, const u32 *w, int count) { printf("not translated: %08x at %llx\n", *w, (unsigned long long)r->pc); fflush(stdout); exit(1); }
#else
// Runs one instruction with all registers from r. The stack pointer holds r meanwhile.
static int native_all(regs_t *r, const u32 *w, int count) {
    static regs_t box __attribute__((aligned(4096))); static u64 saved[2];
    box = *r;
    jit(1);
    u32 *p = nat;
    *p++ = 0xa9b67bfd; // stp x29,x30,[sp,#-160]!
    for (int i = 0; i < 5; i++) *p++ = 0xa9000000 | (2 + i * 2) << 15 | (20 + i * 2) << 10 | 31 << 5 | (19 + i * 2);
    for (int i = 0; i < 4; i++) *p++ = 0x6d000000 | (12 + i * 2) << 15 | (9 + i * 2) << 10 | 31 << 5 | (8 + i * 2);
    *p++ = 0x910003e9; *p++ = 0xf9000029; // mov x9,sp; str x9,[x1]
    *p++ = 0x9100001f; // mov sp,x0
    *p++ = 0xd53b4409 ^ 0; // mrs x9,fpcr (ignored)
    *p++ = 0xb9400000 | 268 / 4 << 10 | 31 << 5 | 9; *p++ = 0xd51b4400 | 9;
    *p++ = 0xb9400000 | 272 / 4 << 10 | 31 << 5 | 9; *p++ = 0xd51b4420 | 9;
    *p++ = 0xb9400000 | 264 / 4 << 10 | 31 << 5 | 9; *p++ = 0xd51b4200 | 9;
    for (int i = 0; i < 32; i++) *p++ = 0x3dc00000 | (288 / 16 + i) << 10 | 31 << 5 | i;
    *p++ = 0xd5033f5f; // clrex
    for (int i = 0; i < 31; i++) if (i != 18) *p++ = 0xf9400000 | i << 10 | 31 << 5 | i;
    for (int i = 0; i < count; i++) *p++ = w[i];
    for (int i = 0; i < 31; i++) if (i != 18) *p++ = 0xf9000000 | i << 10 | 31 << 5 | i;
    for (int i = 0; i < 32; i++) *p++ = 0x3d800000 | (288 / 16 + i) << 10 | 31 << 5 | i;
    *p++ = 0xd53b4200 | 9; *p++ = 0xb9000000 | 264 / 4 << 10 | 31 << 5 | 9;
    *p++ = 0xd53b4420 | 9; *p++ = 0xb9000000 | 272 / 4 << 10 | 31 << 5 | 9;
    *p++ = 0xd51b4400 | 31;
    *p++ = 0xf9400000 | 256 / 8 << 10 | 31 << 5 | 9; // ldr x9,[sp,#256] : &saved
    *p++ = 0xf9400000 | 9 << 5 | 9; *p++ = 0x9100013f; // ldr x9,[x9]; mov sp,x9
    for (int i = 0; i < 5; i++) *p++ = 0xa9400000 | (2 + i * 2) << 15 | (20 + i * 2) << 10 | 31 << 5 | (19 + i * 2);
    for (int i = 0; i < 4; i++) *p++ = 0x6d400000 | (12 + i * 2) << 15 | (9 + i * 2) << 10 | 31 << 5 | (8 + i * 2);
    *p++ = 0xa8ca7bfd; *p++ = 0xd65f03c0;
    jit(0);
#if defined(__APPLE__)
    sys_icache_invalidate(nat, (char *)p - (char *)nat);
#else
    __builtin___clear_cache((char *)nat, (char *)p);
#endif
    u64 pc = box.pc; box.pc = (u64)saved; caught = 0;
    if (sigsetjmp(back, 1)) return caught;
    ((void (*)(regs_t *, u64 *))nat)(&box, saved);
    box.pc = pc; box.x[18] = r->x[18]; *r = box;
    return 0;
}
#endif
static int native(regs_t *r, u32 w) { return native_known(r, &w, 1); }
static u32 guest_run(regs_t *r, u64 budget) {
    memcpy(m + REGS, r, sizeof *r);
    *q(CPU) = 0; *q(CPU + 8) = PGD; *q(CPU + 16) = 0; *q(CPU + 24) = budget;
    unsigned long long before = handed;
    u32 e = wasm2blood_guest_run(m, SIZE, NULL, CPU, REGS);
    memcpy(r, m + REGS, sizeof *r);
    if (!program && e == 1 && handed == before) r->pc -= 4; // The SVC at the end of what is tested.
    return e;
}
static u64 value(void) {
    switch (rnd() % 6) { case 0: return rnd() % 64; case 1: return -(rnd() % 64); case 2: return (u32)rnd(); case 3: return 1ull << (rnd() % 64); case 4: return (u64)(int32_t)rnd(); default: return rnd(); }
}
// Numbers at the borders of floating point: 0, 1 and what is next to it, the smallest one with all its digits and its neighbours, the
// largest ones, infinity, and what is no number.
static const u64 doubles[] = {0, 0x3ff0000000000000, 0x3fefffffffffffff, 0x3ff0000000000001, 0x0010000000000000, 0x0010000000000001, 0x000fffffffffffff, 1, 0x7fefffffffffffff, 0x7ff0000000000000, 0x7ff8000000000000, 0x43e0000000000000, 0x41dfffffffc00000, 0x3fe0000000000000,
    0x43f0000000000000, 0x43efffffffffffff, 0x41f0000000000000, 0x41efffffffe00000, 0x41e0000000000000};
static const u32 floats[] = {0, 0x3f800000, 0x3f7fffff, 0x3f800001, 0x00800000, 0x00800001, 0x007fffff, 1, 0x7f7fffff, 0x7f800000, 0x7fc00000, 0x5f000000, 0x4f000000, 0x3f000000, 0x5f800000, 0x5f7fffff, 0x4f800000, 0x4f7fffff, 0x4effffff,
    0x38800000, 0x387fffff, 0x387fe000, 0x387ff000, 0x477fefff, 0x477ff000, 0x33000000, 0x33000001}; // The borders of 16 bits.
static void randomise(regs_t *r) {
    for (int i = 0; i < 31; i++) r->x[i] = value();
    r->sp = value() & ~15ull;
    r->nzcv = (u32)rnd() & 0xf0000000; r->fpcr = rnd() % 4 ? 0 : (u32)(rnd() % 4) << 22; r->fpsr = 0; r->pad = 0; r->tpidr = rnd();
    for (int i = 0; i < 32; i++) for (int j = 0; j < 2; j++) {
        u64 a = rnd() % 7; double d = (double)(int64_t)(rnd() % 2000) / 8 - 100; float f[2] = {(float)d, (float)(rnd() % 99)};
        if (a == 0) memcpy(&r->v[i][j], &d, 8); else if (a == 1) memcpy(&r->v[i][j], f, 8); else if (a == 5) r->v[i][j] = doubles[rnd() % 19] | rnd() << 63;
        else if (a == 6) r->v[i][j] = (u64)(floats[rnd() % 27] | (u32)rnd() << 31) << 32 | floats[rnd() % 27] | (u32)rnd() << 31; else r->v[i][j] = value();
    }
}
static int differ(regs_t *a, regs_t *b, const char *what, u32 w) {
    if (!memcmp(a, b, sizeof *a)) return 0;
    printf("%s %08x differs:", what, w);
    for (int i = 0; i < 32; i++) if (a->x[i] != b->x[i]) printf(" x%d %llx/%llx", i, (unsigned long long)a->x[i], (unsigned long long)b->x[i]);
    if (a->pc != b->pc) printf(" pc %llx/%llx", (unsigned long long)a->pc, (unsigned long long)b->pc);
    if (a->nzcv != b->nzcv) printf(" nzcv %x/%x", a->nzcv, b->nzcv);
    if (a->fpsr != b->fpsr || a->fpcr != b->fpcr) printf(" fpsr %x/%x fpcr %x/%x", a->fpsr, b->fpsr, a->fpcr, b->fpcr);
    for (int i = 0; i < 32; i++) if (memcmp(a->v[i], b->v[i], 16)) printf(" v%d %016llx%016llx/%016llx%016llx", i, (unsigned long long)a->v[i][1], (unsigned long long)a->v[i][0], (unsigned long long)b->v[i][1], (unsigned long long)b->v[i][0]);
    if (a->tpidr != b->tpidr) printf(" tpidr");
    printf("\n");
    return 1;
}
static const u64 GUEST = 0x400000;
static int field(u32 w, int at) { return w >> at & 31; }
static int free_register(u32 w) { for (int r = 2; ; r++) if (r != 18 && r != field(w, 0) && r != field(w, 5) && r != field(w, 10) && r != field(w, 16)) return r; }

// Instructions on registers. Two per slot: the instruction and SVC.
static int registers(int pages, u32 host) {
    static const int classes[] = {8, 9, 5, 13, 7, 15, 7, 15}; int bad = 0; long done = 0, undefined = 0, left = 0;
    for (int page = 0; page < pages; page++) {
        u32 *code = (u32 *)(m + CODE), words[512]; u32 how[512]; int n = 0;
        while (n < 512) {
            u32 w = (u32)rnd(); w = (w & ~(15u << 25)) | (u32)classes[rnd() % 8] << 25;
            // Vectors shifted by none or all of the bits of a lane, or nearly.
            if (rnd() % 16 == 0) w = 0x0f000400 | (w & 0x6000fbff) | ((8u << rnd() % 4) + (u32)(rnd() % 3 ? 0 : rnd() % 8)) << 16;
            // What multiplies or divides floating point.
            static const u32 products[] = {0x0e20cc00, 0x0ea0cc00, 0x2e20dc00, 0x2e20fc00, 0x1e200800, 0x1e201800, 0x1f000000, 0x1f208000};
            if (rnd() % 16 == 0) { u32 k = rnd() % 8; w = products[k] | (w & (k < 4 ? 0x405f03ff : k < 6 ? 0x005f03ff : 0x005f7fff)); }
            // One lane instead of all: sums that stay at the largest number, sums over a vector, distances, and products with a lane.
            static const struct { u32 word, open; } single[] = {{0x5e200c00, 0x20c003ff}, {0x5e202c00, 0x20c003ff}, {0x0e200c00, 0x60c003ff}, {0x0e202c00, 0x60c003ff},
                {0x7ea0d400, 0x005f03ff}, {0x7e30d800, 0x004003ff}, {0x5f809000, 0x007f0bff}, {0x5f801000, 0x007f4bff}, {0x0ee0e000, 0x401f03ff},
                {0x5e000000, 0x001f73ff}, {0x5e280800, 0x000033ff},
                // Floating point in all lanes and in one: with three registers, with 0, and one number from all or from two.
                {0x0e20c400, 0x60df3bff}, {0x0e20c400, 0x60df3bff}, {0x5e20c400, 0x20df3bff}, {0x0ea0c800, 0x604033ff}, {0x5ea0c800, 0x204033ff}, {0x6e30c800, 0x008033ff}, {0x7e30c800, 0x00c033ff}};
            if (rnd() % 8 == 0) { u32 k = rnd() % 18; w = single[k].word | (w & single[k].open) | (k < 4 ? rnd() % 32 << 16 : 0); }
            // Integers in all lanes and in one: three registers, lanes that become larger or smaller, two registers, sums of all, by a lane, by a number.
            static const struct { u32 word, open; } whole[] = {{0x0e200400, 0x60df7bff}, {0x0e208400, 0x60df3bff}, {0x0e200000, 0x60dff3ff}, {0x0e200800, 0x60c1f3ff}, {0x0e300800, 0x60c1f3ff},
                {0x0f000000, 0x60fffbff}, {0x0f000400, 0x607ffbff}, {0x5e200400, 0x20df7bff}, {0x5e208400, 0x20df3bff}, {0x5e200800, 0x20c1f3ff}, {0x5f000400, 0x207ffbff},
                // Products of four, and what SHA-512 and SHA-3 have.
                {0x0e809400, 0x601f03ff}, {0x0f80e000, 0x603f0bff}, {0xce608000, 0x001f0fff}, {0xcec08000, 0x3ff}, {0xce000000, 0x003f7fff}, {0xce800000, 0x001fffff}};
            if (rnd() % 6 == 0) { u32 k = rnd() % 17; w = whole[k].word | (w & whole[k].open); }
            // Rounding, and integers from numbers and the other way round: general registers, bits behind the point, all lanes and one.
            static const struct { u32 word, open; } turned[] = {{0x1e200000, 0x805f03ff}, {0x1e000000, 0x805fffff}, {0x1e244000, 0x004383ff}, {0x0e218800, 0x60c053ff}, {0x0e21a800, 0x60c013ff},
                {0x5e21a800, 0x20c013ff}, {0x5e21c800, 0x20c013ff}, {0x0f00e400, 0x607f1bff}, {0x5f00e400, 0x207f1bff}};
            if (rnd() % 8 == 0) { u32 k = rnd() % 9; w = turned[k].word | (w & turned[k].open); }
            if (rnd() % 64 == 0) w = 0x1e7e0000 | (w & 0x3ff);
            // Numbers of 16 bits: from them and to them.
            static const u32 halves[] = {0x1ee24000, 0x1ee2c000, 0x1e23c000, 0x0e217800, 0x4e217800, 0x0e216800, 0x4e216800};
            if (rnd() % 32 == 0) w = halves[rnd() % 7] | (w & 0x3ff);
            // One number to another register, which must not change where it came from.
            if (rnd() % 32 == 0) w = 0x1e204000 | (w & 0x4003ff);
            if (rnd() % 8 == 0) w |= 31; if (rnd() % 8 == 0) w |= 31 << 5;
            u32 h = wasm2blood_test_plan(w, host);
            if (!h) continue;
            int uses18 = ((h & 3) && field(w, 0) == 18) || ((h & 12) && field(w, 5) == 18) || ((h & 16) && field(w, 16) == 18) || ((h & 64) && field(w, 10) == 18);
            if (uses18) continue;
            words[n] = w; how[n] = h; code[n * 2] = w; code[n * 2 + 1] = 0xd4000001; n++;
        }
        wasm2blood_guest_flush(GUEST, GUEST + 4096);
        for (int i = 0; i < 512; i++) {
            u32 w = words[i], h = how[i], nw = w; regs_t a, b; randomise(&a); a.pc = GUEST + i * 8; a.x[18] = 0;
            int r = free_register(w); int sd = (h & 2) && field(w, 0) == 31, sn = (h & 8) && field(w, 5) == 31;
            if (sd) nw = (nw & ~31u) | r;
            if (sn) nw = (nw & ~(31u << 5)) | r << 5;
            b = a; if (sn) b.x[r] = a.sp;
            int s = native(&b, nw);
            if (s) { if (undefined++ < 40) printf("plan accepts %08x, the processor does not (signal %d)\n", w, s); bad++; continue; }
            if (sd) { u64 v = b.x[r]; b.sp = v; }
            if (sd || sn) b.x[r] = a.x[r];
            b.pc += 4;
            regs_t c = a; guest_run(&c, 1000);
            if (c.pc == a.pc) {
                // Nothing may have changed, and what the host's processor has told of an attempt has to be what the guest's one tells as well.
                left++; if (getenv("LEFT")) printf("left %08x\n", w);
                if (c.fpsr & ~b.fpsr) { printf("left %08x with fpsr %x, which has to be %x\n", w, c.fpsr, b.fpsr); bad++; }
                c.fpsr = a.fpsr; if (differ(&c, &a, "left", w)) bad++;
                continue;
            }
            if (differ(&c, &b, "registers", w)) bad++;
            done++;
            if (bad > 60) return bad;
        }
    }
    printf("instructions on registers: %ld agree with the processor, %ld were left to the emulator, %ld undefined\n", done, left, undefined);
    return bad;
}

// Instructions on registers that the processor knows and the plan does not.
static int unplanned(int count, u32 host) {
    static const int classes[] = {8, 9, 5, 13, 7, 15, 7, 15};
    for (int i = 0; i < count; i++) {
        u32 w = (u32)rnd(); w = (w & ~(15u << 25)) | (u32)classes[rnd() % 8] << 25;
        if (field(w, 0) == 18 || field(w, 5) == 18 || field(w, 16) == 18 || wasm2blood_test_plan(w, host) || (w & 0x1f000000) == 0x10000000) continue;
        regs_t a; randomise(&a);
        if (!native(&a, w)) printf("unplanned %08x\n", w);
    }
    return 0;
}

static int memory(int pages, u32 host) {
    int bad = 0; long done = 0, left = 0, faults = 0; static u8 keep[4 * 4096];
    u8 *data = m + DATA; u64 va = (u64)data;
    // The guest has these pages in other places, which do not follow each other: an access that goes on from one page to the next
    // as if they did gets something else.
    static const int places[] = {5, 1, 7, 3}; u8 *apart = m + DATA + 0x40000;
    for (int i = 0; i < 4; i++) map_page(va + i * 4096, DATA + 0x40000 + places[i] * 4096, 0xd7);
    wasm2blood_guest_flush(0, ~0ull);
    for (int page = 0; page < pages; page++) {
        u32 *code = (u32 *)(m + CODE), words[512];
        for (int n = 0; n < 512; n++) {
            u32 w = ((u32)rnd() & ~(5u << 25)) | 4u << 25; // x1x0
            switch (rnd() % 8) {
            case 0: w = (w & 0xc7ffffff) | 0x28000000; break; // pairs
            case 1: w = (w & 0xc0ffffff) | 0x08000000; w |= 31 << 10; if (rnd() & 1) w &= ~(1u << 21); break; // exclusive
            case 2: w = (w & 0xfffffc00) | 0x38200000 | (w & 0xc0000000); w &= 0xf8fffc00 | 0x3ff; break; // atomic
            case 3: w = (w & 0x40ffffff) | 0x0c000000 | ((u32)(rnd() & 1) << 24); if (rnd() & 1) w &= ~((31u << 16) | (1u << 23)); break; // structures
            default: w = (w & 0xc7ffffff) | 0x38000000; if (rnd() & 1) w = w & ~(0x3000000u) | 0x01000000; break;
            }
            words[n] = w; code[n * 2] = w; code[n * 2 + 1] = 0xd4000001;
        }
        wasm2blood_guest_flush(GUEST, GUEST + 4096);
        if (page % 7 == 0) wasm2blood_guest_flush(0, ~0ull);
        for (int i = 0; i < 512; i++) {
            u32 w = words[i], nw = w; int fp = w >> 26 & 1, kind = w >> 27 & 7;
            int rt = field(w, 0), rn = field(w, 5), rt2 = field(w, 10), rm = field(w, 16);
            if ((!fp && (rt == 18 || (kind == 5 && rt2 == 18))) || rn == 18 || rm == 18) continue;
            if (rm == rn) continue;
            if (!fp && (rt == rn || (kind == 5 && (rt == rt2 || rt2 == rn)))) continue;
            if (fp && kind == 5 && rt == rt2) continue;
            if (kind == 1 && !fp && (rm == rt || rm == rn)) continue;
            regs_t a, b; randomise(&a); a.pc = GUEST + i * 8; a.x[18] = 0;
            u64 at = va + 4096 + rnd() % 8192; if (rnd() % 4) at &= ~15ull; else if (rnd() % 2) at = va + 8192 - rnd() % 40;
            if (w >> 24 & 1 && kind == 7) at = va + (rnd() % 8192 & ~15ull);
            if (rn == 31) { at &= ~15ull; a.sp = at; } else a.x[rn] = at;
            if (rm != 31 && rm != rt) a.x[rm] = rnd() % 200 - 100;
            for (int j = 0; j < 4 * 512; j++) ((u64 *)data)[j] = value();
            memcpy(keep, data, sizeof keep);
            int r = free_register(w); b = a;
            if (rn == 31) { nw = (nw & ~(31u << 5)) | r << 5; b.x[r] = a.sp; }
            int s = native(&b, nw); u64 stored = agreed(digest(data, sizeof keep));
            memcpy(data, keep, sizeof keep);
            for (int j = 0; j < 4; j++) memcpy(apart + places[j] * 4096, data + j * 4096, 4096);
            regs_t c = a; guest_run(&c, 1000);
            for (int j = 0; j < 4; j++) memcpy(data + j * 4096, apart + places[j] * 4096, 4096);
            if (c.pc == a.pc) { left++; if (getenv("LEFT") && !s) printf("left %08x page %llu\n", w, (unsigned long long)((at & 4095))); continue; }
            if (s) { if (faults++ < 40) printf("memory: %08x runs translated, the processor says %d\n", w, s); bad++; if (bad > 60) return bad; continue; }
            if (rn == 31) { b.sp = b.x[r]; b.x[r] = a.x[r]; }
            b.pc += 4;
            if (digest(data, sizeof keep) != stored) { printf("memory %08x stores something else\n", w); bad++; }
            if (differ(&c, &b, "memory", w)) bad++;
            done++;
            if (bad > 60) return bad;
        }
    }
    // Atomic instructions of every size and order. The kernel's emulator would do them as well, but takes a hundred times as long.
    for (u32 k = 0; k < 4 * 4 * 9; k++) {
        u32 scale = k / 36, order = k / 9 % 4, op = k % 9, w = 0x38220023 | scale << 30 | order << 22 | (op == 8 ? 1u << 15 : op << 12);
        if (scale < 2 && op >= 4 && op < 8) continue; // The largest and the smallest of these sizes are left to it on some hosts.
        u32 *code = (u32 *)(m + CODE); code[0] = w; code[1] = 0xd4000001; wasm2blood_guest_flush(GUEST, GUEST + 4096);
        regs_t r; memset(&r, 0, sizeof r); r.pc = GUEST; r.sp = STACK; r.x[1] = va; guest_run(&r, 10);
        if (r.pc != GUEST + 4) { printf("memory: %08x was left to the emulator\n", w); bad++; }
    }
    for (int i = 0; i < 4; i++) map_page(va + i * 4096, DATA + i * 4096, 0xd7);
    wasm2blood_guest_flush(0, ~0ull);
    printf("loads and stores: %ld agree with the processor, %ld were left to the emulator, %ld faults\n", done, left, faults);
    return bad;
}

// Several accesses with one base register, among additions to it and other work.
static int sequences(int pages) {
    enum { LONG = 12, SLOTS = 1024 / (LONG + 1) }; int bad = 0; long done = 0, left = 0; static u8 keep[4 * 4096];
    u8 *data = m + DATA; u64 va = (u64)data;
    for (int page = 0; page < pages; page++) {
        u32 *code = (u32 *)(m + CODE); static u32 words[SLOTS][LONG], plain[SLOTS][LONG]; int bases[SLOTS];
        for (int i = 0; i < SLOTS; i++) {
            int rn = bases[i] = rnd() % 3 ? 31 : (int)(rnd() % 28), spare = 28; if (rn == 18) rn = bases[i] = 19;
            for (int j = 0; j < LONG; j++) {
                u32 w; int a, c; do a = rnd() % 28; while (a == 18 || a == rn); do c = rnd() % 28; while (c == 18 || c == rn || c == a);
                u32 loads = rnd() & 1; int n = (int)(rnd() % 24) - 8, way = 1 + rnd() % 3;
                switch (rnd() % 8) {
                case 0: w = (rnd() & 1 ? 0x91000000 : 0xd1000000) | (u32)(rnd() % 4) * 16 << 10 | rn << 5 | rn; break;
                case 1: w = 0x8b000000 | c << 16 | a << 5 | a; break;
                case 2: w = 0xa8000000 | way << 23 | loads << 22 | ((way == 2 ? n : n & ~1) & 127) << 15 | c << 10 | rn << 5 | a; break;
                case 3: w = 0xac000000 | way << 23 | loads << 22 | (n & 127) << 15 | c << 10 | rn << 5 | a; break;
                case 4: w = 0x38000000 | (u32)(rnd() & 3) << 30 | loads << 22 | (n * 16 & 511) << 12 | (rnd() & 1 ? 1 : 3) << 10 | rn << 5 | a; break;
                case 5: w = 0x3d800000 | loads << 22 | (u32)(rnd() % 12) << 10 | rn << 5 | a; break;
                case 6: w = 0x38000000 | (u32)(rnd() & 3) << 30 | loads << 22 | ((int)(rnd() % 100 - 50) & 511) << 12 | rn << 5 | a; break;
                default: w = 0x39000000 | (u32)(rnd() & 3) << 30 | loads << 22 | (u32)(rnd() % 40) << 10 | rn << 5 | a; break;
                }
                words[i][j] = w; if (rn == 31 && (w >> 24) != 0x8b) { u32 v = (w & ~(31u << 5)) | spare << 5; if ((w & 31) == 31 && (w >> 24 & 0x1f) == 0x11) v = (v & ~31u) | spare; w = v; }
                plain[i][j] = w; code[i * (LONG + 1) + j] = words[i][j];
            }
            code[i * (LONG + 1) + LONG] = 0xd4000001;
        }
        wasm2blood_guest_flush(GUEST, GUEST + 4096); if (page % 5 == 0) wasm2blood_guest_flush(0, ~0ull);
        for (int i = 0; i < SLOTS * 3; i++) {
            int k = i % SLOTS, rn = bases[k]; regs_t a, b; randomise(&a); a.pc = GUEST + k * (LONG + 1) * 4; a.x[18] = 0;
            u64 at = va + 2048 + rnd() % 12288 / 16 * 16; if (rn == 31) a.sp = at; else a.x[rn] = at;
            for (int j = 0; j < 4 * 512; j++) ((u64 *)data)[j] = rnd();
            memcpy(keep, data, sizeof keep);
            b = a; if (rn == 31) b.x[28] = a.sp;
            int s = native_known(&b, plain[k], LONG); u64 stored = agreed(digest(data, sizeof keep));
            memcpy(data, keep, sizeof keep);
            regs_t c = a; guest_run(&c, 1000);
            if (c.pc != a.pc + LONG * 4) { left++; continue; }
            if (s) { printf("sequence: signal %d\n", s); bad++; continue; }
            if (rn == 31) { b.sp = b.x[28]; b.x[28] = a.x[28]; }
            b.pc += LONG * 4;
            int wrong = digest(data, sizeof keep) != stored;
            if (wrong) printf("a sequence stores something else\n");
            if (differ(&c, &b, "sequence", words[k][0]) || wrong) { bad++; for (int j = 0; j < LONG; j++) printf(" %08x", words[k][j]); printf(" base %d at %llx\n", rn, (unsigned long long)(at & 4095)); }
            done++; if (bad > 10) return bad;
        }
    }
    printf("sequences: %ld agree with the processor, %ld were left to the emulator\n", done, left);
    return bad;
}

// Instructions that set the flags and others that use them, with work and branches ahead in between.
static int flags(int pages) {
    enum { LONG = 14, SLOTS = 1024 / (LONG + 1) }; static u32 words[SLOTS][LONG]; int bad = 0; long done = 0, left = 0;
    for (int page = 0; page < pages; page++) {
        u32 *code = (u32 *)(m + CODE);
        for (int i = 0; i < SLOTS; i++) {
            for (int j = 0; j < LONG; j++) {
                u32 a = rnd() % 12, b = rnd() % 24, c = rnd() % 16, sf = (u32)(rnd() & 1) << 31, cond = rnd() % 16, w; if (b >= 18) b = b - 18 + (rnd() % 4 ? 0 : 19); if (rnd() % 12 == 0) c = 31;
                u32 d = rnd() % 4 ? a : 31, ahead = 1 + rnd() % (LONG - j);
                switch (rnd() % 18) {
                case 16: w = (rnd() & 1 ? 0x1e602000 : 0x1e202000) | (rnd() & 1 ? c % 8 << 16 : 8) | b % 8 << 5; break; // fcmp
                case 17: w = (rnd() % 3 ? 0x1e600c00 | a : 0x1e600400 | (u32)(rnd() & 31)) | c % 8 << 16 | cond << 12 | b % 8 << 5; if (rnd() % 4 == 0) w = 0x1e602800 | c % 8 << 16 | b % 8 << 5 | a % 8; break; // fcsel, fccmp, fadd
                case 0: w = sf | 0x6b000000 | c << 16 | b << 5 | d; break; // subs
                case 1: w = sf | 0x2b000000 | c << 16 | (u32)(rnd() % 4) << 10 | b << 5 | d; break; // adds
                case 2: w = sf | 0x71000000 | (u32)(rnd() % 3) << 10 | b << 5 | d; break; // subs with a number
                case 3: w = sf | (rnd() & 1 ? 0x6a000000 : 0x6a200000) | c << 16 | b << 5 | d; break; // ands, bics
                case 4: w = sf | (rnd() & 1 ? 0x7a400000 : 0x3a400000) | c << 16 | cond << 12 | (u32)(rnd() & 1) << 11 | b << 5 | (u32)(rnd() % 16); break; // ccmp, ccmn
                case 5: w = sf | (rnd() & 1 ? 0x1a000000 : 0x5a000000) | (u32)(rnd() & 1) << 29 | c << 16 | b << 5 | a; break; // adc, sbc and with flags
                case 6: case 7: w = sf | 0x1a800000 | (u32)(rnd() & 1) << 30 | (u32)(rnd() & 1) << 10 | c << 16 | cond << 12 | b << 5 | a; if (rnd() % 4 == 0) w = sf | 0x1a9f07e0 | cond << 12 | a; break; // csel, cset
                case 8: case 9: w = 0x54000000 | ahead << 5 | cond; break;
                case 10: w = sf | (rnd() & 1 ? 0x34000000 : 0x35000000) | ahead << 5 | a; break;
                case 11: w = (rnd() & 1 ? 0x36000000 : 0x37000000) | sf | (u32)(rnd() % 32) << 19 | ahead << 5 | a; break;
                case 12: w = rnd() % 4 ? 0x14000000 | ahead : (rnd() & 1 ? 0xd53b4200 : 0xd51b4200) | a; if (w >> 24 == 0xd5 && rnd() % 2) w = (rnd() % 3 ? 0xd53b4420 : 0xd53b4400) | a; break;
                case 13: w = sf | 0x11000000 | (u32)(rnd() % 9) << 10 | b << 5 | a; break;
                case 14: w = sf | (rnd() & 1 ? 0x0b000000 : 0x4b000000) | c << 16 | b << 5 | a; break;
                default: w = rnd() & 1 ? sf | 0x2a0003e0 | c << 16 | a : 0xd2800000 | (u32)(rnd() % 65536) << 5 | a; break;
                }
                words[i][j] = code[i * (LONG + 1) + j] = w;
            }
            code[i * (LONG + 1) + LONG] = 0xd4000001;
        }
        wasm2blood_guest_flush(GUEST, GUEST + 4096);
        for (int i = 0; i < SLOTS * 4; i++) {
            int k = i % SLOTS; regs_t a, b; randomise(&a); a.pc = GUEST + k * (LONG + 1) * 4; a.x[18] = 0; if (rnd() & 1) a.x[1] = a.x[0]; if (rnd() & 1) a.x[3] = a.x[2] + rnd() % 3 - 1;
            b = a; int s = native_known(&b, words[k], LONG); b.pc += LONG * 4;
            if (s) { printf("flags: signal %d\n", s); bad++; continue; }
            regs_t c = a; guest_run(&c, 1000);
            if (c.pc != b.pc) { left++; continue; }
            if (differ(&c, &b, "flags", words[k][0])) { bad++; for (int j = 0; j < LONG; j++) printf(" %08x", words[k][j]); printf("\n"); }
            done++; if (bad > 10) return bad;
        }
    }
    printf("flags: %ld sequences agree with the processor, %ld were left to the emulator\n", done, left);
    return bad;
}

// Compiled functions, run by the processor and as a guest.
#if defined(__aarch64__)
#define ASM(...) __asm__(__VA_ARGS__)
#else
#define ASM(...) (void)v, (void)f
#endif
#define G __attribute__((noinline))
G u64 t_fib(u64 n) { return n < 2 ? n : t_fib(n - 1) + t_fib(n - 2); }
G u64 t_sum(u64 n) { u64 s = 0; for (u64 i = 0; i < n; i++) { s = s * 31 + (i ^ s >> 7); __asm__("" : "+r"(s)); } return s; }
G u64 t_sieve(u64 n, u8 *a) { u64 c = 0; for (u64 i = 0; i < n; i++) { a[i] = 1; __asm__("" : : : "memory"); } for (u64 i = 2; i < n; i++) if (a[i]) { c++; for (u64 j = i * i; j < n; j += i) a[j] = 0; } return c; }
G u64 t_float(u64 n) { double x = 0.5, y = 0; for (u64 i = 1; i < n; i++) { x = x * 3.7 * (1 - x); y += x / (double)i; } return (u64)(y * 1e9); }
G u64 t_sort(u64 n, u64 *a) { u64 x = 1; for (u64 i = 0; i < n; i++) { x = x * 6364136223846793005ull + 1442695040888963407ull; a[i] = x >> 40; }
    for (u64 g = n / 2; g; g /= 2) for (u64 i = g; i < n; i++) { u64 t = a[i], j = i; for (; j >= g && a[j - g] > t; j -= g) a[j] = a[j - g]; a[j] = t; } u64 h = 0; for (u64 i = 0; i < n; i++) h = h * 31 + a[i]; return h; }
G u64 t_switch(u64 n) { u64 s = 0; for (u64 i = 0; i < n; i++) { switch (i * 7 % 11) { case 0: s += 1; break; case 1: s ^= 3; break; case 2: s *= 5; break; case 3: s -= i; break; case 4: s += s >> 3; break; case 5: s ^= i << 2; break; case 6: s = ~s; break; case 7: s += 77; break; default: s++; } __asm__("" : "+r"(s)); } return s; }
G u64 t_atomic(u64 n, u32 *a) { a[0] = 0; for (u64 i = 0; i < n; i++) { u32 v, f; ASM("1: ldaxr %w0,[%2]\n add %w0,%w0,#3\n stlxr %w1,%w0,[%2]\n cbnz %w1,1b" : "=&r"(v), "=&r"(f) : "r"(a) : "memory"); } return a[0]; }
static const u32 K[64] = {0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
#define R(x, n) ((x) >> (n) | (x) << (32 - (n)))
G u64 t_sha(u64 n, u32 *w) { u32 h[8] = {1, 2, 3, 4, 5, 6, 7, 8}; for (u64 b = 0; b < n; b++) { for (int i = 0; i < 16; i++) w[i] = (u32)(b * 77 + i); for (int i = 16; i < 64; i++) w[i] = w[i - 16] + (R(w[i - 15], 7) ^ R(w[i - 15], 18) ^ w[i - 15] >> 3) + w[i - 7] + (R(w[i - 2], 17) ^ R(w[i - 2], 19) ^ w[i - 2] >> 10);
    u32 a = h[0], bb = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], k = h[7]; for (int i = 0; i < 64; i++) { u32 t = k + (R(e, 6) ^ R(e, 11) ^ R(e, 25)) + ((e & f) ^ (~e & g)) + K[i] + w[i], u = (R(a, 2) ^ R(a, 13) ^ R(a, 22)) + ((a & bb) ^ (a & c) ^ (bb & c)); k = g; g = f; f = e; e = d + t; d = c; c = bb; bb = a; a = t + u; }
    h[0] += a; h[1] += bb; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += k; } return (u64)h[0] << 32 | h[7]; }
static u64 place(u64 va) {
    u64 t = PGD;
    for (int s = 39; s >= 12; s -= 9) { u64 e = *q(t + (va >> s & 511) * 8); if (!(e & 1)) return 0; t = e >> 10 << 12; }
    return t + (va & 4095);
}
// In place of the kernel's emulator: SVC, and what the processor itself can do.
static u64 *general(regs_t *r, int n, int sp) { static u64 zero; if (n == 31 && !sp) { zero = 0; return &zero; } return n == 31 ? &r->sp : &r->x[n]; }
static int holds(u32 f, int cond) {
    int n = f >> 31 & 1, z = f >> 30 & 1, c = f >> 29 & 1, v = f >> 28 & 1, y;
    switch (cond >> 1) { case 0: y = z; break; case 1: y = c; break; case 2: y = n; break; case 3: y = v; break; case 4: y = c && !z; break; case 5: y = n == v; break; case 6: y = n == v && !z; break; default: return 1; }
    return y ^ (cond & 1);
}
enum { P_RD = 1, P_RD_SP = 2, P_RN = 4, P_RN_SP = 8, P_RM = 16, P_RA = 64 };
u32 wasm2blood_test_plan(u32 w, u32 host);
#if !defined(__aarch64__)
// Loads and stores on another processor. Mostly those whose bytes lie in two pages get here.
static int byte_by_byte(regs_t *r, u32 w) {
    int fp = w >> 26 & 1, rt = field(w, 0), rn = field(w, 5), pair = (w & 0x3a000000) == 0x28000000, size = (int)(w >> 30), opc = w >> 22 & 3, mode = w >> 10 & 3, load, sign = 0, count;
    u64 *base = general(r, rn, 1), from = *base, off;
    if (pair) {
        mode = w >> 23 & 3; load = opc & 1; sign = !fp && size == 1; count = fp ? 4 << size : size == 2 ? 8 : 4;
        off = (u64)((int64_t)((u64)(w >> 15) << 57) >> 57) * (u64)count; if (mode == 0 || mode == 2) mode = 0;
    } else if ((w & 0x3a000000) == 0x38000000) {
        load = fp ? opc & 1 : opc != 0; sign = !fp && opc >= 2; count = fp && opc >= 2 ? 16 : 1 << size;
        if (w >> 24 & 1) { off = (u64)(w >> 10 & 4095) * (u64)count; mode = 0; }
        else if (!(w >> 21 & 1)) { off = (u64)((int64_t)((u64)(w >> 12) << 55) >> 55); if (mode == 2) return 0; }
        else { if (mode != 2) return 0; u64 x = *general(r, field(w, 16), 0); int option = w >> 13 & 7; off = option == 2 ? (u32)x : option == 6 ? (u64)(int64_t)(int32_t)x : x; if (w >> 12 & 1) off *= (u64)count; mode = 0; }
    } else return 0;
    u64 at = mode == 1 ? from : from + off;
    for (int k = 0; k <= pair; k++) {
        int t = k ? field(w, 10) : rt; u8 bytes[16] = {0}; u64 *x = general(r, t, 0);
        if (!load) memcpy(bytes, fp ? (void *)r->v[t] : (void *)x, (size_t)count);
        for (int i = 0; i < count; i++) { u64 a = place(at + (u64)(k * count + i)); if (!a) { printf("%08x at %llx: nothing at %llx\n", w, (unsigned long long)r->pc, (unsigned long long)at); exit(1); } if (load) bytes[i] = m[a]; else m[a] = bytes[i]; }
        if (load && fp) memcpy(r->v[t], bytes, 16);
        if (load && !fp) { u64 v; memcpy(&v, bytes, 8); if (sign) { int n = 64 - count * 8; v = (u64)((int64_t)(v << n) >> n); if (!pair && opc == 3) v = (u32)v; } *x = v; }
    }
    if (mode) *base = from + off;
    r->pc += 4;
    return 1;
}
#endif
// In place of the kernel's emulator: branches here, everything else by the processor itself, an instruction at a time.
static u32 one_step(regs_t *r) {
    if (r->pc & 3) return 5;
    u64 at = place(r->pc), pc = r->pc;
    if (!at && moving) { *q(CPU + 24) += 1; *q(CPU + 40) = 2 | 2ull << 32; *q(CPU + 48) = pc; return 2; }
    if (!at) { printf("no code at %llx\n", (unsigned long long)pc); exit(1); }
    { u64 t = PGD; for (int s = 39; s > 12; s -= 9) t = *q(t + (pc >> s & 511) * 8) >> 10 << 12;
      if (!(*q(t + (pc >> 12 & 511) * 8) & 0x40)) { *q(CPU + 24) += 1; *q(CPU + 40) = 2 | 2ull << 32; *q(CPU + 48) = pc; return 2; } }
    u32 w = *(u32 *)(m + at); static u32 seen[64]; static int kinds;
    int rd = field(w, 0), rn = field(w, 5);
    if (w == 0xd4000001) { r->pc += 4; return 1; }
    if ((w & 0x7c000000) == 0x14000000) { if (w >> 31) r->x[30] = pc + 4; r->pc = pc + ((int64_t)((u64)w << 38) >> 36); return 0; }
    if ((w & 0xff000010) == 0x54000000) { r->pc = holds(r->nzcv, w & 15) ? pc + ((int64_t)((u64)(w >> 5) << 45) >> 43) : pc + 4; return 0; }
    if ((w & 0x7e000000) == 0x34000000) { u64 v = *general(r, rd, 0); if (!(w >> 31)) v = (u32)v; r->pc = (v != 0) == (w >> 24 & 1) ? pc + ((int64_t)((u64)(w >> 5) << 45) >> 43) : pc + 4; return 0; }
    if ((w & 0x7e000000) == 0x36000000) { u64 v = *general(r, rd, 0) >> ((w >> 31) << 5 | (w >> 19 & 31)) & 1; r->pc = v == (w >> 24 & 1) ? pc + ((int64_t)((u64)(w >> 5) << 50) >> 48) : pc + 4; return 0; }
    if ((w & 0xff9ffc1f) == 0xd61f0000) { u64 to = *general(r, rn, 0); if ((w >> 21 & 3) == 1) r->x[30] = pc + 4; r->pc = to; return 0; }
    if ((w & 0x1f000000) == 0x10000000) { int64_t n = (int64_t)((u64)(w >> 5) << 45) >> 43 | (w >> 29 & 3); if (rd != 31) r->x[rd] = w >> 31 ? (pc & ~4095ull) + (n << 12) : pc + n; r->pc += 4; return 0; }
    if ((w & 0xffffff00) == 0xd50b7500 || (w & 0xffffff00) == 0xd50b7b00) { r->pc += 4; return 0; }
    if ((w & 0xffffffe0) == 0xd53b00e0) { if (rd != 31) r->x[rd] = 4; r->pc += 4; return 0; } // DCZID_EL0
    if ((w & 0xffffffe0) == 0xd50b7420) { memset(m + place(*general(r, rd, 0) & ~63ull), 0, 64); r->pc += 4; return 0; }
    if ((w & 0xffffffe0) == 0xd53bd040) { if (rd != 31) r->x[rd] = r->tpidr; r->pc += 4; return 0; }
    if ((w & 0xffffffe0) == 0xd51bd040) { r->tpidr = *general(r, rd, 0); r->pc += 4; return 0; }
#if !defined(__aarch64__)
    if (byte_by_byte(r, w)) return 0;
    if ((w & 0xffffffe0) == 0xd53b4420) { if (rd != 31) r->x[rd] = r->fpsr; r->pc += 4; return 0; }
    if ((w & 0xffffffe0) == 0xd51b4420) { r->fpsr = (u32)*general(r, rd, 0); r->pc += 4; return 0; }
    if ((w & 0xffffffe0) == 0xd51b4400) { r->fpcr = (u32)*general(r, rd, 0); r->pc += 4; return 0; }
#endif
    regs_t c = *r; u32 v = w; int status = -1;
    // There is one thread: an exclusive store always succeeds, and becomes a plain one.
    if ((w & 0x3fe00000) == 0x08000000) { status = field(w, 16); v = w = w | 0x009ffc00; }
    if ((w >> 25 & 5) == 4) { // Loads and stores. Pages next to each other are next to each other in our memory.
        if ((w & 0x3b000000) == 0x18000000) { printf("a literal at %llx\n", (unsigned long long)pc); exit(1); }
        int fp = w >> 26 & 1, base = 2, two = 2; u64 from = *general(r, rn, 1);
        while (base == 18 || base == rd || base == field(w, 10) || base == field(w, 16)) base++;
        two = base + 1; while (two == 18 || two == rd || two == field(w, 10) || two == field(w, 16)) two++;
        int three = two + 1; while (three == 18 || three == rd || three == field(w, 10) || three == field(w, 16)) three++;
        u64 off = 0; int by_register = (w & 0x3b200c00) == 0x38200800;
        if (by_register) { u64 i = *general(r, field(w, 16), 0); int o = w >> 13 & 7, size = fp && w >> 23 & 1 ? 4 : (int)(w >> 30); if (o == 2) i = (u32)i; if (o == 6) i = (u64)(int64_t)(int32_t)i; off = i << (w >> 12 & 1 ? size : 0); v = (w & 0xc4c00000) | 0x39000000 | rd; }
        // Where it really goes decides which of our pages it is.
        if ((w & 0x3b000000) == 0x39000000) { int size = fp && w >> 23 & 1 ? 4 : (int)(w >> 30); off = (u64)(w >> 10 & 0xfff) << size; }
        else if ((w & 0x3b200000) == 0x38000000) { off = (w >> 10 & 3) == 1 ? 0 : (u64)((int64_t)((u64)(w >> 12) << 55) >> 55); }
        else if ((w & 0x3a000000) == 0x28000000) { int scale = fp ? 2 + (int)(w >> 30) : 2 + (int)(w >> 31); off = (w >> 23 & 3) == 1 ? 0 : (u64)((int64_t)((u64)(w >> 15) << 57) >> 57 << scale); }
        if (!place(from + off)) { printf("%08x at %llx: nothing at %llx\n", w, (unsigned long long)pc, (unsigned long long)(from + off)); exit(1); }
        u64 by = (u64)m + place(from + off) - (from + off), start = from + off; static u8 both[256] __attribute__((aligned(16)));
        int across = (start & 4095) > 4096 - 64; // Its bytes may lie in two pages, wherever they are.
        if (across) { for (int i = 0; i < 64; i++) { u64 a = place(start + i); both[64 + (start & 15) + i] = a ? m[a] : 0; } by = (u64)both + 64 + (start & 15) - start; }
        c.x[base] = by_register ? from + off + by : from + by;
        v = (v & ~(31u << 5)) | base << 5;
        int pair = (w & 0x3a000000) == 0x28000000, r18 = !fp && rd == 18, s18 = !fp && pair && field(w, 10) == 18;
        if (r18) { c.x[two] = r->x[18]; v = (v & ~31u) | two; }
        if (s18) { c.x[three] = r->x[18]; v = (v & ~(31u << 10)) | three << 10; }
        if ((w & 0x3f000000) == 0x08000000 && field(w, 16) == 18) { printf("%08x at %llx: x18\n", w, (unsigned long long)pc); exit(1); }
        if (native(&c, v)) { printf("%08x at %llx: a fault\n", w, (unsigned long long)pc); exit(1); }
        if (across && ((w & 0x3f000000) == 0x08000000 || (w & 0x3a000000) == 0x28000000 ? !(w >> 22 & 1) : (w & 0xbf000000) == 0x0c000000 || (w & 0xbf000000) == 0x0d000000 ? !(w >> 22 & 1) : (w >> 22 & 3) == 0 || (fp && (w >> 22 & 3) == 2)))
            for (int i = 0; i < 64; i++) { u64 a = place(start + i); if (a) m[a] = both[64 + (start & 15) + i]; }
        u64 to = by_register ? from : c.x[base] - by, got = c.x[two], got2 = c.x[three];
        c.x[base] = r->x[base]; c.x[two] = r->x[two]; c.x[three] = r->x[three];
        if (r18) c.x[18] = got;
        if (s18) c.x[18] = got2;
        if (to != from) *general(&c, rn, 1) = to;
        if (status >= 0 && status != 31) c.x[status] = 0;
        c.pc = pc + 4; *r = c; return 0;
    }
    u32 h = wasm2blood_test_plan(w, 31);
    if (h) {
        int spare[4], k = 0; for (int i = 2; k < 4; i++) if (i != 18 && i != rd && i != rn && i != field(w, 16) && i != field(w, 10)) spare[k++] = i;
        int d = h & (P_RD | P_RD_SP), dsp = (h & P_RD_SP) && rd == 31, nsp = (h & P_RN_SP) && rn == 31;
        int md = d && (rd == 18 || dsp), mn = (h & (P_RN | P_RN_SP)) && (rn == 18 || nsp), mm = (h & P_RM) && field(w, 16) == 18, ma = (h & P_RA) && field(w, 10) == 18;
        if (md) { c.x[spare[0]] = dsp ? r->sp : r->x[18]; v = (v & ~31u) | spare[0]; }
        if (mn) { c.x[spare[1]] = nsp ? r->sp : r->x[18]; v = (v & ~(31u << 5)) | spare[1] << 5; }
        if (mm) { c.x[spare[2]] = r->x[18]; v = (v & ~(31u << 16)) | spare[2] << 16; }
        if (ma) { c.x[spare[3]] = r->x[18]; v = (v & ~(31u << 10)) | spare[3] << 10; }
        if (native(&c, v)) { printf("illegal %08x at %llx\n", w, (unsigned long long)pc); exit(1); }
        u64 got = c.x[spare[0]]; for (int i = 0; i < 4; i++) c.x[spare[i]] = r->x[spare[i]];
        if (md) { if (dsp) c.sp = got; else c.x[18] = got; }
        c.pc = pc + 4; *r = c; return 0;
    }
    int known = 0; for (int i = 0; i < kinds; i++) known |= seen[i] == w;
    if (!known && kinds < 64) { seen[kinds++] = w; fprintf(stderr, "[not known to the translator: %08x]\n", w); }
    if (native(&c, w)) { printf("illegal %08x at %llx\n", w, (unsigned long long)pc); exit(1); }
    c.pc = pc + 4; *r = c; return 0;
}
// MIX=1 with REF=1: what kinds of instructions a program runs, and where its branches go.
static u64 mixed[16], mix_blocks; static const char *const kinds[16] = {"other", "load or store, base sp", "load or store, other base", "b here", "b to another page", "bl here", "bl to another page", "ret", "br or blr", "conditional, taken here", "conditional, taken to another page", "conditional, not taken", "taken backwards", "exclusive or atomic", "vector register to or from memory", "the same base as the access before"};
static void show_mix(void) { u64 all = 0; for (int i = 0; i < 12; i++) all += mixed[i]; for (int i = 0; i < 16; i++) fprintf(stderr, "%6.2f%%  %s\n", 100.0 * (double)mixed[i] / (double)all, kinds[i]); fprintf(stderr, "%.2f instructions from one jump to the next\n", (double)all / (double)mix_blocks); }
static void mix(u32 w, u64 pc, u64 next) {
    static int begun, before = -1; if (!begun++) atexit(show_mix);
    int far = next >> 12 != pc >> 12, went = next != pc + 4, kind = 0;
    if ((w >> 25 & 5) == 4) { int base = w >> 5 & 31; kind = base == 31 ? 1 : 2; if (base == before) mixed[15]++; before = base; if (w >> 26 & 1) mixed[14]++; if ((w >> 24 & 0x3f) == 8 || (w & 0x3b200c00) == 0x38200000) mixed[13]++; }
    else if (w >> 26 == 5) kind = 3 + far; else if (w >> 26 == 37) kind = 5 + far;
    else if ((w & 0xfffffc1f) == 0xd65f0000) kind = 7; else if ((w & 0xffdffc1f) == 0xd61f0000) kind = 8;
    else if (w >> 24 == 0x54 || (w >> 25 & 0x3f) == 0x1a || (w >> 25 & 0x3f) == 0x1b) kind = went ? 9 + far : 11;
    if (kind >= 3 && kind != 11) { mix_blocks++; before = -1; if (next <= pc) mixed[12]++; }
    mixed[kind]++;
}
static u32 one_instruction(u64 cpu, regs_t *r) {
    if (getenv("HANDED") && !getenv("REF")) { u64 a = place(r->pc); u32 w = a ? *(u32 *)(m + a) : 0; fprintf(stderr, "handed %08x at %llx, %llu left\n", w, (unsigned long long)r->pc, (unsigned long long)*q(cpu + 24)); }
    if (getenv("MIX")) while (*q(cpu + 24)) {
        u64 pc = r->pc, at = place(pc); u32 w = at ? *(u32 *)(m + at) : 0;
        --*q(cpu + 24); u32 e = one_step(r); mix(w, pc, r->pc); if (e) return e;
    }
#if !defined(__aarch64__)
    // Often only the number of instructions ran out: then translated code goes on with a new one. Unless it comes back at once.
    static u64 asked;
    if (program && !moving) {
        if (asked != *q(cpu + 32) + 1) { asked = *q(cpu + 32) + 1; return 77; }
        asked = 0; *q(cpu + 24) = 1;
    }
#endif
    while (*q(cpu + 24)) { --*q(cpu + 24); u32 e = one_step(r); if (e) return e; }
    return 0;
}
static u8 *user(u64 va) { u64 a = place(va); if (!a) { printf("a system call with a bad address %llx\n", (unsigned long long)va); exit(1); } return m + a; }
static u64 pages_at = IMAGE, spare_pages[1 << 16]; static int spares;
static void unmap(u64 va, u64 size) {
    for (u64 a = va; a < va + size; a += 4096) if (place(a)) { spare_pages[spares++] = place(a); map_page(a, 0, 0); }
    wasm2blood_guest_flush(va, va + size);
}
static u64 mapped[1 << 16]; static int mappeds;
// What a kernel does when it copies a page on the first write to it: the same address, another place. The old place is spoilt.
static void move_page(void) {
    if (!mappeds) return;
    u64 va = mapped[rnd() % 3 ? mappeds - 1 - rnd() % (mappeds < 8 ? mappeds : 8) : rnd() % mappeds], from = place(va), t = PGD; if (!from) return;
    for (int s = 39; s > 12; s -= 9) t = *q(t + (va >> s & 511) * 8) >> 10 << 12;
    u64 *e = q(t + (va >> 12 & 511) * 8), to = spares ? spare_pages[0] : pages_at; if (to == pages_at) pages_at += 4096;
    memcpy(m + to, m + from, 4096); memset(m + from, 0xee, 4096); *e = to >> 12 << 10 | (*e & 1023);
    if (spares) { memmove(spare_pages, spare_pages + 1, (size_t)(spares - 1) * 8); spare_pages[spares - 1] = from; } else spare_pages[spares++] = from;
    if (rnd() % 4) wasm2blood_guest_flush(va, va + 4096); else wasm2blood_guest_flush(0, ~0ull);
}
static void map_new(u64 va, u64 size) { for (u64 a = va & ~4095ull; a < va + size; a += 4096) if (!place(a)) { u64 to = spares ? spare_pages[--spares] : pages_at; if (to == pages_at) pages_at += 4096; mapped[mappeds++ & 65535] = a; map_page(a, to, getenv("REF") ? 0xdf : 0x1f); memset(m + to, 0, 4096); if (pages_at > SIZE) { printf("memory is used up\n"); exit(1); } } }
// Runs a static program with a few system calls.
static int run_program(char **argv) {
    FILE *f = fopen(argv[0], "rb"); if (!f) return 1; static u8 file[4 << 20]; size_t size = fread(file, 1, sizeof file, f); fclose(f); (void)size;
    u64 shift = getenv("SHIFT") ? strtoull(getenv("SHIFT"), NULL, 0) : 0, high = getenv("HIGH") ? strtoull(getenv("HIGH"), NULL, 0) : 0;
    u64 base = getenv("TOP") ? 0xffff80000000ull + (high * 7919 % 100000 << 12) : 0x5555550000ull + (high << 12), top = 0, entry = *(u64 *)(file + 24) + base, ph = *(u64 *)(file + 32); int n = *(uint16_t *)(file + 56);
    program = 1;
    for (int i = 0; i < n; i++) { u8 *h = file + ph + i * 56; if (*(u32 *)h != 1) continue; u64 off = *(u64 *)(h + 8), va = *(u64 *)(h + 16) + base, fs = *(u64 *)(h + 32), ms = *(u64 *)(h + 40);
        map_new(va, ms); for (u64 k = 0; k < fs; k++) *user(va + k) = file[off + k]; if (va + ms > top) top = va + ms; }
    u64 faults = 0;
    u64 brk0 = ((top + 4095) & ~4095ull) + (getenv("TOP") ? high * 31 % 8192 << 12 : 0), brk = brk0, maps = getenv("TOP") ? base - (high * 13 % 512 << 12) : 0x7f0000000000ull + (high * 77 % 4096 << 12), stack = (high ? 0xffff00000000ull : 0x7fff00000000ull) + 0xff00000 + (high * 131 % 65536 << 12);
    // The same places in the translator's TLB for the stack, the data and the heap, or nearly so.
    if (getenv("NEAR") && atoi(getenv("NEAR"))) {
        u64 page = (brk0 >> 12) + (u64)atoi(getenv("NEAR")), like = page ^ page >> 12, *both[2] = {&stack, &maps};
        for (int i = 0; i < 2; i++) *both[i] = (*both[i] >> 24 << 24) | ((like + i * 32 ^ *both[i] >> 24) & 4095) << 12;
    }
    map_new(stack - 0x40000, 0x40000);
    u64 sp = stack - 4096, args[32]; int argc = 0; for (; argv[argc]; argc++) { args[argc] = sp; for (char *c = argv[argc];; c++) { *user(sp++) = (u8)*c; if (!*c) break; } }
    sp = stack - 8192 - shift * 16; u64 words[80]; int k = 0; words[k++] = argc; for (int i = 0; i < argc; i++) words[k++] = args[i]; words[k++] = 0; words[k++] = 0;
    u64 aux[] = {3, base + ph, 4, 56, 5, n, 6, 4096, 9, entry, 16, 0xff, 25, stack - 4096, 11, 0, 12, 0, 13, 0, 14, 0, 23, 0, 0, 0}; for (unsigned i = 0; i < sizeof aux / 8; i++) words[k++] = aux[i];
    for (int i = 0; i < k; i++) *(u64 *)user(sp + i * 8) = words[i];
    regs_t r; memset(&r, 0, sizeof r); r.pc = entry; r.sp = sp; wasm2blood_guest_flush(0, ~0ull);
    u64 slice = getenv("SLICE") ? strtoull(getenv("SLICE"), NULL, 0) : 1 << 20;
    FILE *states = getenv("STATES") ? fopen(getenv("STATES"), "wb") : NULL; u64 turn = 0, stop = getenv("STOP") ? strtoull(getenv("STOP"), NULL, 0) : 0;
    for (;;) {
        u32 e;
        if (getenv("FLUSH")) for (int i = 0; i < 6; i++) move_page();
        if (getenv("REF")) { *q(CPU + 24) = slice; e = one_instruction(CPU, &r); } else e = guest_run(&r, slice);
        if (e == 2) { // As the kernel does: the first access and the first write to a page are noted in its entry.
            u64 va = *q(CPU + 48), t = PGD; faults++;
            for (int s = 39; s > 12; s -= 9) { u64 x = *q(t + (va >> s & 511) * 8); if (!(x & 1)) { printf("a fault at %llx, pc %llx\n", (unsigned long long)va, (unsigned long long)r.pc); exit(1); } t = x >> 10 << 12; }
            u64 *x = q(t + (va >> 12 & 511) * 8), was = *x; *x |= *q(CPU + 40) >> 32 == 1 ? 0xc0 : 0x40;
            if (*x == was) { printf("a fault at %llx for nothing, pc %llx\n", (unsigned long long)va, (unsigned long long)r.pc); exit(1); }
            wasm2blood_guest_flush(va & ~4095ull, (va & ~4095ull) + 4096); continue;
        }
        if (states) { u64 h = 1469598103934665603ull; for (unsigned i = 0; i < sizeof r / 8; i++) h = (h ^ ((u64 *)&r)[i]) * 1099511628211ull; u64 line[4] = {turn, r.pc, h, e}; fwrite(line, 32, 1, states); if (++turn == stop) { for (int i = 0; i < 32; i++) fprintf(stderr, "x%d=%llx\n", i, (unsigned long long)((u64 *)&r)[i]); fprintf(stderr, "pc=%llx\nflags=%x fpsr=%x\n", (unsigned long long)r.pc, r.nzcv, r.fpsr); for (int i = 0; i < 64; i++) fprintf(stderr, "v%d.%d=%llx\n", i / 2, i % 2, (unsigned long long)((u64 *)((u8 *)&r + 288))[i]); fclose(states); exit(3); } }
        if (e != 1) continue;
        if (getenv("CALLS")) fprintf(stderr, "[call %llu %llx %llx %llx]\n", (unsigned long long)r.x[8], (unsigned long long)r.x[0], (unsigned long long)r.x[1], (unsigned long long)r.x[2]);
        u64 *x = r.x, a = x[0]; int64_t v = -38;
        switch (x[8]) {
        case 93: case 94: fflush(stdout); fprintf(stderr, "%llu page faults\n", (unsigned long long)faults); return (int)a;
        case 64: { for (u64 i = 0; i < x[2]; i++) fputc(*user(x[1] + i), a == 2 ? stderr : stdout); v = x[2]; break; }
        case 66: { v = 0; for (u64 i = 0; i < x[2]; i++) { u64 p = *(u64 *)user(x[1] + i * 16), l = *(u64 *)user(x[1] + i * 16 + 8); for (u64 j = 0; j < l; j++) fputc(*user(p + j), a == 2 ? stderr : stdout); v += l; } break; }
        case 63: { v = 0; while ((u64)v < x[2]) { int c = fgetc(stdin); if (c == EOF) break; *user(x[1] + v++) = (u8)c; } break; }
        case 214: if (a >= brk0 && a < brk0 + (32 << 20)) { map_new(brk, a > brk ? a - brk : 0); brk = a; } v = brk; break;
        case 222: if (a) { map_new(a, x[1]); v = a; } else { maps -= (x[1] + 4095) & ~4095ull; map_new(maps, x[1]); v = maps; } break;
        case 113: { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); *(u64 *)user(x[1]) = t.tv_sec; *(u64 *)user(x[1] + 8) = t.tv_nsec; v = 0; break; }
        case 96: case 172: case 173: case 178: v = 100; break;
        case 134: case 135: case 174: case 175: case 176: case 177: case 226: case 57: case 25: v = 0; break;
        case 215: unmap(a, x[1]); v = 0; break;
        case 62: v = -29; break;
        case 216: { u64 old = (x[1] + 4095) & ~4095ull, want = (x[2] + 4095) & ~4095ull; if (want <= old) { unmap(a + want, old - want); v = a; } else {
            maps -= want + 65536; map_new(maps, want); for (u64 o = 0; o < old; o += 4096) memcpy(user(maps + o), user(a + o), 4096); unmap(a, old); v = maps; } break; }
        case 29: v = -25; break;
        case 56: case 79: v = -2; break;
        default: if (getenv("CALLS")) fprintf(stderr, "[system call %llu]\n", (unsigned long long)x[8]);
        }
        x[0] = (u64)v;
    }
}
// While several processors run, only what they do to their caches comes here: DC CVAU and IC IVAU. Then translated code goes on.
static u32 cache_only(u64 cpu, regs_t *r) {
    if (*q(cpu + 16) && *q(*q(cpu + 16))) return 0; // An interrupt waits.
    u64 at = place(r->pc); u32 w = at ? *(u32 *)(m + at) & ~31u : 0;
    if ((w != 0xd50b7b20 && w != 0xd50b7520) || *q(cpu + 24) != 1) { printf("%08x at %llx: handed over\n", w, (unsigned long long)r->pc); return 5; }
    *q(cpu + 24) = 0; r->pc += 4; return 0;
}
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
// The guest runs functions of this program at their own addresses, so it gets a copy of what they read: code and constants.
static u64 image_used;
static void map_part(u64 at, u64 size) {
    u64 from = at & ~4095ull, to = (at + size + 4095) & ~4095ull;
    if (IMAGE + image_used + (to - from) > SIZE) { printf("the image is too big\n"); exit(1); }
    for (; from < to; from += 4096, image_used += 4096) { u8 *page = m + IMAGE + image_used; memcpy(page, (void *)from, 4096); agreed(from); known(page, 4096); map_page(from, IMAGE + image_used, 0x5b); }
}
#if defined(__APPLE__)
static void map_image(void) {
    unsigned long size; u8 *text = getsegmentdata((const struct mach_header_64 *)_dyld_get_image_header(0), "__TEXT", &size);
    map_part((u64)text, size);
}
#else
static int map_segments(struct dl_phdr_info *i, size_t n, void *done) {
    for (int k = 0; k < i->dlpi_phnum; k++) {
        const ElfW(Phdr) *p = &i->dlpi_phdr[k];
        if (p->p_type == PT_LOAD && !(p->p_flags & PF_W)) map_part(i->dlpi_addr + p->p_vaddr, p->p_memsz);
    }
    return 1; // The first one is the program itself.
}
static void map_image(void) { dl_iterate_phdr(map_segments, NULL); }
#endif
static void map_known(void) { for (u64 from; (from = agreed(0)); image_used += 4096) { known(m + IMAGE + image_used, 4096); map_page(from, IMAGE + image_used, 0x5b); } }
static int functions(void) {
    static const struct { const char *name; u64 (*f)(u64, void *); u64 n; } list[] = {
        {"fib", (void *)t_fib, 30}, {"sum", (void *)t_sum, 30000000}, {"sieve", (void *)t_sieve, 1000000}, {"float", (void *)t_float, 3000000},
        {"sort", (void *)t_sort, 100000}, {"switch", (void *)t_switch, 5000000}, {"atomic", (void *)t_atomic, 1000000}, {"sha", (void *)t_sha, 50000}};
    int bad = 0;
    if (replay) map_known(); else { map_image(); if (record) agreed(0); }
    *(u32 *)(m + CODE) = 0xd4000001; wasm2blood_guest_flush(0, ~0ull);
    for (unsigned i = 0; i < sizeof list / sizeof *list; i++) {
        if (getenv("NAME") && strcmp(getenv("NAME"), list[i].name)) continue;
        u8 *work = m + STACK + 0x100000; double t0 = now(); u64 want = agreed(replay ? 0 : list[i].f(list[i].n, work)), start = agreed((u64)list[i].f), t1 = 0; double t = now();
        regs_t r; memset(&r, 0, sizeof r); r.x[0] = list[i].n; r.x[1] = (u64)work; r.x[30] = GUEST; r.sp = (u64)(m + STACK + 0x80000); r.pc = start;
        u32 e; u64 before = handed; *q(CPU + 32) = 0;
        do e = guest_run(&r, 1ull << 40); while (e == 0);
        double u = now(); u64 ran = (1ull << 40) - *q(CPU + 24); (void)t1;
        printf("%-7s %8.2f ms, the processor %8.2f ms: %.2f times as long; %llu million instructions; ended at %llx after %llu hand-overs%s\n", list[i].name, u - t, t - t0, (u - t) / (t - t0),
            (unsigned long long)(ran / 1000000), (unsigned long long)r.pc, (unsigned long long)(handed - before), r.x[0] == want && r.pc == GUEST ? "" : "  WRONG");
        if (r.x[0] != want || r.pc != GUEST) bad++;
    }
    return bad;
}
// Accesses to pages that are not there, or only for reading, have to come back as faults, also when the places of these
// pages in the TLB are empty, were emptied, or hold others. The first round is the first that the translator ever does.
static int nowhere(void) {
    static const u32 loads[] = {0xf9400020, 0x39400020, 0xa9400820, 0x3dc00020, 0xf8626820}, stores[] = {0xf9000020, 0x39000020, 0xa9000820, 0x3d800020, 0xf8226820};
    static const u64 none[] = {0, 8, 4080, 0x800000 + 4096, 0x4004000, 0xfffffffff000, 0x800000000000}, same[] = {0x1001000, 0x2002000, 0x800000}, fixed = 0x3003000;
    static int bad, done;
    if (sigsetjmp(back, 1)) { printf("faults: after %d accesses, one to a page that is not there reached the host's memory\n", done); return 1; }
    // An access may be led to a place in the TLB that never held a page: it failed there, or a page that is only for reading was
    // moved there. If it then goes to the first page of all, that must not look like a page that was found.
    static const struct { u64 at; int writes, there; } steps[] = {
        {0x6007000, 0, 0}, {8, 0, 0}, {0x6007000, 1, 0}, {8, 1, 0},
        // Two pages with the same place, the first one only for reading. A load that went to many pages no longer remembers where it
        // was last, and makes the two change places.
        {0x5006000, 0, 1}, {0x7004000, 0, 1}, {0x7004000, 1, 1}, {0x5006000, 0, 1}, {8, 1, 0}};
    map_page(0x5006000, DATA, 0x53); map_page(0x7004000, DATA + 4096, 0xd7);
    for (unsigned i = 0; i < sizeof steps / sizeof *steps; i++) {
        u32 *code = (u32 *)(m + CODE); code[0] = steps[i].writes ? stores[0] : loads[0]; code[1] = 0xd4000001; wasm2blood_guest_flush(GUEST, GUEST + 4096);
        regs_t r; memset(&r, 0, sizeof r); r.sp = STACK;
        for (int k = 0; i == 4 && k < 9000; k++) { r.x[1] = (u64)m + (k & 1 ? DATA : STACK); r.pc = GUEST; guest_run(&r, 10); }
        r.x[1] = steps[i].at; r.pc = GUEST; done++;
        u32 e = guest_run(&r, 10), want = steps[i].there ? 1 : 2;
        if (e != want) { if (bad++ < 9) printf("nowhere: step %u: event %u, not %u\n", i, e, want); }
    }
    // The two adjacent pages here have the same TLB index. After a load
    // has stopped using its slot, a read spanning the boundary must still
    // return to the emulator. Both pages belong to the test's data array.
    {
        u64 boundary = 1ull << 35;
        map_page(boundary - 4096, DATA, 0xd7);
        map_page(boundary, DATA + 4096, 0xd7);
        u32 *code = (u32 *)(m + CODE);
        code[0] = loads[0]; code[1] = 0xd4000001;
        wasm2blood_guest_flush(GUEST, GUEST + 4096);
        regs_t r = {0}; r.sp = STACK;
        for (int k = 0; k < 9000; k++) {
            r.pc = GUEST; r.x[1] = k & 1 ? boundary : boundary - 4096;
            if (guest_run(&r, 10) != 1 || r.pc != GUEST + 4) { printf("nowhere: a mapped load failed\n"); return 1; }
        }
        u64 before = handed;
        r.pc = GUEST; r.x[1] = boundary - 4; done++;
        if (guest_run(&r, 10) != 1 || handed != before + 1 || r.pc != GUEST) {
            printf("nowhere: an indexed read spanned two pages\n");
            bad++;
        }
    }
    for (int round = 0; round < 40; round++) {
        for (unsigned i = 0; i < 5 * (sizeof none / 8 + 1) * 2; i++) {
            int writes = i & 1; u64 va = i / 10 < sizeof none / 8 ? none[i / 10] : fixed; u32 *code = (u32 *)(m + CODE);
            code[0] = (writes ? stores : loads)[i / 2 % 5]; code[1] = 0xd4000001; wasm2blood_guest_flush(GUEST, GUEST + 4096);
            regs_t r; memset(&r, 0, sizeof r); r.x[1] = va; r.pc = GUEST; r.sp = STACK;
            u32 e = guest_run(&r, 10), want = va == fixed && !writes ? 1 : 2; done++;
            if (e != want || (e == 2 && (*q(CPU + 48) != va || r.pc != GUEST))) { if (bad++ < 9) printf("nowhere: round %d, %08x at %llx: event %u\n", round, code[0], (unsigned long long)va, e); }
        }
        // Code on pages that are not there, or hold only data.
        static const u64 nocode[] = {0, 8, 4092, 0x5000000, 0x3003000, 0x7ffffffff000};
        for (unsigned i = 0; i < sizeof nocode / 8; i++) {
            regs_t r; memset(&r, 0, sizeof r); r.pc = nocode[i]; r.sp = STACK; r.x[7] = 5; done++;
            u32 e = guest_run(&r, 10);
            if (e != 2 || *q(CPU + 48) >> 12 != nocode[i] >> 12 || *q(CPU + 40) != (2 | 2ull << 32) || r.pc != nocode[i] || r.x[7] != 5 || *q(CPU + 24) != 10) { if (bad++ < 9) printf("nowhere: round %d, code at %llx: event %u, access %llu\n", round, (unsigned long long)nocode[i], e, (unsigned long long)*q(CPU + 40) >> 32); }
        }
        // Pages whose first place, or second, is that of the address 0.
        if (!round) for (int i = 0; i < 3; i++) map_page(same[i], DATA + i * 4096, 0xd7);
        for (int n = 0; n < (int)(rnd() % 6); n++) {
            u32 *code = (u32 *)(m + CODE); code[0] = 0xf9400020; code[1] = 0xd4000001; wasm2blood_guest_flush(GUEST, GUEST + 4096);
            int i = rnd() % 3; regs_t r; memset(&r, 0, sizeof r); r.x[1] = same[i] + 8; r.pc = GUEST; *q(DATA + i * 4096 + 8) = 77 + i;
            if (guest_run(&r, 10) != 1 || r.x[0] != 77u + i) { if (bad++ < 9) printf("nowhere: another page than %llx\n", (unsigned long long)same[i]); }
            if (rnd() % 3 == 0) wasm2blood_guest_flush(same[i], same[i] + 4096);
        }
        if (rnd() % 4 == 0) wasm2blood_guest_flush(0, ~0ull);
    }
    // A host memory operand can use both the translation offset and
    // the guest's base. A pair needs the original base for both halves,
    // even when the first load overwrites it or spills to a temporary.
    {
        const u64 va = 0xffffffffe000;
        u32 *code = (u32 *)(m + CODE);
        code[0] = 0xf9400421; // ldr x1,[x1,#8]
        code[2] = 0xa9408821; // ldp x1,x2,[x1,#8]
        code[4] = 0xa940ce30; // ldp x16,x19,[x17,#8]
        code[6] = 0xf8626821; // ldr x1,[x1,x2]
        code[8] = 0xf9000630; // str x16,[x17,#8]
        for (int i = 1; i < 10; i += 2) code[i] = 0xd4000001;
        wasm2blood_guest_flush(GUEST, GUEST + 4096);
        for (int pass = 0; pass < 4; pass++) {
            u64 page = DATA + (pass & 1) * 4096, a = 111 + pass, b = 191 + pass;
            map_page(va, page, 0xd7);
            wasm2blood_guest_flush(va, va + 4096);
            *q(page + 8) = a;
            *q(page + 16) = b;
            for (int i = 0; i < 5; i++) {
                regs_t r = {.x = {[1] = va, [2] = 8, [16] = b, [17] = va}, .sp = STACK, .pc = GUEST + i * 8};
                done++;
                if (guest_run(&r, 10) != 1 || r.pc != GUEST + i * 8 + 4
                    || ((i == 0 || i == 1 || i == 3) && r.x[1] != a)
                    || (i == 1 && r.x[2] != b) || (i == 2 && (r.x[16] != a || r.x[19] != b))
                    || *q(page + 8) != (i == 4 ? b : a) || *q(page + 16) != b) {
                    printf("faults: wrong address for %08x on pass %d\n", code[i * 2], pass);
                    return 1;
                }
            }
        }
    }
    // A hot stack address must not outlive its mapping. The final
    // 16 bytes of the page include a nonzero displacement from SP.
    {
        const u64 stack = 0x5600000;
        u32 *code = (u32 *)(m + CODE);
        code[0] = 0xf94007e0; // ldr x0,[sp,#8]
        code[1] = 0xd4000001;
        code[2] = 0xf90007e0; // str x0,[sp,#8]
        code[3] = 0xd4000001;
        code[4] = 0xa94007e0; // ldp x0,x1,[sp]
        code[5] = 0xd4000001;
        code[6] = 0xa90007e0; // stp x0,x1,[sp]
        code[7] = 0xd4000001;
        code[8] = 0xf85f83e0; // ldur x0,[sp,#-8]
        code[9] = 0xd4000001;
        code[10] = 0xf85fc3e0; // ldur x0,[sp,#-4]
        code[11] = 0xd4000001;
        code[12] = 0xa94007e0; // ldp x0,x1,[sp]
        code[13] = 0xa9410fe2; // ldp x2,x3,[sp,#16]
        code[14] = 0xd4000001;
        wasm2blood_guest_flush(GUEST, GUEST + 4096);
        for (int pass = 0; pass < 4; pass++) {
            u64 physical = DATA + (pass & 1) * 4096;
            map_page(stack, physical, pass == 1 ? 0x53 : 0xd7);
            if (pass == 2) wasm2blood_guest_flush(0, ~0ull);
            else wasm2blood_guest_flush(stack, stack + 4096);
            *q(physical + 4088) = 31 + pass;
            regs_t end = {.sp = stack + 4096, .pc = GUEST + 32};
            done++;
            if (guest_run(&end, 10) != 1 || end.x[0] != 31u + pass) {
                puts("faults: wrong page at a negative stack offset");
                return 1;
            }
            // A nearby unaligned load spans the boundary. The checked
            // stack mapping alone can never authorize its second half.
            u64 before = handed;
            end.pc = GUEST + 40;
            done++;
            if (guest_run(&end, 10) != 1 || end.pc != GUEST + 40 || handed != before + 1) {
                puts("faults: a stack load crossed a page");
                return 1;
            }
            for (int pair = 0; pair < 2; pair++) {
                for (int repeat = 0; repeat < 2; repeat++) {
                    regs_t r = {.sp = stack + 4080, .pc = GUEST + pair * 16};
                    u64 a = 41 + pass, b = 67 + pass;
                    *q(physical + 4080) = a;
                    *q(physical + 4088) = b;
                    done++;
                    if (guest_run(&r, 10) != 1 || r.x[0] != (pair ? a : b) || (pair && r.x[1] != b)) {
                        puts("faults: wrong page after a stack remap");
                        return 1;
                    }
                    r.pc = GUEST + pair * 16 + 8;
                    r.x[0] = 77; r.x[1] = 88;
                    done++;
                    if (guest_run(&r, 10) != (pass == 1 ? 2u : 1u)
                        || *q(physical + 4080) != (pass == 1 || !pair ? a : 77)
                        || *q(physical + 4088) != (pass == 1 ? b : pair ? 88 : 77)) {
                        puts("faults: wrong page or permission after a stack remap");
                        return 1;
                    }
                }
            }
        }
        // Run both pairs on one page first. Move the second onto an
        // absent page, then supply a physically nonadjacent mapping.
        map_page(stack, DATA, 0xd7);
        map_page(stack + 4096, 0, 0);
        wasm2blood_guest_flush(stack, stack + 8192);
        for (int i = 0; i < 4; i++) *q(DATA + 4064 + 8 * i) = 11 + i;
        regs_t span = {.sp = stack + 4064, .pc = GUEST + 48};
        done++;
        if (guest_run(&span, 10) != 1 || span.pc != GUEST + 56
            || span.x[0] != 11 || span.x[1] != 12 || span.x[2] != 13 || span.x[3] != 14) {
            puts("faults: wrong data at the end of a stack page");
            return 1;
        }
        span = (regs_t){.sp = stack + 4080, .pc = GUEST + 48};
        done++;
        if (guest_run(&span, 10) != 2 || span.pc != GUEST + 52 || *q(CPU + 48) != stack + 4096
            || span.x[0] != 13 || span.x[1] != 14 || span.x[2] || span.x[3]) {
            puts("faults: a stack run missed a fault or lost its first pair");
            return 1;
        }
        map_page(stack + 4096, DATA + 8192, 0x53);
        wasm2blood_guest_flush(stack + 4096, stack + 8192);
        *q(DATA + 8192) = 15;
        *q(DATA + 8200) = 16;
        done++;
        if (guest_run(&span, 10) != 1 || span.pc != GUEST + 56 || span.x[2] != 15 || span.x[3] != 16) {
            puts("faults: a stack run resumed at the wrong address");
            return 1;
        }
    }
    // What the entry of a page has to say for a load and for a store: the bits for valid, readable, writable, the user's, accessed and
    // written. Twice each, as the first access leaves something behind for the second one.
    for (int i = 0; i < 64 * 4; i++) {
        static const u64 bits[] = {1, 2, 4, 0x10, 0x40, 0x80}; u64 flags = 0; for (int k = 0; k < 6; k++) if (i >> k & 1) flags |= bits[k];
        if ((flags & 6) == 4) continue; // There are none that can only be written.
        map_page(0x3104000, DATA, flags); wasm2blood_guest_flush(0x3104000, 0x3105000);
        for (int k = 0; k < 4; k++) {
            int writes = (i >> 6 ^ (i >> 7 & k)) & 1, may = writes ? (flags & 0xd5) == 0xd5 : (flags & 0x53) == 0x53;
            u32 *code = (u32 *)(m + CODE); code[0] = writes ? stores[0] : loads[0]; code[1] = 0xd4000001; wasm2blood_guest_flush(GUEST, GUEST + 4096);
            regs_t r; memset(&r, 0, sizeof r); r.x[1] = 0x3104000; r.pc = GUEST; r.sp = STACK; done++;
            u32 e = guest_run(&r, 10); if (e != (may ? 1u : 2u)) { if (bad++ < 9) printf("nowhere: a %s with the page's bits %llx: event %u\n", writes ? "store" : "load", (unsigned long long)flags, e); }
        }
    }
    printf("faults: %d of %d accesses to pages that are not there went wrong\n", bad, done);
    return bad;
}
// Force a full jump-table reset, then branch indirectly to address zero.
// Its bucket has two ways. Neither zero tag can stand for an empty entry.
static int full_jump_table(void) {
    u32 *code = (u32 *)(m + CODE);
    for (int i = 0; i < 600; i++) code[i] = 0xd4000001; // svc #0
    code[1] = 0xd61f0020; // br x1
    for (int i = 1; i <= 2; i++) {
        u32 *body = (u32 *)(m + CODE + i * 4096);
        body[0] = 0xd2800000 | i << 5; // mov x0,#i
        body[1] = 0xd4000001;
    }
    int bad = 0;
    unsigned long long before = handed;
    map_page(0, CODE + 4096, 0x5b);
    wasm2blood_guest_flush(0, ~0ull);
    // GUEST and 0 have the same index. Fill both ways before going
    // past the 512 entries that can be reset individually.
    for (int i = 0; i < 600; i++) {
        regs_t r = {.pc = GUEST + i * 4, .sp = STACK};
        if (guest_run(&r, 10) != 1 || (i == 1 && r.x[0] != 1)) bad++;
    }
    map_page(0, CODE + 8192, 0x5b);
    wasm2blood_guest_flush(0, ~0ull);
    regs_t r = {.pc = GUEST + 4, .sp = STACK};
    if (guest_run(&r, 10) != 1 || r.x[0] != 2 || r.pc != 4 || handed != before) bad++;
    map_page(0, 0, 0);
    wasm2blood_guest_flush(0, ~0ull);
    printf("full jump table: %d errors after remapping address zero\n", bad);
    return bad;
}
// Functions on pages that go away, come back and hold other code each time. A call has to find what is there now, and one
// to a page that is not there has to come back as a fault, after which nothing old may be found either.
static int moved(void) {
    enum { PLACES = 12, COPIES = 40, POOL = 0x2000000 }; static const u64 at = 0x5000000; int bad = 0, calls = 0, missing = 0, odd = 0, holds[PLACES], adds[COPIES];
    u32 *code = (u32 *)(m + CODE); for (int i = 0; i < 8; i++) code[i] = 0xd63f0000 | (i + 1) << 5; code[8] = 0xd4000001; wasm2blood_guest_flush(GUEST, GUEST + 4096);
    for (int i = 0; i < COPIES; i++) { u32 *f = (u32 *)(m + POOL + i * 4096); adds[i] = i + 1; for (int k = 0; k < 1024; k += 2) { f[k] = 0x91000000 | (i + 1) << 10; f[k + 1] = 0xd65f03c0; } } // add x0,x0,#i+1; ret
    for (int i = 0; i < PLACES; i++) holds[i] = -1;
    program = moving = 1; // What is left to the emulator is one.
    for (int round = 0; round < 20000; round++) {
        for (int n = rnd() % 3; n > 0; n--) {
            int i = rnd() % PLACES; holds[i] = rnd() % 4 ? (int)(rnd() % COPIES) : -1;
            if (holds[i] >= 0 && rnd() % 4 == 0) { // Its code changes, and with it that of all places that show this page.
                int c = holds[i]; u32 *f = (u32 *)(m + POOL + c * 4096); adds[c] = rnd() % 4096; for (int k = 0; k < 1024; k += 2) f[k] = 0x91000000 | adds[c] << 10;
                for (int j = 0; j < PLACES; j++) if (holds[j] == c) wasm2blood_guest_flush(at + j * 4096, at + (j + 1) * 4096);
            }
            map_page(at + i * 4096, holds[i] < 0 ? 0 : POOL + holds[i] * 4096, holds[i] < 0 ? 0 : 0x5b);
            if (rnd() % 8) wasm2blood_guest_flush(at + i * 4096, at + (i + 1) * 4096); else wasm2blood_guest_flush(0, ~0ull);
        }
        regs_t r; memset(&r, 0, sizeof r); r.pc = GUEST; r.sp = STACK;
        u64 want = 0, pc = GUEST + 36; u32 event = 1;
        for (int i = 1; i < 9; i++) r.x[i] = at + (rnd() % PLACES) * 4096 + (rnd() % 4) * 8;
        if (rnd() % 8 == 0) r.x[1 + rnd() % 8] += 1 + rnd() % 3; // No instruction is there, whatever the page holds.
        for (int i = 1; i < 9; i++) { int c = holds[(r.x[i] - at) >> 12]; if (r.x[i] & 3) { event = 5; pc = r.x[i]; odd++; break; } if (c < 0) { event = 2; pc = r.x[i]; missing++; break; } want += adds[c]; calls++; }
        u32 e = guest_run(&r, 1000);
        if (e != event || r.x[0] != want || r.pc != pc) { if (bad++ < 9) printf("moved: round %d: event %u, not %u; at %llx, not %llx; sum %llu, not %llu\n", round, e, event, (unsigned long long)r.pc, (unsigned long long)pc, (unsigned long long)r.x[0], (unsigned long long)want); }
    }
    program = moving = 0;
    printf("moved code: %d calls, %d of them to pages that are not there and %d to odd addresses, %d rounds went wrong\n", calls + missing + odd, missing, odd, bad);
    return bad;
}
// A program that writes a function again and again, and calls it each time, as a JIT compiler does. x0: where the function can be written,
// x9: where it runs, x1: how often, x2: what it returns, x3: how often it returned something else.
static const u32 rewriting[] = {
        // mov x10,x0; 1: movz w4,#0x5280,lsl #16; orr w4,w4,w2,lsl #5; str w4,[x10]; dc cvau,x9; dsb ish; ic ivau,x9; dsb ish; isb; blr x9; cmp w0,w2; cinc x3,x3,ne; add w2,w2,#1; and w2,w2,#0xffff; subs x1,x1,#1; b.ne 1b; svc #0
        0xaa0003ea, 0x52aa5004, 0x2a021484, 0xb9000144, 0xd50b7b29, 0xd5033b9f, 0xd50b7529, 0xd5033b9f, 0xd5033fdf, 0xd63f0120, 0x6b02001f, 0x9a830463, 0x11000442, 0x12003c42, 0xf1000421, 0x54fffe41, 0xd4000001};
static int rewritten(void) {
    enum { TIMES = 100000 }; u32 *code = (u32 *)(m + CODE); memcpy(code, rewriting, sizeof rewriting); code[1024] = 0x52800000; code[1025] = 0xd65f03c0; // mov w0,#0; ret
    map_page(0x6000000, CODE + 4096, 0x5b); map_page(0x6100000, CODE + 4096, 0xd7); wasm2blood_guest_flush(0, ~0ull);
    regs_t r; memset(&r, 0, sizeof r); r.pc = GUEST; r.sp = STACK; r.x[0] = 0x6100000; r.x[9] = 0x6000000; r.x[1] = TIMES; r.x[2] = 1;
    u64 before = handed; double t = now(); u32 e = guest_run(&r, 1ull << 40); int bad = e != 1 || handed != before || r.pc != GUEST + sizeof rewriting - 4 || r.x[3] || r.x[1];
    printf("written code: %d times, %.2f us each%s\n", TIMES, (now() - t) * 1e3 / TIMES, bad ? "  WRONG" : "");
    if (bad) printf("written code: event %u at %llx, %llu rounds were left, %llu calls got something else, %llu hand-overs\n", e, (unsigned long long)r.pc, (unsigned long long)r.x[1], (unsigned long long)r.x[3], (unsigned long long)(handed - before));
    return bad;
}
// Each load replaces its own base, so the translator cannot combine
// them. A budget of one must exit before any of the loads can fault.
static int long_budget(void) {
    u32 *code = (u32 *)(m + CODE);
    for (int i = 0; i < 768; i++)
        code[i] = 0xa9400000 | 1 << 15 | 17 << 10 | 16 << 5 | 16; // ldp x16,x17,[x16,#8]
    code[768] = 0xd4000001;
    regs_t r = {.pc = GUEST, .sp = STACK};
    u64 before = handed;
    if (guest_run(&r, 1) != 1 || r.pc != GUEST || handed != before + 1 || *q(CPU + 24) != 1) {
        puts("budget: did not reach the emulator at the start of a long block");
        return 1;
    }
    // Test a guest bit branch, then use its patched destination again.
    code[0] = 0x36000000 | 768 << 5; // tbz w0,#0,target
    wasm2blood_guest_flush(GUEST, GUEST + 4096);
    for (int i = 0; i < 2; i++) {
        r.pc = GUEST;
        if (guest_run(&r, 2) != 1 || r.pc != GUEST + 768 * 4 || handed != before + 1) {
            puts("budget: long bit branch missed its destination");
            return 1;
        }
    }
    return 0;
}
// Restoring translations starts with an empty TLB. Exercise a saved
// load and store with the data now mapped on the guest's first page.
static int kept_data(int restored) {
    const u64 pc = GUEST + 32768, va = restored ? 0 : 0x5006000;
    u32 *code = (u32 *)(m + CODE + 32768);
    code[0] = 0xf9400020; // ldr x0, [x1]
    code[1] = 0xd4000001; // svc #0
    code[2] = 0xf9000020; // str x0, [x1]
    code[3] = 0xd4000001; // svc #0
    map_page(pc, CODE + 32768, 0x5b);
    map_page(va, DATA, 0xd7);
    *q(DATA + 8) = 65;
    regs_t r = {.pc = pc, .sp = STACK};
    r.x[1] = va + 8;
    if (sigsetjmp(back, 1)) {
        printf("saved data access raised signal %d after restore=%d\n", caught, restored);
        return 1;
    }
    if (guest_run(&r, 10) != 1 || r.x[0] != 65) { puts("saved load read the wrong data"); return 1; }
    r.x[0] = 77;
    r.pc = pc + 8;
    if (guest_run(&r, 10) != 1 || *q(DATA + 8) != 77) { puts("saved store wrote the wrong data"); return 1; }
    return 0;
}
// A guard is local to one machine. First translate a page until it has a
// guard and save it. In the next machine give a different page the same
// guard number through an alias, then execute it at the old address.
static int kept_guard(const char *save, const char *load) {
    if (load) {
        int f = open(load, O_RDONLY);
        if (f < 0) { perror("TAKE"); return 1; }
        wasm2blood_guest_load(f, 0);
    }
    u32 *code = (u32 *)(m + CODE);
    u32 want = load ? 2 : 1;
    code[0] = 0xd2800000 | want << 5; // mov x0,#want
    code[1] = 0xd4000001;             // svc #0
    u64 alias = GUEST + 4096;
    map_page(alias, CODE, 0x5b);
    for (int i = 0; i <= 16; i++) {
        u64 pc = load && i < 16 ? alias : GUEST;
        wasm2blood_guest_flush(pc, pc + 4096);
        regs_t r = {.pc = pc, .sp = STACK};
        if (guest_run(&r, 10) != 1 || r.x[0] != want) {
            printf("saved code returned %llu instead of %u on call %d\n", (unsigned long long)r.x[0], want, i);
            return 1;
        }
    }
    if (kept_data(load != NULL)) return 1;
    if (save) {
        int f = open(save, O_RDWR | O_CREAT | O_TRUNC, 0600);
        if (f < 0 || !wasm2blood_guest_save(f, 0) || close(f)) { perror("KEEP"); return 1; }
    }
    return 0;
}
// Several processors. Each is a thread that runs a small program in the same memory at the same time as the others: what is atomic has to
// be that, what is ordered may not be seen in another order, and code that one of them writes has to be what the others run.
typedef struct { const char *name; int how; u32 code[32]; } small;
// x0: what they share, x1: how often, x2: what this one adds. `how`: how many bytes the sum has.
static const small sums[] = {
        // 1: ldaxr w4,[x0]; add w4,w4,w2; stlxr w5,w4,[x0]; cbnz w5,1b; subs x1,x1,#1; b.ne 1b; svc #0
        {"exclusive, 32 bits", 4, {0x885ffc04, 0x0b020084, 0x8805fc04, 0x35ffffa5, 0xf1000421, 0x54ffff61, 0xd4000001}},
        // 1: ldxr x4,[x0]; add x4,x4,x2; stxr w5,x4,[x0]; cbnz w5,1b; subs x1,x1,#1; b.ne 1b; svc #0
        {"exclusive, 64 bits", 8, {0xc85f7c04, 0x8b020084, 0xc8057c04, 0x35ffffa5, 0xf1000421, 0x54ffff61, 0xd4000001}},
        // 1: ldaxrh w4,[x0]; add w4,w4,w2; stlxrh w5,w4,[x0]; cbnz w5,1b; subs x1,x1,#1; b.ne 1b; svc #0
        {"exclusive, 16 bits", 2, {0x485ffc04, 0x0b020084, 0x4805fc04, 0x35ffffa5, 0xf1000421, 0x54ffff61, 0xd4000001}},
        // 1: ldaxrb w4,[x0]; add w4,w4,w2; stlxrb w5,w4,[x0]; cbnz w5,1b; subs x1,x1,#1; b.ne 1b; svc #0
        {"exclusive, 8 bits", 1, {0x085ffc04, 0x0b020084, 0x0805fc04, 0x35ffffa5, 0xf1000421, 0x54ffff61, 0xd4000001}},
        // 1: ldaddal w2,w4,[x0]; subs x1,x1,#1; b.ne 1b; svc #0
        {"add, 32 bits", 4, {0xb8e20004, 0xf1000421, 0x54ffffc1, 0xd4000001}},
        // 1: ldadd x2,x4,[x0]; subs x1,x1,#1; b.ne 1b; svc #0
        {"add, 64 bits", 8, {0xf8220004, 0xf1000421, 0x54ffffc1, 0xd4000001}},
        // 1: ldaddalh w2,w4,[x0]; subs x1,x1,#1; b.ne 1b; svc #0
        {"add, 16 bits", 2, {0x78e20004, 0xf1000421, 0x54ffffc1, 0xd4000001}},
        // 1: ldaddb w2,wzr,[x0]; subs x1,x1,#1; b.ne 1b; svc #0
        {"add, 8 bits, no result", 1, {0x3822001f, 0xf1000421, 0x54ffffc1, 0xd4000001}},
        // ldr w4,[x0]; 1: mov w6,w4; add w5,w4,w2; casal w4,w5,[x0]; cmp w4,w6; b.ne 1b; mov w4,w5; subs x1,x1,#1; b.ne 1b; svc #0
        {"compare and swap, 32 bits", 4, {0xb9400004, 0x2a0403e6, 0x0b020085, 0x88e4fc05, 0x6b06009f, 0x54ffff81, 0x2a0503e4, 0xf1000421, 0x54ffff21, 0xd4000001}},
        // ldr x4,[x0]; 1: mov x6,x4; add x5,x4,x2; cas x4,x5,[x0]; cmp x4,x6; b.ne 1b; mov x4,x5; subs x1,x1,#1; b.ne 1b; svc #0
        {"compare and swap, 64 bits", 8, {0xf9400004, 0xaa0403e6, 0x8b020085, 0xc8a47c05, 0xeb06009f, 0x54ffff81, 0xaa0503e4, 0xf1000421, 0x54ffff21, 0xd4000001}},
        // ldrh w4,[x0]; 1: mov w6,w4; add w5,w4,w2; and w5,w5,#0xffff; casalh w4,w5,[x0]; cmp w4,w6; b.ne 1b; mov w4,w5; subs x1,x1,#1; b.ne 1b; svc #0
        {"compare and swap, 16 bits", 2, {0x79400004, 0x2a0403e6, 0x0b020085, 0x12003ca5, 0x48e4fc05, 0x6b06009f, 0x54ffff61, 0x2a0503e4, 0xf1000421, 0x54ffff01, 0xd4000001}},
};
// x3: what went wrong. `how`: 1: nothing is left at the end, 2: a lock, under which two words are counted with plain stores.
static const small checks[] = {
        // 1: ldsetal x2,x4,[x0]; tst x4,x2; cinc x3,x3,ne; ldclral x2,x4,[x0]; tst x4,x2; cinc x3,x3,eq; subs x1,x1,#1; b.ne 1b; svc #0
        {"set and clear", 1, {0xf8e23004, 0xea02009f, 0x9a830463, 0xf8e21004, 0xea02009f, 0x9a831463, 0xf1000421, 0x54ffff21, 0xd4000001}},
        // mov x6,xzr; 1: ldeoral x2,x4,[x0]; and x4,x4,x2; cmp x4,x6; cinc x3,x3,ne; eor x6,x6,x2; subs x1,x1,#1; b.ne 1b; svc #0
        {"toggle", 1, {0xaa1f03e6, 0xf8e22004, 0x8a020084, 0xeb06009f, 0x9a830463, 0xca0200c6, 0xf1000421, 0x54ffff41, 0xd4000001}},
        // add x0,x0,#64; mov x6,xzr; 1: ldumaxal x2,x4,[x0]; cmp x4,x6; cinc x3,x3,lo; mov x6,x2; add x2,x2,#5; subs x1,x1,#1; b.ne 1b; svc #0
        {"largest", 0, {0x91010000, 0xaa1f03e6, 0xf8e26004, 0xeb06009f, 0x9a832463, 0xaa0203e6, 0x91001442, 0xf1000421, 0x54ffff41, 0xd4000001}},
        // add x0,x0,#128; ldr w6,[x0]; 1: ldsmaxal w2,w4,[x0]; cmp w4,w6; cinc x3,x3,lt; mov w6,w2; add w2,w2,#5; subs x1,x1,#1; b.ne 1b; svc #0
        {"largest with a sign", 0, {0x91020000, 0xb9400006, 0xb8e24004, 0x6b06009f, 0x9a83a463, 0x2a0203e6, 0x11001442, 0xf1000421, 0x54ffff41, 0xd4000001}},
        // add x0,x0,#192; mov x6,#-1; neg x2,x2; 1: lduminal x2,x4,[x0]; cmp x4,x6; cinc x3,x3,hi; mov x6,x2; sub x2,x2,#5; subs x1,x1,#1; b.ne 1b; svc #0
        {"smallest", 0, {0x91030000, 0x92800006, 0xcb0203e2, 0xf8e27004, 0xeb06009f, 0x9a839463, 0xaa0203e6, 0xd1001442, 0xf1000421, 0x54ffff41, 0xd4000001}},
        // add x0,x0,#256; mov w6,wzr; neg w2,w2; 1: ldsminal w2,w4,[x0]; cmp w4,w6; cinc x3,x3,gt; mov w6,w2; sub w2,w2,#5; subs x1,x1,#1; b.ne 1b; svc #0
        {"smallest with a sign", 0, {0x91040000, 0x2a1f03e6, 0x4b0203e2, 0xb8e25004, 0x6b06009f, 0x9a83d463, 0x2a0203e6, 0x51001442, 0xf1000421, 0x54ffff41, 0xd4000001}},
        // mov w7,#1; add x8,x0,#64; 1: swpa w7,w4,[x0]; cbnz w4,1b; ldp x5,x6,[x8]; cmp x5,x6; cinc x3,x3,ne; add x5,x5,#1; str x5,[x8]; add x6,x6,#1; str x6,[x8,#8]; stlr wzr,[x0]; subs x1,x1,#1; b.ne 1b; svc #0
        {"lock by a swap", 2, {0x52800027, 0x91010008, 0xb8a78004, 0x35ffffe4, 0xa9401905, 0xeb0600bf, 0x9a830463, 0x910004a5, 0xf9000105, 0x910004c6, 0xf9000506, 0x889ffc1f, 0xf1000421, 0x54fffea1, 0xd4000001}},
        // mov w7,#1; add x8,x0,#64; 1: ldadda w7,w4,[x0]; 2: ldar w5,[x0]; ldapr w5,[x9]; cmp w4,w5; b.ne 2b; ldp x5,x6,[x8]; cmp x5,x6; cinc x3,x3,ne; add x5,x5,#1; str x5,[x8]; add x6,x6,#1; str x6,[x8,#8]; add w4,w4,#1; stlr w4,[x9]; subs x1,x1,#1; b.ne 1b; svc #0
        {"lock by a ticket", 2, {0x52800027, 0x91010008, 0xb8a70004, 0x88dffc05, 0xb8bfc125, 0x6b05009f, 0x54ffffa1, 0xa9401905, 0xeb0600bf, 0x9a830463, 0x910004a5, 0xf9000105, 0x910004c6, 0xf9000506, 0x11000484, 0x889ffd24, 0xf1000421, 0x54fffe21, 0xd4000001}},
        // mov w7,#1; add x8,x0,#64; 1: ldxr w4,[x0]; cbnz w4,1b; stxr w5,w7,[x0]; cbnz w5,1b; dmb ish; ldp x5,x6,[x8]; cmp x5,x6; cinc x3,x3,ne; add x5,x5,#1; str x5,[x8]; add x6,x6,#1; str x6,[x8,#8]; dmb ish; str wzr,[x0]; subs x1,x1,#1; b.ne 1b; svc #0
        {"lock by an exclusive store and barriers", 2, {0x52800027, 0x91010008, 0x885f7c04, 0x35ffffe4, 0x88057c07, 0x35ffffa5, 0xd5033bbf, 0xa9401905, 0xeb0600bf, 0x9a830463, 0x910004a5, 0xf9000105, 0x910004c6, 0xf9000506, 0xd5033bbf, 0xb900001f, 0xf1000421, 0x54fffe21, 0xd4000001}},
};
// Two threads store to a word each, x0, and load the other's, x9, after they have met at x8. `how`: they may not both miss the other's store.
static const small orders[] = {
        // mov w7,#1; mov w6,#2; 1: ldaddal w7,w4,[x8]; 2: ldar w4,[x8]; cmp w4,w6; b.lo 2b; add w6,w6,#2; str w2,[x0]; ldr w5,[x9]; str w5,[x10],#4; add x2,x2,#1; subs x1,x1,#1; b.ne 1b; svc #0
        {"no order", 0, {0x52800027, 0x52800046, 0xb8e70104, 0x88dffd04, 0x6b06009f, 0x54ffffc3, 0x110008c6, 0xb9000002, 0xb9400125, 0xb8004545, 0x91000442, 0xf1000421, 0x54fffec1, 0xd4000001}},
        // mov w7,#1; mov w6,#2; 1: ldaddal w7,w4,[x8]; 2: ldar w4,[x8]; cmp w4,w6; b.lo 2b; add w6,w6,#2; str w2,[x0]; dmb ish; ldr w5,[x9]; str w5,[x10],#4; add x2,x2,#1; subs x1,x1,#1; b.ne 1b; svc #0
        {"DMB ISH", 1, {0x52800027, 0x52800046, 0xb8e70104, 0x88dffd04, 0x6b06009f, 0x54ffffc3, 0x110008c6, 0xb9000002, 0xd5033bbf, 0xb9400125, 0xb8004545, 0x91000442, 0xf1000421, 0x54fffea1, 0xd4000001}},
        // mov w7,#1; mov w6,#2; 1: ldaddal w7,w4,[x8]; 2: ldar w4,[x8]; cmp w4,w6; b.lo 2b; add w6,w6,#2; str w2,[x0]; dsb sy; ldr w5,[x9]; str w5,[x10],#4; add x2,x2,#1; subs x1,x1,#1; b.ne 1b; svc #0
        {"DSB SY", 1, {0x52800027, 0x52800046, 0xb8e70104, 0x88dffd04, 0x6b06009f, 0x54ffffc3, 0x110008c6, 0xb9000002, 0xd5033f9f, 0xb9400125, 0xb8004545, 0x91000442, 0xf1000421, 0x54fffea1, 0xd4000001}},
        // mov w7,#1; mov w6,#2; 1: ldaddal w7,w4,[x8]; 2: ldar w4,[x8]; cmp w4,w6; b.lo 2b; add w6,w6,#2; stlr w2,[x0]; ldar w5,[x9]; str w5,[x10],#4; add x2,x2,#1; subs x1,x1,#1; b.ne 1b; svc #0
        {"STLR and LDAR", 1, {0x52800027, 0x52800046, 0xb8e70104, 0x88dffd04, 0x6b06009f, 0x54ffffc3, 0x110008c6, 0x889ffc02, 0x88dffd25, 0xb8004545, 0x91000442, 0xf1000421, 0x54fffec1, 0xd4000001}},
        // mov w7,#1; mov w6,#2; 1: ldaddal w7,w4,[x8]; 2: ldar w4,[x8]; cmp w4,w6; b.lo 2b; add w6,w6,#2; swpal w2,w12,[x0]; ldr w5,[x9]; str w5,[x10],#4; add x2,x2,#1; subs x1,x1,#1; b.ne 1b; svc #0
        {"SWPAL", 1, {0x52800027, 0x52800046, 0xb8e70104, 0x88dffd04, 0x6b06009f, 0x54ffffc3, 0x110008c6, 0xb8e2800c, 0xb9400125, 0xb8004545, 0x91000442, 0xf1000421, 0x54fffec1, 0xd4000001}},
        // mov w7,#1; mov w6,#2; 1: ldaddal w7,w4,[x8]; 2: ldar w4,[x8]; cmp w4,w6; b.lo 2b; add w6,w6,#2; ldr w11,[x0]; casal w11,w2,[x0]; ldar w5,[x9]; str w5,[x10],#4; add x2,x2,#1; subs x1,x1,#1; b.ne 1b; svc #0
        {"CASAL", 1, {0x52800027, 0x52800046, 0xb8e70104, 0x88dffd04, 0x6b06009f, 0x54ffffc3, 0x110008c6, 0xb940000b, 0x88ebfc02, 0x88dffd25, 0xb8004545, 0x91000442, 0xf1000421, 0x54fffea1, 0xd4000001}},
};
// x0: where the code can be written, x9: where it runs, x8: which version it is, x10: which one was run. The second writer does not wait. The third one writes twice, and the
// second time comes while the other processor is about to translate what the first time has left.
static const small writers[] = {
        // 1: movz w4,#0x5280,lsl #16; orr w4,w4,w2,lsl #5; str w4,[x0]; dc cvau,x9; dsb ish; ic ivau,x9; dsb ish; stlr w2,[x8]; 2: ldar w5,[x10]; cmp w5,w2; b.lo 2b; add w2,w2,#1; subs x1,x1,#1; b.ne 1b; svc #0
        {"code from another processor", 0, {0x52aa5004, 0x2a021484, 0xb9000004, 0xd50b7b29, 0xd5033b9f, 0xd50b7529, 0xd5033b9f, 0x889ffd02, 0x88dffd45, 0x6b0200bf, 0x54ffffc3, 0x11000442, 0xf1000421, 0x54fffe61, 0xd4000001}},
        // 1: movz w4,#0x5280,lsl #16; orr w4,w4,w2,lsl #5; str w4,[x0]; dc cvau,x9; dsb ish; ic ivau,x9; dsb ish; stlr w2,[x8]; add w2,w2,#1; subs x1,x1,#1; b.ne 1b; svc #0
        {"code that changes all the time", 0, {0x52aa5004, 0x2a021484, 0xb9000004, 0xd50b7b29, 0xd5033b9f, 0xd50b7529, 0xd5033b9f, 0x889ffd02, 0x11000442, 0xf1000421, 0x54fffec1, 0xd4000001}},
        // 1: movz w4,#0x5280,lsl #16; orr w4,w4,w2,lsl #5; str w4,[x0]; dc cvau,x9; dsb ish; ic ivau,x9; dsb ish; and w7,w2,#0x3ffe; 3: subs w7,w7,#1; b.pl 3b; add w2,w2,#1; movz w4,#0x5280,lsl #16; orr w4,w4,w2,lsl #5; str w4,[x0]; dc cvau,x9; dsb ish; ic ivau,x9; dsb ish; stlr w2,[x8]; 2: ldar w5,[x10]; cmp w5,w2; b.lo 2b; add w2,w2,#1; subs x1,x1,#1; b.ne 1b; svc #0
        {"code that changes while it is translated", 0, {0x52aa5004, 0x2a021484, 0xb9000004, 0xd50b7b29, 0xd5033b9f, 0xd50b7529, 0xd5033b9f, 0x121f3047, 0x710004e7, 0x54ffffe5, 0x11000442, 0x52aa5004, 0x2a021484, 0xb9000004, 0xd50b7b29, 0xd5033b9f, 0xd50b7529, 0xd5033b9f, 0x889ffd02, 0x88dffd45, 0x6b0200bf, 0x54ffffc3, 0x11000442, 0xf1000421, 0x54fffd01, 0xd4000001}},
};
static const small runners[] = {
        // 1: ldar w4,[x8]; cmp w4,w2; b.lo 1b; isb; blr x9; cmp w0,w4; cinc x3,x3,lo; stlr w2,[x10]; add w2,w2,#1; subs x1,x1,#1; b.ne 1b; svc #0
        {"it is run once it is known", 0, {0x88dffd04, 0x6b02009f, 0x54ffffc3, 0xd5033fdf, 0xd63f0120, 0x6b04001f, 0x9a832463, 0x889ffd42, 0x11000442, 0xf1000421, 0x54fffec1, 0xd4000001}},
        // 1: ldar w4,[x8]; isb; blr x9; cmp w0,w4; cinc x3,x3,lo; stlr w4,[x10]; cmp w4,w1,lsl #1; b.lo 1b; svc #0
        {"it is run again and again", 0, {0x88dffd04, 0xd5033fdf, 0xd63f0120, 0x6b04001f, 0x9a832463, 0x889ffd44, 0x6b01049f, 0x54ffff23, 0xd4000001}},
};
// They never end. x0: 1024 pages, x1: how many rounds they have begun, `how`: how many instructions a round has. The second one leaves
// the translated code all the time.
static const small endless[] = {
        // 1: ldr x4,[x0,x5]; add x1,x1,#1; add x5,x5,#4096; and x5,x5,#0x3ff000; fmov d0,x1; bl 2f; fadd d1,d0,d0; str x5,[x0,#8]; b 1b; 2: ret
        {"a program that never ends is stopped", 10, {0xf8656804, 0x91000421, 0x914004a5, 0x927424a5, 0x9e670020, 0x94000004, 0x1e602801, 0xf9000405, 0x17fffff8, 0xd65f03c0}},
        // 1: isb; add x1,x1,#1; b 1b
        {"one that comes and goes is stopped", 3, {0xd5033fdf, 0x91000421, 0x17fffffe}},
};
void wasm2blood_guest_several(void), wasm2blood_guest_processor(u8 *m), wasm2blood_guest_kick(pthread_t t);
enum { MANY = 8, APART = 1024, EACH = 1 << 20 };
static struct { regs_t r; u32 event; u64 irq; } workers[MANY]; static int threads, rounds_done, all_kicked; static u32 arrived, turn_of; static pthread_t their[MANY];
static void together(void) { // All threads wait here for each other.
    u32 mine = __atomic_load_n(&turn_of, __ATOMIC_SEQ_CST);
    if (__atomic_add_fetch(&arrived, 1, __ATOMIC_SEQ_CST) == (u32)threads) { arrived = 0; __atomic_add_fetch(&turn_of, 1, __ATOMIC_SEQ_CST); return; }
    while (__atomic_load_n(&turn_of, __ATOMIC_SEQ_CST) == mine) sched_yield();
}
static void work(int i) {
    u64 cpu = SEVERAL_AT + (u64)i * 8192, regs = cpu + 4096;
    memcpy(m + regs, &workers[i].r, sizeof(regs_t)); memset(m + cpu, 0, 64); *q(cpu + 8) = PGD; *q(cpu + 16) = workers[i].irq; *q(cpu + 24) = 1ull << 40;
    wasm2blood_guest_flush(0, ~0ull); together();
    u32 e; do e = workers[i].r.pc ? wasm2blood_guest_run(m, SIZE, NULL, cpu, regs) : 1; while (e == 0 && *q(cpu + 24) && !workers[i].irq);
    memcpy(&workers[i].r, m + regs, sizeof(regs_t)); workers[i].event = e; together();
}
static void *worker(void *i) { wasm2blood_guest_processor(m); for (;;) { together(); if (rounds_done) return NULL; work((int)(size_t)i); } }
// Stops the processors again and again, without an interrupt that they would find. They have to go on as if nothing had happened.
static void *kicker(void *none) {
    u64 kicks = 0, x = 88172645463325252ull;
    while (!__atomic_load_n(&all_kicked, __ATOMIC_ACQUIRE)) { x ^= x << 13; x ^= x >> 7; x ^= x << 17; wasm2blood_guest_kick(their[x % (u64)threads]); kicks++; for (volatile u64 i = x >> 32 & 8191; i; i--) ; }
    return (void *)kicks;
}
// Everybody runs what is in `workers`. Returns how many did not end as they should.
static int all_run(void) { int bad = 0; together(); work(0); for (int i = 0; i < threads; i++) if (workers[i].event != 1) { if (bad++ < 3) printf("processor %d: event %u at %llx\n", i, workers[i].event, (unsigned long long)workers[i].r.pc); } return bad; }
static int chosen(const char *name) { const char *part = getenv("NAME"); return !part || strstr(name, part); }
static void prepare(const small *p) {
    memcpy(m + CODE, p->code, sizeof p->code); memset(m + DATA, 0, 4096); memset(workers, 0, sizeof workers);
    for (int i = 0; i < threads; i++) { regs_t *r = &workers[i].r; r->pc = GUEST; r->sp = STACK; r->x[0] = (u64)m + DATA; r->x[1] = 1; }
}
// The first processor stops the others with an interrupt, at any time. Each of them has to come back soon, with the registers and the
// count of instructions of the place where it was. And if it comes back because of the interrupt, that must be there.
static int stopped(const small *p, int rounds) {
    u64 wrong = 0; double t0 = now(), longest = 0;
    for (int round = 0; round < rounds; round++) {
        prepare(p); for (int i = 0; i < threads; i++) { workers[i].r.x[0] = (u64)m + STACK; workers[i].r.x[1] = 0; if (!i) workers[i].r.pc = 0; *q(IRQS_AT + (u64)i * 64) = 0; }
        for (int i = 1; i < threads; i++) workers[i].irq = IRQS_AT + (u64)i * 64;
        together(); wasm2blood_guest_flush(0, ~0ull); together(); // As in `work`.
        for (volatile u64 i = rnd() % (round % 2 ? 300 : 30000); i; i--) ;
        double t1 = now();
        for (int i = 1; i < threads; i++) { __atomic_store_n(q(IRQS_AT + (u64)i * 64), 1, __ATOMIC_SEQ_CST); wasm2blood_guest_kick(their[i]); }
        together(); double took = now() - t1; if (took > longest) longest = took;
        for (int i = 1; i < threads; i++) {
            u64 cpu = SEVERAL_AT + (u64)i * 8192, ran = *q(cpu + 32), left = *q(cpu + 24); regs_t *r = &workers[i].r; u64 at = (r->pc - GUEST) / 4;
            // How many instructions of a round come before each one. The function of the first program is behind it.
            static const u8 before[] = {0, 1, 2, 3, 4, 5, 7, 8, 9, 6}; u64 begun = r->x[1] - (at > 1);
            if (workers[i].event != 0 || at >= (u64)p->how || ran + left != 1ull << 40 || ran != begun * (u64)p->how + before[at]) { if (wrong++ < 5) printf("stopped: round %d, event %u at %llx: %llu instructions, x1 %llu\n", round, workers[i].event, (unsigned long long)r->pc, (unsigned long long)ran, (unsigned long long)r->x[1]); }
        }
    }
    printf("%-40s %6.1f ms, %d times, %.2f ms at most%s\n", p->name, now() - t0, rounds, longest, wrong ? "  WRONG" : "");
    return wrong != 0;
}
static int processors(int pages) {
    int bad = 0; u64 n = (u64)pages * 1000; pthread_t *t = their, k0;
    long cores = sysconf(_SC_NPROCESSORS_ONLN); threads = getenv("THREADS") ? atoi(getenv("THREADS")) : cores < 4 ? (int)cores : 4;
    if (threads < 2) threads = 2;
    if (threads > MANY) threads = MANY;
    parallel = 1; wasm2blood_guest_several(); wasm2blood_guest_begin(m);
    for (int i = 1; i < threads; i++) if (pthread_create(&t[i], NULL, worker, (void *)(size_t)i)) { perror("a thread"); return 1; }
    t[0] = pthread_self();
    // All of it twice, the second time while somebody keeps stopping them.
    for (int again = 0; again < 2; again++) {
    if (again) { printf("The same, stopped all the time:\n"); if (pthread_create(&k0, NULL, kicker, NULL)) { perror("a thread"); return 1; } }
    for (unsigned k = 0; k < sizeof sums / sizeof *sums; k++) {
        if (!chosen(sums[k].name)) continue;
        prepare(&sums[k]); u64 want = 0;
        for (int i = 0; i < threads; i++) { workers[i].r.x[1] = n; want += n * (workers[i].r.x[2] = 3 + (u64)i * 14); }
        double t0 = now(); int wrong = all_run(); u64 got = 0; memcpy(&got, m + DATA, sums[k].how); if (sums[k].how < 8) want &= (1ull << sums[k].how * 8) - 1;
        if (got != want || *q(DATA + 8)) wrong++;
        // ADD takes three instructions a round. None may be counted twice, or not at all.
        for (int i = 0; i < threads && !strncmp(sums[k].name, "add", 3); i++) wrong += *q(SEVERAL_AT + (u64)i * 8192 + 32) != 3 * n + 1;
        printf("%-40s %6.1f ms%s\n", sums[k].name, now() - t0, wrong ? "  WRONG" : ""); bad += wrong != 0;
    }
    for (unsigned k = 0; k < sizeof checks / sizeof *checks; k++) {
        if (!chosen(checks[k].name)) continue;
        prepare(&checks[k]); u64 wrong = 0;
        for (int i = 0; i < threads; i++) { workers[i].r.x[1] = n; workers[i].r.x[2] = 1ull << i; workers[i].r.x[9] = (u64)m + DATA + 320; }
        *q(DATA + 128) = 0x80000000; if (!checks[k].how) *q(DATA + 192) = ~0ull;
        double t0 = now(); wrong += all_run(); for (int i = 0; i < threads; i++) wrong += workers[i].r.x[3];
        if (checks[k].how == 1) wrong += *q(DATA) != 0;
        if (checks[k].how == 2) wrong += *q(DATA + 64) != n * threads;
        printf("%-40s %6.1f ms%s\n", checks[k].name, now() - t0, wrong ? "  WRONG" : ""); bad += wrong != 0;
    }
    u64 few = n > EACH / 4 ? EACH / 4 : n;
    for (unsigned k = 0; k < sizeof orders / sizeof *orders; k++) {
        if (!chosen(orders[k].name)) continue;
        prepare(&orders[k]); u64 missed = 0, wrong;
        for (int i = 0; i < threads; i++) { regs_t *r = &workers[i].r; if (i > 1) { r->pc = 0; continue; }
            r->x[0] = (u64)m + DATA + i * APART; r->x[9] = (u64)m + DATA + (1 - i) * APART; r->x[8] = (u64)m + DATA + 2 * APART; r->x[10] = (u64)m + STACK + i * EACH; r->x[1] = few; r->x[2] = 1; }
        double t0 = now(); wrong = all_run(); u32 *a = (u32 *)(m + STACK), *b = (u32 *)(m + STACK + EACH);
        for (u64 i = 0; i < few; i++) { missed += a[i] == i && b[i] == i; wrong += (a[i] != i && a[i] != i + 1) || (b[i] != i && b[i] != i + 1); }
        if (orders[k].how) wrong += missed;
        printf("%-40s %6.1f ms, both missed the other's store %llu times of %llu%s\n", orders[k].name, now() - t0, (unsigned long long)missed, (unsigned long long)few, wrong ? "  WRONG" : ""); bad += wrong != 0;
    }
    map_page(0x6000000, CODE + 4096, 0x5b); map_page(0x6100000, CODE + 4096, 0xd7);
    few = n / 10 > 30000 ? 30000 : n / 10; // The number of the version has to fit into 16 bits, twice for the last one.
    for (unsigned k = 0; k < sizeof writers / sizeof *writers; k++) {
        if (!chosen(writers[k].name)) continue;
        prepare(&writers[k]); memcpy(m + CODE + 2048, runners[k / 2].code, sizeof runners[0].code); u64 wrong;
        ((u32 *)(m + CODE + 4096))[0] = 0x52800000; ((u32 *)(m + CODE + 4096))[1] = 0xd65f03c0; // mov w0,#0; ret
        for (int i = 0; i < threads; i++) { regs_t *r = &workers[i].r; if (i > 1) { r->pc = 0; continue; }
            r->x[0] = 0x6100000; r->x[9] = 0x6000000; r->x[8] = (u64)m + DATA; r->x[10] = (u64)m + DATA + APART; r->x[1] = few; r->x[2] = 1; if (i) r->pc = GUEST + 2048; }
        double t0 = now(); wrong = all_run() + workers[1].r.x[3];
        printf("%-40s %6.1f ms%s\n", writers[k].name, now() - t0, wrong ? "  WRONG" : ""); bad += wrong != 0;
    }
    if (chosen("everybody writes its own code")) {
        prepare(&sums[0]); memcpy(m + CODE, rewriting, sizeof rewriting); u64 wrong;
        for (int i = 0; i < threads; i++) {
            u64 place = CODE + 8192 + (u64)i * 4096, at = 0x6010000 + (u64)i * 4096; regs_t *r = &workers[i].r;
            map_page(at, place, 0x5b); map_page(at + 0x100000, place, 0xd7); ((u32 *)(m + place))[0] = 0x52800000; ((u32 *)(m + place))[1] = 0xd65f03c0;
            r->x[0] = at + 0x100000; r->x[9] = at; r->x[1] = few; r->x[2] = 1; }
        double t0 = now(); wrong = all_run(); for (int i = 0; i < threads; i++) wrong += workers[i].r.x[3];
        printf("%-40s %6.1f ms%s\n", "everybody writes its own code", now() - t0, wrong ? "  WRONG" : ""); bad += wrong != 0;
    }
    if (again) { __atomic_store_n(&all_kicked, 1, __ATOMIC_RELEASE); void *kicks; pthread_join(k0, &kicks); printf("%llu times\n", (unsigned long long)(size_t)kicks); }
    }
    for (int i = 0; i < 2; i++) if (chosen(endless[i].name)) bad += stopped(&endless[i], pages * (i ? 200 : 20));
    rounds_done = 1; together(); for (int i = 1; i < threads; i++) pthread_join(t[i], NULL);
    parallel = 0; printf("several processors: %d threads, %d tests went wrong\n", threads, bad);
    return bad;
}
int wasm2blood_test_all(void) {
    if (getenv("RECORD") && !(record = fopen(getenv("RECORD"), "wb"))) { perror("RECORD"); return 1; }
    if (getenv("REPLAY") && !(replay = fopen(getenv("REPLAY"), "rb"))) { perror("REPLAY"); return 1; }
    if (getenv("SEED")) seed += strtoull(getenv("SEED"), NULL, 0);
    u8 *there = record || replay ? (u8 *)0x7100000000 : NULL; // Addresses are in registers, and so in the record.
    m = mmap(there, SIZE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
    if (there && m != there) { printf("the memory of the record is in use\n"); return 1; }
#if defined(__APPLE__)
    nat = mmap(NULL, 65536, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANON | MAP_JIT, -1, 0); u32 host = 1023 & ~256;
#else
    nat = mmap(NULL, 65536, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANON, -1, 0); u32 host = 1023 & ~256;
#endif
    stack_t alt = {.ss_sp = malloc(65536), .ss_size = 65536}; sigaltstack(&alt, NULL);
    struct sigaction a = {.sa_sigaction = on_signal, .sa_flags = SA_SIGINFO | SA_ONSTACK}; sigaction(SIGILL, &a, NULL); sigaction(SIGBUS, &a, NULL); sigaction(SIGSEGV, &a, NULL);
    map_page(GUEST, CODE, 0x5b);
    for (int i = 0; i < 4; i++) map_page((u64)m + DATA + i * 4096, DATA + i * 4096, 0xd7);
    for (int i = 0; i < 1024; i++) map_page((u64)m + STACK + i * 4096, STACK + i * 4096, 0xd7);
    map_page(0x3003000, DATA, 0x53);
    int pages = getenv("PAGES") ? atoi(getenv("PAGES")) : 40, bad = 0; const char *only = getenv("ONLY");
    if (only && *only == 'b') return long_budget();
    if (only && *only == 'g') return kept_guard(getenv("KEEP"), getenv("TAKE"));
    if (only && *only == 'p') { char *argv[20], *t = strdup(getenv("RUN")); int n = 0; for (char *a = strtok(t, "|"); a; a = strtok(NULL, "|")) argv[n++] = a; argv[n] = NULL; double t0 = now();
        // TAKE=file: with the translated code that another run has left there, KEEP=file: leaves it there.
        if (getenv("TAKE")) { int f = open(getenv("TAKE"), O_RDONLY); if (f < 0) { perror("TAKE"); return 1; } wasm2blood_guest_load(f, 0); }
        int e = run_program(argv);
        if (getenv("KEEP")) { int f = open(getenv("KEEP"), O_RDWR | O_CREAT | O_TRUNC, 0600); if (f < 0 || !wasm2blood_guest_save(f, 0) || close(f)) { perror("KEEP"); return 1; } }
        fprintf(stderr, "exit %d after %.1f ms, %llu left to the emulator, %.1f million instructions\n", e, now() - t0, (unsigned long long)handed, (double)*q(CPU + 32) / 1e6); return e; }
    if (!only || *only == 'r') bad += registers(pages, host);
    if (only && *only == 'a') bad += processors(pages);
    if (only && *only == 'u') bad += unplanned(pages * 512, host);
    if (!only || *only == 'n') bad += nowhere();
    if (!only || *only == 'c') bad += full_jump_table();
    if (!only || *only == 'c') bad += moved() + rewritten();
    if (!only || *only == 'm') bad += memory(pages, host);
    if (!only || *only == 's') bad += sequences(pages);
    if (!only || *only == 'z') bad += flags(pages);
    if (!only || *only == 'f') bad += functions();
    fflush(stdout);
    if (record && fclose(record)) { perror("RECORD"); return 1; }
    return bad ? 1 : 0;
}
