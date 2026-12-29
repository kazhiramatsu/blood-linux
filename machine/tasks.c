// Stacks for the tasks of the kernel, and the switch between them.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>

#ifndef MAP_NORESERVE
#define MAP_NORESERVE 0
#endif
#define STACK (4u << 20)
#define TASKS 4096

void wasm2blood_begin(uint8_t *m, size_t len, void *g, int64_t prev, int64_t next);

typedef struct { int64_t task; void *sp; void *stack; } parked;

static parked waiting[TASKS];
static void *spare[TASKS];
static int spares;
static void *current_stack; // NULL: the stack that the program started on
static int64_t from;
static struct { uint8_t *m; size_t len; void *g; int64_t prev, next; } fresh;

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
    wasm2blood_begin(fresh.m, fresh.len, fresh.g, fresh.prev, fresh.next);
    fprintf(stderr, "a task returned from its first function\n");
    abort();
}

void wasm2blood_event(const char *what, uint64_t since, uint64_t wanted, const uint8_t *text, size_t size);
int wasm2blood_timing(void);
uint64_t wasm2blood_now(void);

static parked *find(int64_t task) {
    for (unsigned i = (unsigned)((uint64_t)task >> 6) * 2654435761u % TASKS, n = 0; n < TASKS; n++, i = (i + 1) % TASKS)
        if (waiting[i].task == task) return &waiting[i];
    return NULL;
}

// An empty place has the task 0 and one that was left has -1, so that a search goes on behind it.
static parked *place(int64_t task) {
    for (unsigned i = (unsigned)((uint64_t)task >> 6) * 2654435761u % TASKS, n = 0; n < TASKS; n++, i = (i + 1) % TASKS)
        if (waiting[i].task == 0 || waiting[i].task == -1) { waiting[i].task = task; return &waiting[i]; }
    fprintf(stderr, "too many tasks\n");
    abort();
}

static void *new_stack(void) {
    if (spares) return spare[--spares];
    // A machine that goes on from a snapshot needs a new stack for each of its tasks at once.
    static char *piece;
    static size_t left;
    if (!left) {
        left = 32;
        piece = mmap(NULL, left * (STACK + 65536), PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON | MAP_NORESERVE, -1, 0);
        if (piece == MAP_FAILED) { perror("stack"); abort(); }
    }
    char *p = piece;
    piece += STACK + 65536;
    left--;
    mprotect(p, 65536, PROT_NONE);
    return p;
}

static void give_back(void *stack) {
    if (!stack) return;
    if (spares < TASKS) spare[spares++] = stack; else munmap(stack, STACK + 65536);
}

int64_t wasm2blood_switch_to(uint8_t *m, size_t len, void *g, int64_t prev, int64_t next, int32_t is_new, int32_t prev_dead) {
    if (wasm2blood_timing()) {
        char text[41];
        int size = snprintf(text, sizeof text, "%llx to %llx%s", (unsigned long long)prev, (unsigned long long)next, is_new ? ", new" : "");
        wasm2blood_event("task", wasm2blood_now(), 0, (uint8_t *)text, (size_t)size);
    }
    static void *nowhere;
    void **save = &nowhere, *mine = current_stack, *to;
    if (is_new) { // A task that starts again leaves its old stack behind.
        parked *old = find(next);
        if (old) { give_back(old->stack); old->task = -1; }
    }
    if (!prev_dead) { parked *p = place(prev); p->stack = mine; save = &p->sp; }
    if (is_new) {
        char *stack = new_stack();
        void **top = (void **)(stack + 65536 + STACK) - FRAME;
        for (int i = 0; i < FRAME; i++) top[i] = NULL;
        top[RETURN] = (void *)wasm2blood_first;
        fresh.m = m; fresh.len = len; fresh.g = g; fresh.prev = prev; fresh.next = next;
        to = top;
        current_stack = stack;
    } else {
        parked *p = find(next);
        if (!p) { fprintf(stderr, "switch to an unknown task\n"); abort(); }
        to = p->sp;
        current_stack = p->stack;
        p->task = -1;
    }
    // Nothing takes a stack between here and the swap, so the one that is running may go back already.
    if (prev_dead) give_back(mine);
    from = prev;
    wasm2blood_swap(save, to);
    return from;
}
