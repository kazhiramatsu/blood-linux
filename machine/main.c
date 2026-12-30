// The program. All it does is in the two libraries that it is linked from: the kernel, and the translator of the guest's code.
#include <stdint.h>
#include <stdio.h>
void wasm2blood_main(void);
int32_t kernel_last_trap_code(void);
const char *kernel_last_trap_msg(void);

#if defined(__linux__)
void *__dso_handle; // Of the start files that are left out.
#endif

int main(void) {
    wasm2blood_main();
    #ifndef TRAINING
    fprintf(stderr, "the kernel stopped: %s\n", kernel_last_trap_code() ? kernel_last_trap_msg() : "it returned");
    #endif
    return 101;
}
