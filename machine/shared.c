// The shared machine exposes the console and the initramfs. Snapshots,
// learned code and the single-CPU network event loop are absent here.
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>

int wasm2blood_watching;
int wasm2blood_restoring(void) { return 0; }
int wasm2blood_ask_snapshot(uint8_t *m) { return 0; }
int wasm2blood_learning(void) { return 0; }
void wasm2blood_learn(void) { abort(); }
void wasm2blood_leave_code(void) {}
void wasm2blood_output(void) {}
int wasm2blood_net(void) { return 0; }
void wasm2blood_net_leave(void) {}
void wasm2blood_net_wait(uint64_t ns, int input) { abort(); }
uint64_t wasm2blood_now(void) { return 0; }
int wasm2blood_timing(void) { return 0; }
void wasm2blood_event(const char *what, uint64_t since, uint64_t wanted, const uint8_t *text, size_t size) {}
void wasm2blood_stamp(const char *what) {}
void wasm2blood_stamps(void) {}
