// Between the kernel and the translator of the guest's code. Each is a library that shows only its exports, so they hand
// their C functions to each other in a table.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
typedef uint32_t run_t(uint8_t *m, size_t mn, void *g, uint64_t cpu, uint64_t regs);
run_t wasm2blood_kw_run;
uint32_t wasm2blood_plug_go(uint8_t *table, size_t size, uint64_t cpu, uint64_t regs);
uint64_t wasm2blood_irq_word; // Where the kernel looks for interrupts.
uint64_t wasm2blood_processor; // Where it has its part of the guest's processor.
void wasm2blood_stamp(const char *what), wasm2blood_event(const char *what, uint64_t since, uint64_t wanted, const uint8_t *text, size_t size);
int wasm2blood_timing(void);
uint64_t wasm2blood_now(void);
void wasm2blood_guest_begin(uint8_t *m);
static run_t *run;
static void (*flush)(uint64_t from, uint64_t to);
static uint64_t (*save)(int f, uint64_t at);
static void (*load)(int f, uint64_t at), (*begin)(uint8_t *m), (*memory)(void *at[4], uint64_t size[4]);
static int began;
static void plug(void) {
    static void *table[7];
    if (run) return;
    table[0] = (void *)wasm2blood_kw_run;
    wasm2blood_plug_go((uint8_t *)table, sizeof table, 0, 0);
    run = (run_t *)table[1];
    flush = (void (*)(uint64_t, uint64_t))table[2];
    save = (uint64_t (*)(int, uint64_t))table[3];
    load = (void (*)(int, uint64_t))table[4];
    begin = (void (*)(uint8_t *))table[5];
    memory = (void (*)(void **, uint64_t *))table[6];
}
uint32_t wasm2blood_guest_run(uint8_t *m, size_t mn, void *g, uint64_t cpu, uint64_t regs) {
    if (!began) {
        wasm2blood_stamp("guest");
        wasm2blood_guest_begin(m);
        wasm2blood_irq_word = *(uint64_t *)(m + cpu + 16);
        wasm2blood_processor = cpu;
        wasm2blood_stamp("translator");
        began = 1;
    }
    if (!wasm2blood_timing()) return run(m, mn, g, cpu, regs);
    // Why the guest's program stopped, and its registers x8 and x0 to x2: which system call it makes.
    uint64_t since = wasm2blood_now(), *x = (uint64_t *)(m + regs);
    uint32_t why = run(m, mn, g, cpu, regs);
    char text[41];
    int size = snprintf(text, sizeof text, "%u: %llu(%llx, %llx, %llx)", why, (unsigned long long)x[8], (unsigned long long)x[0], (unsigned long long)x[1], (unsigned long long)x[2]);
    wasm2blood_event("guest", since, 0, (uint8_t *)text, (size_t)size);
    return why;
}
void wasm2blood_guest_flush(uint64_t from, uint64_t to) { if (flush) flush(from, to); }
uint64_t wasm2blood_guest_save(int f, uint64_t at) { return save ? save(f, at) : 0; }
void wasm2blood_guest_load(int f, uint64_t at) { plug(); load(f, at); }
void wasm2blood_guest_begin(uint8_t *m) { plug(); begin(m); }
void wasm2blood_guest_memory(void *at[4], uint64_t size[4]) { plug(); memory(at, size); }
