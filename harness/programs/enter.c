// A freestanding Linux arm64 program. Enter an image even when it has no shell,
// chroot utility or libc. All strings and numbers come from the host as argv.
typedef unsigned long word;
enum { CHDIR = 49, CHROOT = 51, EXIT = 93, SETGID = 144, SETUID = 146, SETGROUPS = 159, EXECVE = 221 };

static long call(long number, long a, long b, long c) {
    register long x8 __asm__("x8") = number, x0 __asm__("x0") = a, x1 __asm__("x1") = b, x2 __asm__("x2") = c;
    __asm__ volatile("svc 0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2) : "memory");
    return x0;
}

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

// root cwd uid gid group-count [groups...] env-count [env...] path-count [paths...] argv...
__attribute__((used)) static void run(word *stack) {
    word count = stack[0];
    if (count < 10) end(126);
    char **a = (char **)(stack + 1), **last = a + count;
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
    int status = 127;
    for (; paths < args; ++paths) {
        long error = call(EXECVE, (long)*paths, (long)args, (long)env);
        if (error != -2 && error != -20) status = 126;
    }
    end(status);
}

__asm__(".text\n.globl _start\n_start: mov x0, sp\nb run\n");
