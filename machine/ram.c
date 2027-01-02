// One fixed little-endian memory, sized in 64 KiB pages. Concurrent
// accesses use aligned atomic 64-bit words, including subword writes.
// Host callbacks, bulk operations and accesses spanning two words
// need exclusive access to the bytes. Close admission to the atomic
// path and wait for every active worker to leave before touching them.
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Enough slots for the boot CPU, secondary CPUs and device worker.
// Extra threads take the exclusive path. A slot is never reassigned.
enum { SLOTS = 32 };
typedef struct { _Alignas(128) _Atomic unsigned active; } slot;
static slot slots[SLOTS];
static _Atomic unsigned assigned, closed;
static _Thread_local unsigned own;
static _Thread_local int in_guest;
static _Thread_local slot *active;
static pthread_mutex_t exclusive = PTHREAD_MUTEX_INITIALIZER;
static size_t length;
static uint8_t *memory;

void wasm2blood_ram_init(int32_t pages) {
    if (memory || pages <= 0 || pages > 65536) abort();
    length = (size_t)pages << 16;
    memory = calloc(1, length);
    if (!memory) { perror("shared RAM"); exit(1); }
}

// A running interpreter checks for exclusive requests at each memory
// access. Leave before any blocking call, task change, wait or host import.
void wasm2blood_enter_guest(void) { in_guest = 1; }

void wasm2blood_quiesce(void) {
    if (active) {
        atomic_store_explicit(&active->active, 0, memory_order_release);
        active = NULL;
    }
}

// After the guest returns, the worker can enter the pool or execute
// host code that waits for other workers between two memory accesses.
void wasm2blood_leave_guest(void) {
    wasm2blood_quiesce();
    in_guest = 0;
}

static void take_all(void) {
    wasm2blood_quiesce();
    if (pthread_mutex_lock(&exclusive)) abort();
    atomic_store(&closed, 1);
    unsigned n = atomic_load(&assigned);
    if (n > SLOTS) n = SLOTS;
    for (unsigned i = 0; i < n; i++)
        while (atomic_load(&slots[i].active)) sched_yield();
}

static void release_all(void) {
    atomic_store(&closed, 0);
    if (pthread_mutex_unlock(&exclusive)) abort();
}

int64_t wasm2blood_exclusive(int64_t (*use)(uint8_t *, size_t)) {
    take_all();
    int64_t result = use(memory, length);
    release_all();
    return result;
}

// Publishing the slot before observing 'closed' uses the same total order
// as closing before observing the slots. One side must see the other.
// The exclusive mutex lets a blocked worker sleep during long host calls.
static __attribute__((noinline)) slot *admit(uint64_t at, uint64_t size) {
    wasm2blood_quiesce();
    if (!own) own = atomic_fetch_add(&assigned, 1) + 1;
    if (own > SLOTS || (at & 7) + size > 8) { take_all(); return NULL; }
    slot *s = &slots[own - 1];
    for (;;) {
        atomic_store(&s->active, 1);
        if (!atomic_load(&closed)) {
            if (in_guest) active = s;
            return s;
        }
        atomic_store(&s->active, 0);
        if (pthread_mutex_lock(&exclusive) || pthread_mutex_unlock(&exclusive)) abort();
    }
}

// Most accesses are inside the same interpreter run. Keep their
// bounds check and the test for another worker in the caller.
static inline int admitted(uint64_t at, uint64_t size) {
    if (!size || size > 8 || at >= length || size > length - at) abort();
    return active && (at & 7) + size <= 8 && !atomic_load_explicit(&closed, memory_order_relaxed);
}

typedef uint8_t u8_word __attribute__((may_alias));
typedef uint16_t u16_word __attribute__((may_alias));
typedef uint32_t u32_word __attribute__((may_alias));
typedef uint64_t word __attribute__((may_alias));
static inline word *lane(uint64_t at) { return (word *)(memory + (at & ~UINT64_C(7))); }
static inline uint64_t mask(uint64_t size) { return UINT64_MAX >> ((8 - size) * 8); }

static inline uint64_t read_word_order(uint64_t at, uint64_t size, int order) {
    if (size == 1) return __atomic_load_n((u8_word *)(memory + at), order);
    if (size == 2 && !(at & 1)) return __atomic_load_n((u16_word *)(memory + at), order);
    if (size == 4 && !(at & 3)) return __atomic_load_n((u32_word *)(memory + at), order);
    if (size == 8 && !(at & 7)) return __atomic_load_n((word *)(memory + at), order);
    uint64_t v = __atomic_load_n(lane(at), order);
    return (v >> (8 * (at & 7))) & mask(size);
}

static inline void write_word_order(uint64_t at, uint64_t size, uint64_t value, int order) {
    if (size == 1) { __atomic_store_n((u8_word *)(memory + at), (uint8_t)value, order); return; }
    if (size == 2 && !(at & 1)) { __atomic_store_n((u16_word *)(memory + at), (uint16_t)value, order); return; }
    if (size == 4 && !(at & 3)) { __atomic_store_n((u32_word *)(memory + at), (uint32_t)value, order); return; }
    if (size == 8 && !(at & 7)) { __atomic_store_n((word *)(memory + at), value, order); return; }
    word *p = lane(at);
    unsigned shift = (at & 7) * 8;
    uint64_t bits = mask(size) << shift;
    uint64_t old = __atomic_load_n(p, order);
    uint64_t part = (value << shift) & bits;
    while (!__atomic_compare_exchange_n(p, &old, (old & ~bits) | part, 1, order, order)) {}
}

// Only a fresh admission may need to release a slot after one access.
// Keep the existing guest slot on the common path.
static __attribute__((noinline)) uint64_t first_read(uint64_t at, uint64_t size, int order) {
    slot *s = admit(at, size);
    if (!s) {
        uint64_t v = 0;
        memcpy(&v, memory + at, size);
        release_all();
        return v;
    }
    uint64_t v = read_word_order(at, size, order);
    if (!active) atomic_store_explicit(&s->active, 0, memory_order_release);
    return v;
}

static __attribute__((noinline)) void first_write(uint64_t at, uint64_t size, uint64_t value, int order) {
    slot *s = admit(at, size);
    if (!s) {
        memcpy(memory + at, &value, size);
        release_all();
        return;
    }
    write_word_order(at, size, value, order);
    if (!active) atomic_store_explicit(&s->active, 0, memory_order_release);
}

static inline uint64_t read_ram(uint64_t at, uint64_t size, int order) {
    return admitted(at, size) ? read_word_order(at, size, order) : first_read(at, size, order);
}

static inline void write_ram(uint64_t at, uint64_t size, uint64_t value, int order) {
    if (admitted(at, size)) write_word_order(at, size, value, order);
    else first_write(at, size, value, order);
}

enum { RMW_ADD = 0, RMW_SUB = 1, RMW_AND = 2, RMW_OR = 3, RMW_XOR = 4, RMW_SWAP = 5 };

static inline uint64_t rmw_apply(uint32_t op, uint64_t old, uint64_t value) {
    switch (op) {
        case RMW_ADD:  return old + value;
        case RMW_SUB:  return old - value;
        case RMW_AND:  return old & value;
        case RMW_OR:   return old | value;
        case RMW_XOR:  return old ^ value;
        case RMW_SWAP: return value;
        default: abort();
    }
}

#define NATIVE_ATOMIC(NAME, T) \
static inline uint64_t rmw_##NAME(T *p, uint32_t op, uint64_t value) { \
    T v = (T)value; \
    switch (op) { \
        case RMW_ADD:  return __atomic_fetch_add(p, v, __ATOMIC_SEQ_CST); \
        case RMW_SUB:  return __atomic_fetch_sub(p, v, __ATOMIC_SEQ_CST); \
        case RMW_AND:  return __atomic_fetch_and(p, v, __ATOMIC_SEQ_CST); \
        case RMW_OR:   return __atomic_fetch_or(p, v, __ATOMIC_SEQ_CST); \
        case RMW_XOR:  return __atomic_fetch_xor(p, v, __ATOMIC_SEQ_CST); \
        case RMW_SWAP: return __atomic_exchange_n(p, v, __ATOMIC_SEQ_CST); \
        default: abort(); \
    } \
} \
static inline uint64_t cas_##NAME(T *p, uint64_t expected, uint64_t value) { \
    T got = (T)expected; \
    __atomic_compare_exchange_n(p, &got, (T)value, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST); \
    return got; \
}
NATIVE_ATOMIC(u8, u8_word)
NATIVE_ATOMIC(u16, u16_word)
NATIVE_ATOMIC(u32, u32_word)
NATIVE_ATOMIC(u64, word)
#undef NATIVE_ATOMIC

static inline uint64_t rmw_word(uint64_t at, uint64_t size, uint32_t op, uint64_t value) {
    if (size == 1) return rmw_u8((u8_word *)(memory + at), op, value);
    if (size == 2 && !(at & 1)) return rmw_u16((u16_word *)(memory + at), op, value);
    if (size == 4 && !(at & 3)) return rmw_u32((u32_word *)(memory + at), op, value);
    if (size == 8 && !(at & 7)) return rmw_u64((word *)(memory + at), op, value);
    word *p = lane(at);
    unsigned shift = (at & 7) * 8;
    uint64_t m = mask(size);
    uint64_t bits = m << shift;
    uint64_t old = __atomic_load_n(p, __ATOMIC_SEQ_CST);
    for (;;) {
        uint64_t part = (old >> shift) & m;
        uint64_t next = (old & ~bits) | ((rmw_apply(op, part, value) & m) << shift);
        if (__atomic_compare_exchange_n(p, &old, next, 1, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST))
            return part;
    }
}

static inline uint64_t cas_word(uint64_t at, uint64_t size, uint64_t expected, uint64_t value) {
    if (size == 1) return cas_u8((u8_word *)(memory + at), expected, value);
    if (size == 2 && !(at & 1)) return cas_u16((u16_word *)(memory + at), expected, value);
    if (size == 4 && !(at & 3)) return cas_u32((u32_word *)(memory + at), expected, value);
    if (size == 8 && !(at & 7)) return cas_u64((word *)(memory + at), expected, value);
    word *p = lane(at);
    unsigned shift = (at & 7) * 8;
    uint64_t m = mask(size);
    uint64_t bits = m << shift;
    uint64_t want = expected & m;
    uint64_t rep = (value & m) << shift;
    uint64_t old = __atomic_load_n(p, __ATOMIC_SEQ_CST);
    for (;;) {
        uint64_t part = (old >> shift) & m;
        if (part != want) return part;
        uint64_t next = (old & ~bits) | rep;
        if (__atomic_compare_exchange_n(p, &old, next, 1, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST))
            return part;
    }
}

static __attribute__((noinline)) uint64_t first_rmw(uint64_t at, uint64_t size, uint32_t op, uint64_t value) {
    slot *s = admit(at, size);
    if (!s) {
        uint64_t old = 0;
        memcpy(&old, memory + at, size);
        uint64_t next = rmw_apply(op, old, value) & mask(size);
        memcpy(memory + at, &next, size);
        release_all();
        return old;
    }
    uint64_t old = rmw_word(at, size, op, value);
    if (!active) atomic_store_explicit(&s->active, 0, memory_order_release);
    return old;
}

static __attribute__((noinline)) uint64_t first_cas(uint64_t at, uint64_t size, uint64_t expected, uint64_t value) {
    slot *s = admit(at, size);
    if (!s) {
        uint64_t old = 0;
        memcpy(&old, memory + at, size);
        if (old == (expected & mask(size))) {
            uint64_t next = value & mask(size);
            memcpy(memory + at, &next, size);
        }
        release_all();
        return old;
    }
    uint64_t old = cas_word(at, size, expected, value);
    if (!active) atomic_store_explicit(&s->active, 0, memory_order_release);
    return old;
}

static inline uint64_t rmw_ram(uint64_t at, uint64_t size, uint32_t op, uint64_t value) {
    if (op > RMW_SWAP) abort();
    return admitted(at, size) ? rmw_word(at, size, op, value) : first_rmw(at, size, op, value);
}

static inline uint64_t cas_ram(uint64_t at, uint64_t size, uint64_t expected, uint64_t value) {
    return admitted(at, size) ? cas_word(at, size, expected, value) : first_cas(at, size, expected, value);
}

// The translated machine knows the width at every scalar and atomic access.
// Ordinary loads and stores use relaxed ordering; atomic loads, stores,
// updates and fences are sequentially consistent.
#define WIDTH(N) \
    uint64_t wasm2blood_read_##N(uint64_t at) { return read_ram(at, N, __ATOMIC_RELAXED); } \
    void wasm2blood_write_##N(uint64_t at, uint64_t value) { write_ram(at, N, value, __ATOMIC_RELAXED); } \
    uint64_t wasm2blood_atomic_read_##N(uint64_t at) { return read_ram(at, N, __ATOMIC_SEQ_CST); } \
    void wasm2blood_atomic_write_##N(uint64_t at, uint64_t value) { write_ram(at, N, value, __ATOMIC_SEQ_CST); } \
    uint64_t wasm2blood_rmw_##N(uint64_t at, uint32_t op, uint64_t value) { return rmw_ram(at, N, op, value); } \
    uint64_t wasm2blood_cas_##N(uint64_t at, uint64_t expected, uint64_t value) { return cas_ram(at, N, expected, value); }
WIDTH(1)
WIDTH(2)
WIDTH(4)
WIDTH(8)
#undef WIDTH

void wasm2blood_fence(void) { __atomic_thread_fence(__ATOMIC_SEQ_CST); }

uint64_t wasm2blood_read_ram(uint64_t at, uint64_t size) { return read_ram(at, size, __ATOMIC_SEQ_CST); }

#ifdef BLOOD_SHARED
void wasm2blood_plug_pool(uint32_t, uint64_t, uint64_t, uint64_t, uint64_t);
int64_t wasm2blood_plug_shared(uint64_t, uint64_t, uint64_t);

void wasm2blood_init_jit(unsigned cpus, uint64_t epoch) {
    wasm2blood_plug_pool(cpus, (uintptr_t)memory, length, (uintptr_t)&closed, epoch);
}

// Generated blocks use this same admission protocol. A check at every
// block entry bounds the wait of an exclusive operation even for native
// loops that never miss in the TLB or return to the kernel.
int64_t wasm2blood_run_user(uint64_t index, int64_t cpu, int64_t regs) {
    if (!in_guest) abort();
    if (!admitted(0, 8) && !admit(0, 8)) {
        release_all();
        return -1;
    }
    return wasm2blood_plug_shared(index, (uint64_t)cpu, (uint64_t)regs);
}
#endif
