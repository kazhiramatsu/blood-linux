// Stacks for the tasks of the kernel, and the switch between them.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>

#ifndef MAP_NORESERVE
#define MAP_NORESERVE 0
#endif
#if defined(__linux__) && !defined(MADV_GUARD_INSTALL)
#define MADV_GUARD_INSTALL 102 // Since Linux 6.13.
#endif
// The deepest stack ever seen has 12 KB. Those that lie close together share the pages of the page table.
#define STACK (192u << 10)
#define GUARD 65536
#define TASKS 4096
// Stacks lie one after the other from here, in every machine, as they refer to each other's addresses. So they can be kept in a file.
#define STACKS 0x2000000000u
#define PLACE (STACK + GUARD)

#if defined(BLOOD_SHARED)
#define PER_CPU _Thread_local
static PER_CPU volatile uint64_t handoff;
void wasm2blood_begin_shared(uint64_t saved, int64_t prev, int64_t next);
#else
#define PER_CPU
void wasm2blood_begin(uint8_t *m, size_t len, void *g, int64_t prev, int64_t next);
#endif

// `bare`: its stack has no guard yet. `next`: the number of the next one in the same list, or 0.
typedef struct { int64_t task; void *sp; char *stack; uint32_t bare, next; } parked;

// The tasks that do not run, those with a number in the first `used` places. `lists`: where the search for a task begins. `left`: the
// list of places that were left. All that a machine with few tasks needs of this is on one page.
enum { LISTS = 256 };
static PER_CPU struct { uint16_t lists[LISTS]; uint32_t used, left; parked at[TASKS]; } waiting __attribute__((aligned(4096)));
static PER_CPU void *spare[TASKS];
static PER_CPU int spares, places; // How many places there are for stacks, and how many of them are free.
static PER_CPU void *current_stack; // NULL: the stack that the program started on
static PER_CPU int64_t from;
static PER_CPU struct { uint8_t *m; size_t len; void *g; int64_t prev, next; } fresh;

// Saves the registers that a call preserves on the current stack, stores its address in *save and
// goes on with the stack at `to`.
void wasm2blood_swap(void **save, void *to);

#if defined(__APPLE__)
#define NAME "_wasm2blood_swap"
#define FIRST "_wasm2blood_first"
#else
#define NAME "wasm2blood_swap"
#define FIRST "wasm2blood_first"
#endif

#if defined(__aarch64__)
__asm__(
    ".text\n.balign 16\n.globl " NAME "\n" NAME ":\n"
    "stp x29, x30, [sp, #-160]!\n"
    "stp x19, x20, [sp, #16]\n stp x21, x22, [sp, #32]\n stp x23, x24, [sp, #48]\n"
    "stp x25, x26, [sp, #64]\n stp x27, x28, [sp, #80]\n"
    "stp d8, d9, [sp, #96]\n stp d10, d11, [sp, #112]\n stp d12, d13, [sp, #128]\n stp d14, d15, [sp, #144]\n"
    "mov x9, sp\n str x9, [x0]\n mov sp, x1\n"
    "ldp x19, x20, [sp, #16]\n ldp x21, x22, [sp, #32]\n ldp x23, x24, [sp, #48]\n"
    "ldp x25, x26, [sp, #64]\n ldp x27, x28, [sp, #80]\n"
    "ldp d8, d9, [sp, #96]\n ldp d10, d11, [sp, #112]\n ldp d12, d13, [sp, #128]\n ldp d14, d15, [sp, #144]\n"
    "ldp x29, x30, [sp], #160\n ret\n");
#define FRAME 20
#define RETURN 1
#elif defined(__x86_64__)
__asm__(
    ".text\n.balign 16\n.globl " NAME "\n" NAME ":\n"
    "push %rbp\n push %rbx\n push %r12\n push %r13\n push %r14\n push %r15\n"
    "mov %rsp, (%rdi)\n mov %rsi, %rsp\n"
    "pop %r15\n pop %r14\n pop %r13\n pop %r12\n pop %rbx\n pop %rbp\n ret\n");
#define FRAME 8
#define RETURN 6
#endif

void wasm2blood_first(void) {
#if defined(BLOOD_SHARED)
    wasm2blood_begin_shared(handoff, fresh.prev, fresh.next);
#else
    wasm2blood_begin(fresh.m, fresh.len, fresh.g, fresh.prev, fresh.next);
#endif
    fprintf(stderr, "a task returned from its first function\n");
    abort();
}

void wasm2blood_event(const char *what, uint64_t since, uint64_t wanted, const uint8_t *text, size_t size);
int wasm2blood_timing(void);
uint64_t wasm2blood_now(void);

// Tasks lie 2 KB or more apart in the kernel's memory.
static uint16_t *list_of(int64_t task) { return &waiting.lists[((uint64_t)task >> 11 ^ (uint64_t)task >> 19) % LISTS]; }

static parked *find(int64_t task) {
    for (uint32_t i = *list_of(task); i; i = waiting.at[i - 1].next)
        if (waiting.at[i - 1].task == task) return &waiting.at[i - 1];
    return NULL;
}

static parked *place(int64_t task) {
    uint32_t i = waiting.left;
    if (i) waiting.left = waiting.at[i - 1].next;
    else if (waiting.used < TASKS) i = ++waiting.used;
    else { fprintf(stderr, "too many tasks\n"); abort(); }
    uint16_t *list = list_of(task);
    parked *p = &waiting.at[i - 1];
    p->task = task;
    p->next = *list;
    *list = (uint16_t)i;
    return p;
}

static void leave(parked *p) {
    uint32_t i = (uint32_t)(p - waiting.at) + 1;
    uint16_t *list = list_of(p->task);
    if (*list == i) *list = (uint16_t)p->next;
    else {
        parked *before = &waiting.at[*list - 1];
        while (before->next != i) before = &waiting.at[before->next - 1];
        before->next = p->next;
    }
    p->task = 0;
    p->next = waiting.left;
    waiting.left = i;
}

// Makes the pages at the end of a stack fail. To do this without splitting the mapping is much faster, where the system can.
static void guard(char *p) {
#if defined(__linux__)
    static PER_CPU int cannot;
    if (!cannot && !madvise(p, GUARD, MADV_GUARD_INSTALL)) return;
    cannot = 1;
#endif
    if (mprotect(p, GUARD, PROT_NONE)) { perror("stack"); abort(); }
}

static void *new_stack(void) {
    if (spares) return spare[--spares];
    // A machine that goes on from a snapshot may need a new stack for each of its tasks at once.
    static PER_CPU char *piece;
    static PER_CPU size_t left;
    if (!left) {
        left = 32;
        piece = mmap((char *)STACKS + (size_t)places * PLACE, left * PLACE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON | MAP_NORESERVE, -1, 0);
        if (piece == MAP_FAILED) { perror("stack"); abort(); }
    }
    char *p = piece;
    piece += PLACE;
    left--;
    places++;
    guard(p);
#if defined(MADV_POPULATE_WRITE)
    // Every task uses this much, and few use more. Where the system cannot do this, the page comes when it is needed.
    madvise(p + PLACE - 4096, 4096, MADV_POPULATE_WRITE);
#endif
    return p;
}

static void give_back(void *stack) {
    if (!stack) return;
    if (spares < TASKS) spare[spares++] = stack; else munmap(stack, PLACE);
}

// A stack on which `first` begins.
static void *begin_with(char *stack, void (*first)(void)) {
    void **top = (void **)(stack + PLACE) - FRAME;
    for (int i = 0; i < FRAME; i++) top[i] = NULL;
    top[RETURN] = (void *)first;
    return top;
}

int64_t wasm2blood_switch_to(uint8_t *m, size_t len, void *g, int64_t prev, int64_t next, int32_t is_new, int32_t prev_dead) {
    if (wasm2blood_timing()) {
        char text[41];
        int size = snprintf(text, sizeof text, "%llx to %llx%s", (unsigned long long)prev, (unsigned long long)next, is_new ? ", new" : "");
        wasm2blood_event("task", wasm2blood_now(), 0, (uint8_t *)text, (size_t)size);
    }
    static PER_CPU void *nowhere;
    void **save = &nowhere, *mine = current_stack, *to;
    if (is_new) { // A task that starts again leaves its old stack behind.
        parked *old = find(next);
        if (old) { give_back(old->stack); leave(old); }
    }
    if (!prev_dead) { parked *p = place(prev); p->stack = mine; p->bare = 0; save = &p->sp; }
    if (is_new) {
        char *stack = new_stack();
        fresh.m = m; fresh.len = len; fresh.g = g; fresh.prev = prev; fresh.next = next;
        to = begin_with(stack, wasm2blood_first);
        current_stack = stack;
    } else {
        parked *p = find(next);
        if (!p) { fprintf(stderr, "switch to an unknown task\n"); abort(); }
        to = p->sp;
        current_stack = p->stack;
        if (p->bare) guard(p->stack);
        leave(p);
    }
    // Nothing takes a stack between here and the swap, so the one that is running may go back already.
    if (prev_dead) give_back(mine);
    from = prev;
    wasm2blood_swap(save, to);
    return from;
}

#if defined(BLOOD_SHARED)
// Each host thread has its own parked stacks. The handle always stays
// on the same host thread, including when a task changes its guest CPU.
int64_t wasm2blood_switch_shared(uint64_t saved, int64_t prev, int64_t next, int32_t is_new, int32_t dead, uint64_t *incoming) {
    handoff = saved;
    int64_t came = wasm2blood_switch_to(NULL, 0, NULL, prev, next, is_new, dead);
    *incoming = handoff;
    return came;
}

void wasm2blood_stack_drop(int64_t task) {
    parked *p = find(task);
    if (p) { give_back(p->stack); leave(p); }
}
#endif

// For a snapshot that holds the stacks as well (snapshot.c).

static PER_CPU void *running; // The stack pointer of the task that asked for one.

// Runs `then`, which does not return, on another stack, and leaves this one as those are of tasks that do not run. It returns
// in the machines that go on from the snapshot.
void wasm2blood_aside(void (*then)(void)) { wasm2blood_swap(&running, begin_with(new_stack(), then)); }

// On a stack of its own, not the one that the program started on, which is at another place in every machine.
void wasm2blood_run(void (*first)(void)) {
    static PER_CPU void *nowhere;
    current_stack = new_stack();
    wasm2blood_swap(&nowhere, begin_with(current_stack, first));
}

// Where the stacks are of the tasks that exist, the running one first. Returns how many, or 0 if one has another place, or if there
// are more than `most`. `*size`: how much memory there is for stacks.
int wasm2blood_stacks(int64_t at[][3], int most, uint64_t *size) {
    int n = 1;
    at[0][0] = 0; at[0][1] = (int64_t)running; at[0][2] = (int64_t)current_stack;
    for (uint32_t i = 0; i < waiting.used; i++) {
        const parked *p = &waiting.at[i];
        if (!p->task) continue;
        if (n == most) return 0;
        at[n][0] = p->task; at[n][1] = (int64_t)p->sp; at[n++][2] = (int64_t)p->stack;
    }
    *size = (uint64_t)places * PLACE;
    for (int i = 0; i < n; i++) if ((uint64_t)at[i][2] - STACKS >= *size) return 0;
    return n;
}

void *wasm2blood_stacks_at(void) { return (void *)STACKS; }
uint64_t wasm2blood_stack_end(int64_t stack) { return (uint64_t)stack + PLACE; }

// Goes on with the first of these tasks. The stacks are in their places.
_Noreturn void wasm2blood_stacks_go(int64_t (*at)[3], int n, uint64_t size) {
    static PER_CPU void *nowhere;
    for (int i = 1; i < n; i++) { parked *p = place(at[i][0]); p->sp = (void *)at[i][1]; p->stack = (char *)at[i][2]; p->bare = 1; }
    places = (int)(size / PLACE); // New stacks come behind these.
    current_stack = (void *)at[0][2];
    guard(current_stack);
    wasm2blood_swap(&nowhere, (void *)at[0][1]);
    abort();
}
