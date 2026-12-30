// `nc` for AF_VSOCK, as a program for the guest without a C library: `talk 52` connects to port 52 of the host, `talk -l 80` waits
// for somebody at port 80. It passes its input on, and prints what it gets.
typedef unsigned long word;
struct address { unsigned short family, zero; unsigned port, id; unsigned char rest[4]; };
struct awaited { int file; short events, happened; };

static long call(long number, long a, long b, long c, long d, long e) {
    register long x8 __asm__("x8") = number, x0 __asm__("x0") = a, x1 __asm__("x1") = b, x2 __asm__("x2") = c, x3 __asm__("x3") = d, x4 __asm__("x4") = e;
    __asm__ volatile("svc 0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2), "r"(x3), "r"(x4) : "memory");
    return x0;
}
enum { READ = 63, WRITE = 64, PPOLL = 73, EXIT = 93, SOCKET = 198, BIND = 200, LISTEN = 201, ACCEPT = 202, CONNECT = 203, SHUTDOWN = 210 };

static void end(int code) { for (;;) call(EXIT, code, 0, 0, 0, 0); }
static long sure(long result) { if (result < 0) end((int)-result); return result; }

static void pass_on(int to, const char *from, long size) {
    while (size > 0) { long n = sure(call(WRITE, to, (long)from, size, 0, 0)); from += n; size -= n; }
}

__attribute__((used)) static void run(word *stack) {
    char **words = (char **)(stack + 1);
    int waits = words[1] && words[1][0] == '-';
    unsigned port = 0;
    for (const char *c = words[1 + waits]; c && *c; c++) port = port * 10 + (unsigned)(*c - '0');
    struct address a = {.family = 40, .port = port, .id = waits ? ~0u : 2};
    int s = (int)sure(call(SOCKET, 40, 1, 0, 0, 0));
    if (waits) {
        sure(call(BIND, s, (long)&a, sizeof a, 0, 0));
        sure(call(LISTEN, s, 1, 0, 0, 0));
        s = (int)sure(call(ACCEPT, s, 0, 0, 0, 0));
    } else sure(call(CONNECT, s, (long)&a, sizeof a, 0, 0));
    static char some[65536];
    struct awaited all[2] = {{0, 1, 0}, {s, 1, 0}};
    for (;;) {
        sure(call(PPOLL, (long)all, 2, 0, 0, 0));
        if (all[1].happened) {
            long n = sure(call(READ, s, (long)some, sizeof some, 0, 0));
            if (n) pass_on(1, some, n); else all[1].file = -1;
        }
        if (all[0].happened) {
            long n = sure(call(READ, 0, (long)some, sizeof some, 0, 0));
            if (n) pass_on(s, some, n); else { all[0].file = -1; call(SHUTDOWN, s, 1, 0, 0, 0); }
        }
        all[0].happened = all[1].happened = 0;
        if (all[0].file < 0 && all[1].file < 0) end(0);
    }
}
__asm__(".globl _start\n_start: mov x0, sp\nb run\n");
