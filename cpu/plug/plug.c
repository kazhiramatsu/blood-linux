#include <stddef.h>
#include <stdint.h>
typedef uint32_t run_t(uint8_t *m, size_t mn, void *g, uint64_t cpu, uint64_t regs);
run_t wasm2blood_guest_run;
int wasm2blood_guest_flush(uint64_t from, uint64_t to);
void wasm2blood_guest_load(int f, uint64_t at), wasm2blood_guest_begin(uint8_t *m), wasm2blood_guest_memory(void *at[4], uint64_t size[4]);
uint64_t wasm2blood_guest_save(int f, uint64_t at);
static run_t *kernel;
uint32_t wasm2blood_kw_run(uint8_t *m, size_t mn, void *g, uint64_t cpu, uint64_t regs) { return kernel(m, mn, g, cpu, regs); }
// What the kernel calls, handed over at the first call.
uint32_t wasm2blood_plug_run(uint8_t *m, size_t mn, uint64_t cpu, uint64_t regs) {
    void **table = (void **)m;
    kernel = (run_t *)table[0];
    table[1] = (void *)wasm2blood_guest_run;
    table[2] = (void *)wasm2blood_guest_flush;
    table[3] = (void *)wasm2blood_guest_save;
    table[4] = (void *)wasm2blood_guest_load;
    table[5] = (void *)wasm2blood_guest_begin;
    table[6] = (void *)wasm2blood_guest_memory;
    return 1;
}
