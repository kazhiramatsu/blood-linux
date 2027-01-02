// Run the RAM adapter alone under C sanitizers. Beginning new groups of
// threads also exercises the fallback when all fast slots have been used.
#include <assert.h>
#include <stdint.h>
#include <stdatomic.h>
#include <pthread.h>
#include <string.h>
#include <sched.h>

void wasm2blood_ram_init(int32_t);
uint64_t wasm2blood_read_ram(uint64_t, uint64_t);
uint64_t wasm2blood_read_1(uint64_t);
uint64_t wasm2blood_read_2(uint64_t);
uint64_t wasm2blood_read_4(uint64_t);
uint64_t wasm2blood_read_8(uint64_t);
void wasm2blood_write_1(uint64_t, uint64_t);
void wasm2blood_write_2(uint64_t, uint64_t);
void wasm2blood_write_4(uint64_t, uint64_t);
void wasm2blood_write_8(uint64_t, uint64_t);
uint64_t wasm2blood_atomic_read_1(uint64_t);
uint64_t wasm2blood_atomic_read_2(uint64_t);
uint64_t wasm2blood_atomic_read_4(uint64_t);
uint64_t wasm2blood_atomic_read_8(uint64_t);
void wasm2blood_atomic_write_1(uint64_t, uint64_t);
void wasm2blood_atomic_write_2(uint64_t, uint64_t);
void wasm2blood_atomic_write_4(uint64_t, uint64_t);
void wasm2blood_atomic_write_8(uint64_t, uint64_t);
void wasm2blood_fence(void);
int64_t wasm2blood_exclusive(int64_t (*)(uint8_t *, size_t));

uint64_t wasm2blood_rmw_1(uint64_t, uint32_t, uint64_t);
uint64_t wasm2blood_cas_1(uint64_t, uint64_t, uint64_t);
uint64_t wasm2blood_rmw_2(uint64_t, uint32_t, uint64_t);
uint64_t wasm2blood_cas_2(uint64_t, uint64_t, uint64_t);
uint64_t wasm2blood_rmw_4(uint64_t, uint32_t, uint64_t);
uint64_t wasm2blood_cas_4(uint64_t, uint64_t, uint64_t);
uint64_t wasm2blood_rmw_8(uint64_t, uint32_t, uint64_t);
uint64_t wasm2blood_cas_8(uint64_t, uint64_t, uint64_t);
void wasm2blood_enter_guest(void);
void wasm2blood_quiesce(void);
void wasm2blood_leave_guest(void);

enum { RMW_ADD = 0, RMW_SUB = 1, RMW_AND = 2, RMW_OR = 3, RMW_XOR = 4, RMW_SWAP = 5 };

enum { COUNT = 8192, THREADS = 8 };
#define A UINT64_C(0x55aa5500aa557766)
#define B (~A)
static _Atomic unsigned ready, done;

static int64_t sample(uint8_t *ram, size_t size) {
    assert(size == 65536);
    uint64_t x, n;
    memcpy(&x, ram + 80, sizeof x);
    assert(x == A || x == B);
    memcpy(&x, ram + 61, sizeof x);
    assert(x == A || x == B);
    memcpy(&n, ram, sizeof n);
    n++;
    memcpy(ram, &n, sizeof n);
    return 42;
}
static void *worker(void *arg) {
    uintptr_t id = (uintptr_t)arg;
    atomic_fetch_add(&ready, 1);
    while (atomic_load(&ready) != THREADS) sched_yield();
    wasm2blood_enter_guest();
    for (unsigned i = 0; i < COUNT; i++) {
        uint64_t v = (i + id) & 1 ? A : B;
        wasm2blood_write_8(80, v);
        uint64_t read = wasm2blood_read_8(80);
        assert(read == A || read == B);
        wasm2blood_write_1(16 + id, i + id);
        assert(wasm2blood_read_1(16 + id) == (uint8_t)(i + id));
        assert(wasm2blood_rmw_2(128 + id * 2, RMW_ADD, 1) == i);
        assert(wasm2blood_rmw_4(160, RMW_ADD, 1) < THREADS * COUNT);
        assert(wasm2blood_rmw_8(168, RMW_ADD, 1) < THREADS * COUNT);
        for (;;) {
            uint64_t cur = wasm2blood_read_4(176);
            if (wasm2blood_cas_4(176, cur, cur + 1) == cur) break;
        }
        for (;;) {
            uint64_t cur = wasm2blood_atomic_read_8(184);
            if (wasm2blood_cas_8(184, cur, cur + 1) == cur) break;
        }
        // Publish ordinary stores through an atomic store/load pair and through a fence.
        if (id == 0) {
            wasm2blood_write_8(200, i + 1);
            wasm2blood_atomic_write_4(208, i + 1);
        } else if (id == 1) {
            uint64_t seq = wasm2blood_atomic_read_4(208);
            if (seq) assert(wasm2blood_read_8(200) >= seq);
        } else if (id == 2) {
            wasm2blood_write_4(216, i + 1);
            wasm2blood_fence();
            wasm2blood_write_4(220, i + 1);
        } else if (id == 3) {
            uint64_t seq = wasm2blood_read_4(220);
            wasm2blood_fence();
            if (seq) assert(wasm2blood_read_4(216) >= seq);
        }
        if (i % 13 == 0) {
            wasm2blood_write_8(61, v);
            read = wasm2blood_read_8(61);
            assert(read == A || read == B);
        }
        if (i % 103 == 0) {
            wasm2blood_quiesce();
            sched_yield();
        }
        if (i % 16 == 0) assert(wasm2blood_exclusive(sample) == 42);
    }
    wasm2blood_leave_guest();
    // The worker can block here. No permit must survive a return to the host.
    assert(wasm2blood_read_1(16 + id) == (uint8_t)(COUNT - 1 + id));
    atomic_fetch_add(&done, 1);
    while (atomic_load(&done) != THREADS) sched_yield();
    if (id == 0) assert(wasm2blood_exclusive(sample) == 42);
    return NULL;
}
int main(void) {
    wasm2blood_ram_init(1);
    // Keep the dynamic wait queue load and each scalar width in sync.
    // Exercise all six RMW ops and CAS across every width, including cross-word.
    for (unsigned i = 48; i < 56; ++i) {
        wasm2blood_write_8(i, A);
        wasm2blood_write_4(i + 1, 0x12345678);
        wasm2blood_write_2(i + 2, 0xabcd);
        assert(wasm2blood_read_4(i + 1) == 0x12abcd78);
        assert(wasm2blood_read_ram(i + 1, 4) == 0x12abcd78);
        assert(wasm2blood_rmw_1(i + 2, RMW_XOR, 0xff) == 0xcd);
        assert(wasm2blood_rmw_1(i + 2, RMW_SUB, 2) == 0x32);
        assert(wasm2blood_rmw_1(i + 2, RMW_OR, 0x0f) == 0x30);
        assert(wasm2blood_rmw_1(i + 2, RMW_AND, 0x0f) == 0x3f);
        assert(wasm2blood_rmw_1(i + 2, RMW_SWAP, 0x55) == 0x0f);
        assert(wasm2blood_cas_1(i + 2, 0x11, 0x99) == 0x55);
        assert(wasm2blood_cas_1(i + 2, 0x55, 0xaa) == 0x55);
        assert(wasm2blood_read_1(i + 2) == 0xaa);
        assert(wasm2blood_rmw_8(i, RMW_SWAP, B) == ((A & ~UINT64_C(0xffffffff00)) | UINT64_C(0x12abaa7800)));
        assert(wasm2blood_cas_8(i, A, 0) == B);
        assert(wasm2blood_cas_8(i, B, A) == B);
        assert(wasm2blood_read_8(i) == A);
    }
    for (unsigned i = 0; i < 7; ++i) {
        atomic_store(&ready, 0);
        atomic_store(&done, 0);
        wasm2blood_write_8(0, 0);
        wasm2blood_write_8(61, A);
        wasm2blood_write_8(80, A);
        for (unsigned j = 128; j < 232; j += 8) wasm2blood_write_8(j, 0);
        pthread_t threads[THREADS];
        for (uintptr_t id = 0; id < THREADS; id++)
            assert(!pthread_create(&threads[id], NULL, worker, (void *)id));
        for (unsigned id = 0; id < THREADS; id++) assert(!pthread_join(threads[id], NULL));
        for (unsigned id = 0; id < THREADS; ++id) assert(wasm2blood_read_2(128 + id * 2) == COUNT);
        assert(wasm2blood_read_8(160) == THREADS * COUNT);
        assert(wasm2blood_read_8(168) == THREADS * COUNT);
        assert(wasm2blood_read_4(176) == THREADS * COUNT);
        assert(wasm2blood_read_8(184) == THREADS * COUNT);
        assert(wasm2blood_read_8(0) == THREADS * (COUNT / 16) + 1);
        for (unsigned id = 0; id < THREADS; id++)
            assert(wasm2blood_read_1(16 + id) == (uint8_t)(COUNT - 1 + id));
    }
    return 0;
}
