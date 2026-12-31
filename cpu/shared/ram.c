// Entry point for the standalone Wasm memory probe.
#include <stdint.h>

void wasm2blood_ram_init(int32_t pages);
int32_t wasm2blood_probe(int32_t invalid);
int32_t kernel_last_trap_code(void);

int main(int argc, char **argv) {
    (void)argv;
    wasm2blood_ram_init(1);
    int invalid = argc > 1;
    int32_t result = wasm2blood_probe(invalid);
    if (invalid) return kernel_last_trap_code() ? 0 : 1;
    return result != 42 || kernel_last_trap_code() != 0;
}
