// A freestanding Linux arm64 program. Enter an image even when it has no shell,
// chroot utility or libc. All strings and numbers come from the host as argv.
typedef unsigned long word;
enum { MKDIRAT = 34, UMOUNT2 = 39, MOUNT = 40, CHDIR = 49, CHROOT = 51, EXIT = 93, SETGID = 144, SETUID = 146, SETGROUPS = 159, EXECVE = 221 };

static long call5(long number, long a, long b, long c, long d, long e) {
    register long x8 __asm__("x8") = number, x0 __asm__("x0") = a, x1 __asm__("x1") = b, x2 __asm__("x2") = c;
    register long x3 __asm__("x3") = d, x4 __asm__("x4") = e;
#ifdef BLOOD_PIN_CPU
    // The anonymous test mapping needs a sixth argument, offset zero.
    __asm__ volatile("mov x5, xzr\nsvc 0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2), "r"(x3), "r"(x4) : "x5", "memory");
#else
    __asm__ volatile("svc 0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2), "r"(x3), "r"(x4) : "memory");
#endif
    return x0;
}

static long call(long number, long a, long b, long c) { return call5(number, a, b, c, 0, 0); }

static void end(int code) { for (;;) call(EXIT, code, 0, 0); }
static void check(long result) { if (result < 0) end(126); }

static unsigned number(const char *s) {
    unsigned n = 0;
    if (!*s) end(126);
    while (*s) {
        if (*s < '0' || *s > '9') end(126);
        n = n * 10 + (unsigned)(*s++ - '0');
    }
    return n;
}

#ifdef BLOOD_PIN_CPU
// Only in the SMP test image. Its BusyBox has no taskset.
static void pin(unsigned cpu) {
    enum { SCHED_SETAFFINITY = 122 };
    if (cpu >= sizeof(word) * 8) end(126);
    word mask = 1ul << cpu;
    long result = call(SCHED_SETAFFINITY, 0, sizeof mask, (long)&mask);
    if (result < 0) end((int)-result);
}

// Keep one request in flight. The control executes exactly the same
// four pipe operations in one task. With two tasks a reply is required
// before the next write. Include the sequence in every checked reply.
static void pipe_exchanges(unsigned mode, unsigned rounds) {
    enum { CLOSE = 57, PIPE2 = 59, READ = 63, WRITE = 64, CLONE = 220, SIGCHLD = 17, WAIT4 = 260 };
    enum { LOOPBACK, SAME_CPU, SEPARATE_CPUS };
    if (mode > SEPARATE_CPUS || rounds == 0) end(126);
    int request[2], response[2];
    check(call(PIPE2, (long)request, 0, 0));
    check(call(PIPE2, (long)response, 0, 0));
    pin(0);
    long child = 0;
    if (mode != LOOPBACK) {
        child = call5(CLONE, SIGCHLD, 0, 0, 0, 0);
        check(child);
        if (!child) pin(mode == SAME_CPU ? 0 : 1);
        // An early exit must produce EOF at the other end.
        check(call(CLOSE, child ? request[0] : request[1], 0, 0));
        check(call(CLOSE, child ? response[1] : response[0], 0, 0));
    }
    int client = mode == LOOPBACK || child > 0;
    int server = mode == LOOPBACK || child == 0;
    for (unsigned i = 0; i < rounds; ++i) {
        unsigned x = i;
        if (client && call(WRITE, request[1], (long)&x, sizeof x) != sizeof x) end(111);
        if (server) {
            if (call(READ, request[0], (long)&x, sizeof x) != sizeof x || x != i) end(112);
            x = ~x;
            if (call(WRITE, response[1], (long)&x, sizeof x) != sizeof x) end(113);
        }
        if (client && (call(READ, response[0], (long)&x, sizeof x) != sizeof x || x != ~i)) end(114);
    }
    if (child > 0) {
        int status;
        if (call5(WAIT4, child, (long)&status, 0, 0, 0) != child || status != 0) end(115);
    }
    end(0);
}

// A writable mapping on CPU 0 and an executable mapping on CPU 1
// refer to the same frame. The reader signals from inside the generated
// function, then spins on a direct branch until the writer replaces it.
// No guest syscall or context switch is required to see the new code.
static void shared_code(void) {
    enum { CLONE = 220, SIGCHLD = 17, MMAP = 222, MPROTECT = 226, WAIT4 = 260 };
    pin(0);
    long address = call5(MMAP, 0, 8192, 3, 0x21, -1);
    check(address);
    volatile unsigned *code = (volatile unsigned *)address;
    volatile unsigned *ready = code + 1024;
    code[0] = 0xb9000001; // str w1,[x0]
    code[1] = 0x14000000; // b .
    code[2] = 0xd65f03c0; // ret
    long pid = call5(CLONE, SIGCHLD, 0, 0, 0, 0);
    check(pid);
    if (!pid) {
        pin(1);
        check(call(MPROTECT, address, 4096, 5));
        unsigned (*func)(volatile unsigned *, unsigned) = (void *)address;
        if (func(ready, 1) != 42) end(116);
        end(0);
    }
    while (!*ready) {
        int status;
        if (call5(WAIT4, pid, (long)&status, 1, 0, 0) != 0) end(117);
    }
    code[1] = 0x52800540; // mov w0,#42
    __asm__ volatile("dc cvau,%0\ndsb ish\nic ivau,%0\ndsb ish\nisb" : : "r"(address) : "memory");
    int status;
    if (call5(WAIT4, pid, (long)&status, 0, 0, 0) != pid || status != 0) end(118);

    // Remap the local instructions twice at the same virtual address.
    for (unsigned i = 0; i < 2; ++i) {
        check(call(MPROTECT, address, 4096, 3));
        code[0] = 0x52800000 | (i + 1) << 5; // mov w0,#value
        code[1] = 0xd65f03c0;
        check(call(MPROTECT, address, 4096, 5));
        unsigned (*func)(void) = (void *)address;
        if (func() != i + 1) end(119);
    }
    end(0);
}

// A fixed number of independent load/add/store operations per CPU.
// Each child verifies its own result before publishing completion.
static void compute(unsigned id) {
    volatile unsigned bins[256];
    for (unsigned i = 0; i < 256; ++i) bins[i] = i;
    for (unsigned i = 0; i < 262144; ++i) bins[i & 255] += id + 1;
    for (unsigned i = 0; i < 256; ++i) {
        if (bins[i] != i + 1024 * (id + 1)) end(125);
    }
}

// First fault in a private working set. Traverse more pages than
// the software TLB holds, then check every cache line we updated.
static void page_sweep(unsigned id) {
    enum { MMAP = 222, PAGES = 6144, ROUNDS = 64, STRIDE = 4096 / sizeof(unsigned) };
    long address = call5(MMAP, 0, PAGES * 4096, 3, 0x22, -1);
    check(address);
    volatile unsigned *bins = (volatile unsigned *)address;
    for (unsigned i = 0; i < PAGES; ++i) bins[i * STRIDE] = i;
    for (unsigned n = 0; n < ROUNDS; ++n)
        for (unsigned i = 0; i < PAGES; ++i) bins[i * STRIDE] += 1 + id;
    for (unsigned i = 0; i < PAGES; ++i)
        if (bins[i * STRIDE] != i + ROUNDS * (1 + id)) end(125);
}

// Each pair shares a single slot. Publishing the flag must make the
// payload visible, and the producer must wait for the reader's reply
// before reusing it. No system call separates the two memory accesses.
static void messages(unsigned *slot, unsigned reader, int barriers) {
    volatile unsigned *payload = slot + 1;
    int bad = 0;
    for (unsigned i = 1; i <= 4096; ++i) {
        if (barriers) {
            while (__atomic_load_n(slot, __ATOMIC_RELAXED) != reader) {}
            __asm__ volatile("dmb ishld" : : : "memory");
        } else {
            while (__atomic_load_n(slot, __ATOMIC_ACQUIRE) != reader) {}
        }
        if (reader) {
            if (payload[0] != i || payload[1] != ~i) bad = 1;
        } else {
            payload[0] = i;
            payload[1] = ~i;
        }
        if (barriers) {
            __asm__ volatile("dmb ish" : : : "memory");
            __atomic_store_n(slot, reader ^ 1, __ATOMIC_RELAXED);
        } else {
            __atomic_store_n(slot, reader ^ 1, __ATOMIC_RELEASE);
        }
    }
    if (bad) end(115);
}

// Force the guest's LSE instructions even when the compiler would
// normally emit a load-exclusive loop. Check both the updates and
// the sum of all old values returned to callers.
static void lse(unsigned *words, unsigned id) {
    unsigned sum = 0;
    for (unsigned i = 0; i < 1024; ++i) {
        unsigned prior;
        __asm__ volatile(".arch_extension lse\nldaddal %w[one], %w[prior], [%[addr]]"
                         : [prior] "=&r"(prior) : [one] "r"(1u), [addr] "r"(words + 2) : "memory");
        sum += prior;
        unsigned expected = __atomic_load_n(words + 3, __ATOMIC_RELAXED);
        for (;;) {
            unsigned old = expected;
            __asm__ volatile(".arch_extension lse\ncasal %w[old], %w[next], [%[addr]]"
                             : [old] "+&r"(old) : [next] "r"(expected + 1), [addr] "r"(words + 3) : "memory");
            if (old == expected) break;
            expected = old;
        }
    }
    words[4 + id] = sum;
}

// The first word is a futex barrier. The second must retain every
// increment by all children, even when they run on different CPUs.
static void shared_counter(unsigned cpus, int work) {
    enum { FUTEX = 98, WAIT = 0, WAKE = 1, CLONE = 220, SIGCHLD = 17, MMAP = 222, WAIT4 = 260, GETCPU = 168 };
    // Keep the same four children and barrier when measuring the
    // effect of spreading a fixed amount of work over more CPUs.
    unsigned workers = work == 6 ? 4 : cpus;
    long addr = call5(MMAP, 0, 4096, 3, 0x21, -1); // read/write, shared and anonymous
    check(addr);
    unsigned *words = (unsigned *)addr;
    for (unsigned i = 0; i < workers; ++i) {
        long pid = call5(CLONE, SIGCHLD, 0, 0, 0, 0);
        check(pid);
        if (pid) continue;
        unsigned cpu = i % cpus;
        pin(cpu);
        if (__atomic_add_fetch(words, 1, __ATOMIC_ACQ_REL) == workers) check(call(FUTEX, addr, WAKE, workers));
        for (;;) {
            unsigned seen = __atomic_load_n(words, __ATOMIC_ACQUIRE);
            if (seen == workers) break;
            long result = call5(FUTEX, addr, WAIT, seen, 0, 0);
            if (result < 0 && result != -11 && result != -4) end(120);
        }
        if (work == 1) compute(i);
        if (work == 3) lse(words, i);
        if (work == 5) page_sweep(i);
        if (work == 6) {
            for (unsigned n = 0; n < 16; ++n) compute(i);
            unsigned current = cpus;
            check(call(GETCPU, (long)&current, 0, 0));
            if (current != cpu) end(123);
        }
        if (work == 2 || work == 4) messages(words + 16 * (1 + i / 2), i % 2, work == 4);
        for (unsigned j = 0; j < (work ? 1 : 1024); ++j) __atomic_fetch_add(words + 1, 1, __ATOMIC_RELAXED);
        end(0);
    }
    for (unsigned i = 0; i < workers; ++i) {
        int status;
        check(call5(WAIT4, -1, (long)&status, 0, 0, 0));
        if (status != 0) end(121);
    }
    if (__atomic_load_n(words + 1, __ATOMIC_ACQUIRE) != workers * (work ? 1 : 1024)) end(122);
    if (work == 3) {
        unsigned total = cpus * 1024, sum = 0;
        for (unsigned i = 0; i < cpus; ++i) sum += words[4 + i];
        if (words[2] != total || words[3] != total || sum != total * (total - 1) / 2) end(114);
    }
    if (work) end(0);

    // Force the same task to resume on every CPU. Its syscall results,
    // stack and the mapping inherited by the children must survive each move.
    pin(cpus - 1);
    for (unsigned i = 0; i < 4 * cpus; ++i) {
        unsigned current = cpus;
        pin(i % cpus);
        check(call(GETCPU, (long)&current, 0, 0));
        if (current != i % cpus) end(123);
        if (__atomic_load_n(words + 1, __ATOMIC_ACQUIRE) != cpus * 1024) end(124);
    }
    end(0);
}

__attribute__((used)) static void run(word *stack) {
    word count = stack[0];
    char **a = (char **)(stack + 1);
    if (count == 2 && a[1][0] == 'j' && !a[1][1]) shared_code();
    if (count == 4 && a[1][0] == 'p' && !a[1][1]) pipe_exchanges(number(a[2]), number(a[3]));
    if (count < 2) end(126);
    int work = 0;
    if (count == 3 && a[1][0] && !a[1][1]) {
        if (a[1][0] == 'w') work = 1;
        if (a[1][0] == 'm') work = 2;
        if (a[1][0] == 'l') work = 3;
        if (a[1][0] == 'b') work = 4;
        if (a[1][0] == 's') work = 5;
        if (a[1][0] == 'f') work = 6;
    }
    unsigned cpu = number(a[work ? 2 : 1]);
    if (count == 2 || work) {
        if (work == 6) {
            if (cpu != 1 && cpu != 2 && cpu != 4) end(126);
        } else if (cpu < 2 || cpu > sizeof(word) * 8 || ((work == 2 || work == 4) && cpu % 2)) end(126);
        shared_counter(cpu, work);
    }
    pin(cpu);
    call(EXECVE, (long)a[2], (long)(a + 2), (long)(a + count + 1));
    end(127);
}
#else
// root cwd uid gid group-count [groups...] env-count [env...] path-count [paths...] argv...
__attribute__((used)) static void run(word *stack) {
    word count = stack[0];
    if (count < 10) end(126);
    char **a = (char **)(stack + 1), **last = a + count;
    // The host supplies mount points and the archive command. Ordinary
    // sessions always supply an absolute directory as their first argument.
    if (a[1][0] == '-') {
        enum { MS_BIND = 4096, AT_FDCWD = -100, EEXIST = 17 };
        if (count != 11) end(126);
        if (a[1][1] == 'u' && a[1][2] == 0) {
            // -u mountpoint... cwd program arg arg arg
            for (int i = 2; i < 6; ++i) check(call(UMOUNT2, (long)a[i], 0, 0));
            check(call(CHDIR, (long)a[6], 0, 0));
            call(EXECVE, (long)a[7], (long)(a + 7), (long)last);
            end(126);
        }
        if (a[1][1] != '-') end(126);
        for (int i = 2; i < 8; i += 2)
            check(call5(MOUNT, (long)a[i], (long)a[i + 1], 0, MS_BIND, 0));
        long r = call(MKDIRAT, AT_FDCWD, (long)a[8], 0777);
        if (r != -EEXIST) check(r);
        check(call5(MOUNT, (long)a[9], (long)a[8], (long)a[9], 0, (long)a[10]));
        end(0);
    }
    unsigned groups[256], n = number(a[5]);
    if (n > 256 || n + 9 >= count) end(126);
    for (unsigned i = 0; i < n; ++i) groups[i] = number(a[6 + i]);
    char **env = a + 7 + n;
    unsigned values = number(env[-1]);
    if ((word)(last - env) < (word)values + 3) end(126);
    char **paths = env + values + 1;
    unsigned tries = number(paths[-1]);
    if (!tries || tries >= (word)(last - paths)) end(126);
    paths[-1] = 0;
    char **args = paths + tries;
    check(call(CHROOT, (long)a[1], 0, 0));
    check(call(CHDIR, (long)a[2], 0, 0));
    check(call(SETGROUPS, n, (long)groups, 0));
    check(call(SETGID, number(a[4]), 0, 0));
    check(call(SETUID, number(a[3]), 0, 0));
    // Placement control only. Keep the two-CPU kernel, its workers,
    // the entrypoint and its children, but restrict the last two to CPU 0.
    enum { SET_AFFINITY = 122, GET_CPU = 168 };
    word mask = 1;
    unsigned cpu = 2;
    check(call(SET_AFFINITY, 0, sizeof mask, (long)&mask));
    check(call(GET_CPU, (long)&cpu, 0, 0));
    if (cpu != 0) end(123);
    int status = 127;
    for (; paths < args; ++paths) {
        long error = call(EXECVE, (long)*paths, (long)args, (long)env);
        if (error != -2 && error != -20) status = 126;
    }
    end(status);
}
#endif

__asm__(".text\n.globl _start\n_start: mov x0, sp\nb run\n");
