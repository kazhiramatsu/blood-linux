// Startup for a machine with shared RAM. The ordinary machine keeps its
// own startup, snapshots and translation cache.
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

int32_t wasm2blood_memory_pages(void);
void wasm2blood_ram_init(int32_t pages);
void wasm2blood_init_jit(unsigned cpus, uint64_t epoch);
void wasm2blood_disks(int kept);
void wasm2blood_idle_init(void);

int32_t wasm2blood_prepare_shared(int32_t limit) {
    const char *s = getenv("LINUX_CPUS");
    char *end;
    if (!s) s = "2";
    unsigned long count = strtoul(s, &end, 10);
    if (*end || count < 2 || count > (unsigned long)limit) {
        fprintf(stderr, "LINUX_CPUS must be between 2 and %d\n", limit);
        exit(2);
    }
    if (getenv("LINUX_SNAPSHOT") || getenv("LINUX_SAVE") || getenv("LINUX_CODE") ||
        getenv("LINUX_BOOT_CODE") || getenv("LINUX_LEARN") || getenv("LINUX_LIVE") || getenv("LINUX_LIVE_FD")) {
        fprintf(stderr, "shared machines do not support snapshots or saved translations\n");
        exit(2);
    }
    wasm2blood_ram_init(wasm2blood_memory_pages());
    // The epoch address is checked by the user loop digest in outline.blood.
    wasm2blood_init_jit((unsigned)count, 12075648);
    wasm2blood_disks(0);
    wasm2blood_idle_init();
    return (int32_t)count;
}

int wasm2blood_watching;
int wasm2blood_restoring(void) { return 0; }
int wasm2blood_ask_snapshot(uint8_t *m) { return 0; }
int wasm2blood_learning(void) { return 0; }
void wasm2blood_learn(void) { abort(); }
void wasm2blood_leave_code(void) {}
void wasm2blood_output(void) {}
void wasm2blood_boot_code(void) {}
uint64_t wasm2blood_now(void) { return 0; }
int wasm2blood_timing(void) { return 0; }
void wasm2blood_event(const char *what, uint64_t since, uint64_t wanted, const uint8_t *text, size_t size) {}
void wasm2blood_stamp(const char *what) {}
void wasm2blood_stamps(void) {}
