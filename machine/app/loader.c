// Finds the translator of the guest's code in a library: LINUX_GUEST names it.
#include <dlfcn.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
typedef uint32_t run_t(uint8_t *m, size_t mn, void *g, uint64_t cpu, uint64_t regs);
run_t wasm2blood_kw_run;
uint64_t wasm2blood_irq_word; // Where the kernel looks for interrupts.
void wasm2blood_stamp(const char *what);
static run_t *run;
static void (*flush)(uint64_t from, uint64_t to);
static uint64_t (*save)(int f, uint64_t at);
static int kept_file = -1; // Has translated code at kept_at.
static uint64_t kept_at;
static void load(void) {
    const char *path = getenv("LINUX_GUEST");
    run = wasm2blood_kw_run;
    if (!path) return;
    void *lib = dlopen(path, RTLD_NOW | RTLD_LOCAL);
    uint32_t (*go)(uint8_t *, size_t, uint64_t, uint64_t) = lib ? (uint32_t (*)(uint8_t *, size_t, uint64_t, uint64_t))dlsym(lib, "wasm2blood_plug_go") : NULL;
    if (!go) { fprintf(stderr, "%s\n", dlerror()); exit(4); }
    static void *table[5];
    table[0] = (void *)wasm2blood_kw_run;
    go((uint8_t *)table, sizeof table, 0, 0);
    run = (run_t *)table[1];
    flush = (void (*)(uint64_t, uint64_t))table[2];
    save = (uint64_t (*)(int, uint64_t))table[3];
    if (kept_file >= 0) ((void (*)(int, uint64_t))table[4])(kept_file, kept_at);
}
uint32_t wasm2blood_guest_run(uint8_t *m, size_t mn, void *g, uint64_t cpu, uint64_t regs) {
    if (!run) {
        wasm2blood_stamp("guest");
        load();
        wasm2blood_irq_word = *(uint64_t *)(m + cpu + 16);
        wasm2blood_stamp("translator");
    }
    return run(m, mn, g, cpu, regs);
}
void wasm2blood_guest_flush(uint64_t from, uint64_t to) { if (flush) flush(from, to); }
uint64_t wasm2blood_guest_save(int f, uint64_t at) { return save ? save(f, at) : 0; }
void wasm2blood_guest_load(int f, uint64_t at) { kept_file = f; kept_at = at; }
