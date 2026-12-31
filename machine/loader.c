// Between the kernel and the translator of the guest's code. Each is a library that shows only its exports, so they hand
// their C functions to each other in a table.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
typedef uint32_t run_t(uint8_t *m, size_t mn, void *g, uint64_t cpu, uint64_t regs);
run_t wasm2blood_kw_run;
void wasm2blood_kw_flush(uint8_t *m, size_t mn, void *g, uint64_t pgd);
uint32_t wasm2blood_plug_go(uint8_t *table, size_t size, uint64_t cpu, uint64_t regs);
uint64_t wasm2blood_irq_word; // Where the kernel looks for interrupts.
uint64_t wasm2blood_processor; // Where it has its part of the guest's processor.
void wasm2blood_stamp(const char *what), wasm2blood_event(const char *what, uint64_t since, uint64_t wanted, const uint8_t *text, size_t size);
int wasm2blood_timing(void);
uint64_t wasm2blood_now(void);
void wasm2blood_guest_begin(uint8_t *m);
extern int wasm2blood_watching;
void wasm2blood_called(uint64_t call), wasm2blood_flush_output(void), wasm2blood_net_interrupts(uint32_t *word);
int wasm2blood_net(void);
static run_t *run;
static int (*flush)(uint64_t from, uint64_t to);
static uint64_t (*save)(int f, uint64_t at);
static void (*load)(int f, uint64_t at), (*begin)(uint8_t *m), (*memory)(void *at[4], uint64_t size[4]);
static int began;
static uint64_t wanted; // The page tables that the kernel named last before the first program ran.
// The kernel's emulator keeps what it finds in the page tables, but it runs seldom. So it is told of changes when it next does,
// and in any case the first time: what it knows may be from the machine that this one goes on from.
static int stale = 1;
static uint32_t emulate(uint8_t *m, size_t mn, void *g, uint64_t cpu, uint64_t regs) {
    if (stale) { stale = 0; wasm2blood_kw_flush(m, mn, g, *(uint64_t *)(m + cpu + 8)); }
    return wasm2blood_kw_run(m, mn, g, cpu, regs);
}
static void plug(void) {
    static void *table[7];
    if (run) return;
    table[0] = (void *)emulate;
    wasm2blood_plug_go((uint8_t *)table, sizeof table, 0, 0);
    run = (run_t *)table[1];
    flush = (int (*)(uint64_t, uint64_t))table[2];
    save = (uint64_t (*)(int, uint64_t))table[3];
    load = (void (*)(int, uint64_t))table[4];
    begin = (void (*)(uint8_t *))table[5];
    memory = (void (*)(void **, uint64_t *))table[6];
}
uint32_t wasm2blood_guest_run(uint8_t *m, size_t mn, void *g, uint64_t cpu, uint64_t regs) {
    static uint32_t *word; // The kernel's interrupts, if the machine has a network.
    if (!began) {
        wasm2blood_stamp("guest");
        wasm2blood_guest_begin(m);
        wasm2blood_irq_word = *(uint64_t *)(m + cpu + 16);
        if (wasm2blood_irq_word && wasm2blood_net()) wasm2blood_net_interrupts(word = (uint32_t *)(m + wasm2blood_irq_word));
        wasm2blood_processor = cpu;
        // With those of another process, most programs would only fail to find a page, and the kernel would put it right without a
        // word. But one at the same addresses would read and write what is not its own.
        if (wanted && *(uint64_t *)(m + cpu + 8) != wanted) { fprintf(stderr, "the first program has the page tables of another one\n"); abort(); }
        wasm2blood_stamp("translator");
        began = 1;
    }
    wasm2blood_flush_output();
    if (!wasm2blood_timing() && !wasm2blood_watching && !word) return run(m, mn, g, cpu, regs);
    // Why the guest's program stopped, and its registers x8 and x0 to x2: which system call it makes.
    uint64_t since = wasm2blood_timing() ? wasm2blood_now() : 0, *x = (uint64_t *)(m + regs);
    uint32_t why = run(m, mn, g, cpu, regs);
    if (word) wasm2blood_net_interrupts(word);
    if (wasm2blood_watching && why == 1) wasm2blood_called(x[8]);
    if (!wasm2blood_timing()) return why;
    wasm2blood_stamp("first");
    char text[41];
    int size = snprintf(text, sizeof text, "%u: %llu(%llx, %llx, %llx)", why, (unsigned long long)x[8], (unsigned long long)x[0], (unsigned long long)x[1], (unsigned long long)x[2]);
    wasm2blood_event("guest", since, 0, (uint8_t *)text, (size_t)size);
    return why;
}
// The kernel maps the pages from `from` to `to` in another way, or goes on with other page tables. 0: its emulator has to know at
// once, as it does all the work. For the tables that is so as well until a program has run, as nobody knows before where they are
// noted. A machine from a snapshot may begin with another process than the one that ran last.
int32_t wasm2blood_guest_flush(uint64_t from, uint64_t to) { return flush && flush(from, to) ? stale = 1 : 0; }
int32_t wasm2blood_guest_tables(uint8_t *m, size_t mn, uint64_t pgd) {
    if (!wasm2blood_processor) wanted = pgd;
    if (!wasm2blood_guest_flush(0, UINT64_MAX) || !wasm2blood_processor) return 0;
    *(uint64_t *)(m + wasm2blood_processor + 8) = pgd;
    return 1;
}
uint64_t wasm2blood_guest_save(int f, uint64_t at) { return save ? save(f, at) : 0; }
void wasm2blood_guest_load(int f, uint64_t at) { plug(); load(f, at); }
void wasm2blood_guest_begin(uint8_t *m) { plug(); begin(m); }
void wasm2blood_guest_memory(void *at[4], uint64_t size[4]) { plug(); memory(at, size); }
