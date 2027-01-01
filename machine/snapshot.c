// A kernel that has booted, kept in a file, and started again from there.
//
// LINUX_SAVE names the file to write: the kernel boots, takes its console input to the end, and is written when it has
// nothing left to do. LINUX_SNAPSHOT names one to go on from. Its pages are mapped, not read, so that a machine costs what
// it touches. The code that the translator made for the guest is kept behind the pages.
//
// Machines that go on from the same file write to the same pages first, and to get each one by a fault of its own is slow. So
// a new snapshot is tried by two machines that are thrown away. They run `echo` and a small program and switch off, or do what
// LINUX_TRY says.
// - The first translates all code again. That takes the place of the code in the snapshot, most of which only the boot has
//   needed.
// - The second notes which pages it writes: of its memory, of this program's data and of what the translator has. Later machines
//   get these at once, which is less work for the system, too: a page that was read before it is written costs more than twice as
//   much. Only those for the first answer are there from the beginning. The others follow in parts: after that answer, when the
//   shell starts a program, and when one switches the machine off. To do the same for pages that are only read is no faster.
//
// When the kernel lets its memory be copied, every task has parked: what it was doing is in that memory alone. A machine that goes
// on from there has to start each of them again, thirty and more, and they all look for work and go back to sleep. Where the
// addresses of this program are fixed, that is done once: another machine goes on from the first snapshot, and when all its tasks
// sleep, it is written again, with their stacks. The task that would now park the others has stopped just before that. In a machine
// that goes on from there it does instead what it does after any snapshot: it sets the clock, gets new random numbers, and so on.
//
// LINUX_CODE names a file for the translated code of machines that boot. One that finds none there, or that of another build,
// writes it when it ends. The others need not translate the same programs again. Each page of code is compared before it is
// used, as in a machine that goes on.
//
// LINUX_BOOT_CODE lives in the daemon's private directory or beside a trusted
// machine build. Save only the translator's work through the mount helper. Each
// guest boots with fresh memory, files, devices, entropy and running processes.
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#if defined(__linux__)
#include <elf.h>
#include <sys/syscall.h>
#include <sys/uio.h>
#endif
#if defined(__APPLE__)
#include <mach-o/ldsyms.h>
#include <mach-o/loader.h>
#endif
#include "kernel_id.h" // KERNEL_ID, GLOBALS

#ifndef MAP_NORESERVE
#define MAP_NORESERVE 0
#endif
#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif

enum { PAGE = 4096, PART = 16384, HEAD = 65536, RUNS = 1000, NEAR = 32, SPANS = 2000, STACKS = 500 };
enum { IRQ_SNAPSHOT = 8, IRQ_DROP_CACHES = 11 };

typedef struct { uint64_t at, size, from; } run;
typedef struct { uint32_t page, pages; } span; // The page's number in its area, of which there are eight: AREA * area + page.
enum { AREA = 1 << 29 };
enum { START, ANSWERED, PROGRAM, LAST, PHASES }; // Until it has answered, starts a program, switches off, and has ended.
typedef struct {
    char magic[16], id[72];
    uint8_t build[24];
    uint64_t length, clock, runs, translated; // `translated`: where that code is, or 0
    uint64_t globals[32];
    run run[RUNS];
    uint64_t until[PHASES]; // Where the pages of each phase end in the list.
    span span[SPANS]; // The pages that a machine writes, each in the first phase that needs it.
    uint64_t disks[16][2]; // As disk.c tells them apart.
    uint64_t network[2]; // As net.c tells it.
    uint64_t stacks, stacks_size, stacks_from; // How many stacks there are, or 0; how much memory for them, and where that is.
    int64_t stack[STACKS][3];
} head;
_Static_assert(sizeof(head) <= HEAD, "the head of a snapshot");

uint64_t wasm2blood_guest_save(int f, uint64_t at);
void wasm2blood_guest_load(int f, uint64_t at), wasm2blood_guest_begin(uint8_t *m), wasm2blood_guest_memory(void *at[4], uint64_t size[4]);
void wasm2blood_resume(uint8_t *m, size_t len, void *g);
void wasm2blood_reset(uint8_t *m, size_t len, void *g, uint64_t cpu);
extern uint64_t wasm2blood_start, wasm2blood_irq_word, wasm2blood_processor;
int wasm2blood_learning(void);

static union { head h; uint8_t bytes[HEAD]; } file __attribute__((aligned(16)));
static uint64_t globals[32]; // Of the kernel that goes on.
static int asked;
static struct { uint8_t *at; uint64_t size; } area[7]; // Of a machine that goes on: its memory, this program, what the translator has, its stacks.
enum { FREEZE = 1, TRANSLATE, NOTE }; // What the machines do that try a new snapshot.

int wasm2blood_stacks(int64_t at[][3], int most, uint64_t *size);
void *wasm2blood_stacks_at(void);
uint64_t wasm2blood_stack_end(int64_t stack);
_Noreturn void wasm2blood_stacks_go(int64_t (*at)[3], int n, uint64_t size);
void wasm2blood_aside(void (*then)(void)), wasm2blood_run(void (*first)(void));
void wasm2blood_disks(int kept), wasm2blood_disks_known(uint64_t known[16][2]);
int wasm2blood_live_disks(uint64_t known[16][2], uint64_t identity[16][2]);
int wasm2blood_checkpoint_take(char token[17]);
void wasm2blood_checkpoint_done(void);
void wasm2blood_net_known(uint64_t known[2]);
int wasm2blood_net_again(const uint64_t known[2]);
// Where a machine has its memory that goes on from a snapshot. Its stacks refer to these addresses.
#define MEMORY 0x3000000000u

// LINUX_TIME: when things happened, from the start of the program. First the stages, then what the kernel wrote, read and
// waited for.
int wasm2blood_timing(void) { static int on = -1; if (on < 0) on = getenv("LINUX_TIME") != NULL; return on; }
static struct { const char *what; uint64_t at; } stamps[16];
static struct { const char *what; uint64_t at, took, wanted; char text[41]; } events[16384];
static int stamped, happened;
static uint64_t now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (uint64_t)t.tv_sec * 1000000000u + (uint64_t)t.tv_nsec; }
void wasm2blood_stamp(const char *what) {
    if (!wasm2blood_timing()) return;
    for (int i = 0; i < stamped; i++) if (stamps[i].what == what) return;
    if (stamped < 16) { stamps[stamped].what = what; stamps[stamped++].at = now(); }
}
int wasm2blood_restoring(void);
uint64_t wasm2blood_now(void) { return now(); }
void wasm2blood_event(const char *what, uint64_t since, uint64_t wanted, const uint8_t *text, size_t size) {
    if ((size_t)happened == sizeof events / sizeof *events) return;
    events[happened].what = what; events[happened].at = since; events[happened].took = now() - since; events[happened].wanted = wanted;
    for (size_t i = 0; i < size && i < 40; i++) events[happened].text[i] = text[i] < 32 || text[i] > 126 ? '.' : (char)text[i];
    happened++;
}
void wasm2blood_stamps(void) {
    if (!wasm2blood_timing()) return;
    for (int i = 0; i < happened; i++) {
        fprintf(stderr, "%12.6f ms %-5s %11.6f ms", (double)(events[i].at - stamps[0].at) / 1e6, events[i].what, (double)events[i].took / 1e6);
        if (events[i].wanted) fprintf(stderr, " of %.3f", events[i].wanted == UINT64_MAX ? -1 : (double)events[i].wanted / 1e6);
        fprintf(stderr, " %s\n", events[i].text);
    }
    for (int i = 0; i < stamped; i++) fprintf(stderr, "%s%s %.3f ms", i ? ", " : "stamps: ", stamps[i].what, (double)(stamps[i].at - stamps[0].at) / 1e6);
    fprintf(stderr, ", end %.3f ms\n", (double)(now() - stamps[0].at) / 1e6);
    if (strcmp(getenv("LINUX_TIME"), "maps")) return;
    int maps = open("/proc/self/maps", O_RDONLY | O_CLOEXEC);
    char part[4096];
    for (ssize_t n; maps >= 0 && (n = read(maps, part, sizeof part)) > 0;) fwrite(part, 1, (size_t)n, stderr);
}

int wasm2blood_restoring(void) { return getenv("LINUX_SNAPSHOT") != NULL || getenv("LINUX_LIVE_FD") != NULL; }

#if defined(__linux__)
extern const Elf64_Ehdr __ehdr_start; // From the linker, as these.
extern char __executable_start[], _end[];
#endif

// Tells the builds of this program apart. What a machine leaves in a file only fits the build that it ran.
static const uint8_t *build(void) {
    static uint8_t id[24];
#if defined(__linux__)
    const Elf64_Phdr *p = (const Elf64_Phdr *)((const uint8_t *)&__ehdr_start + __ehdr_start.e_phoff);
    for (int i = 0; i < __ehdr_start.e_phnum && !id[0]; i++)
        for (uint64_t at = p[i].p_vaddr, end = at + p[i].p_memsz; p[i].p_type == PT_NOTE && at + sizeof(Elf64_Nhdr) < end;) {
            const Elf64_Nhdr *n = (const Elf64_Nhdr *)at;
            const uint8_t *text = (const uint8_t *)(n + 1) + ((n->n_namesz + 3) & ~3u);
            if (n->n_type == NT_GNU_BUILD_ID && n->n_descsz < sizeof id) { id[0] = (uint8_t)n->n_descsz; memcpy(id + 1, text, n->n_descsz); }
            at = (uint64_t)text + ((n->n_descsz + 3) & ~3u);
        }
#elif defined(__APPLE__)
    const uint8_t *at = (const uint8_t *)(&_mh_execute_header + 1);
    for (uint32_t i = 0; i < _mh_execute_header.ncmds && !id[0]; i++, at += ((const struct load_command *)at)->cmdsize) {
        const struct uuid_command *c = (const struct uuid_command *)at;
        if (c->cmd == LC_UUID) { id[0] = sizeof c->uuid; memcpy(id + 1, c->uuid, sizeof c->uuid); }
    }
#endif
    if (!id[0]) { fprintf(stderr, "this program does not say which build it is\n"); exit(5); }
    return id;
}

// The console has no more input and the kernel would wait: asks it, once, to bring its tasks to rest.
int wasm2blood_ask_snapshot(uint8_t *m) {
    int freeze = wasm2blood_learning() == FREEZE;
    if (asked || !wasm2blood_irq_word || !(freeze || getenv("LINUX_SAVE"))) return 0;
    asked = 1;
    __atomic_fetch_or((uint32_t *)(m + wasm2blood_irq_word), 1u << IRQ_SNAPSHOT | (freeze ? 0 : 1u << IRQ_DROP_CACHES), __ATOMIC_SEQ_CST);
    return 1;
}

// Which of the machines this is that try a new snapshot, or 0.
int wasm2blood_learning(void) {
    static int which = -1;
    if (which < 0) which = getenv("LINUX_LEARN") && getenv("LINUX_SNAPSHOT") ? atoi(getenv("LINUX_LEARN")) : 0;
    return which;
}

static _Noreturn void fail(const char *what) { fprintf(stderr, "snapshot: %s: %s\n", what, strerror(errno)); exit(5); }

static int write_at(int f, const uint8_t *p, size_t n, uint64_t at) {
    while (n) {
        ssize_t w = pwrite(f, p, n, (off_t)at);
        if (w < 0 && errno == EINTR) continue;
        if (w <= 0) { if (!w) errno = EIO; return 0; }
        p += w; n -= (size_t)w; at += (uint64_t)w;
    }
    return 1;
}

static void put(int f, const uint8_t *p, size_t n, uint64_t at) {
    if (!write_at(f, p, n, at)) fail("write");
}

// A parked machine cannot change the pages as we write them. Most
// parts are either entirely free or can go straight to the file. Only
// mixed parts need a buffer to clear the pages Linux has released.
static const uint8_t *saved_part(const uint8_t *data, uint64_t first, const uint8_t *map, uint64_t bits) {
    enum { PAGES = PART / PAGE };
    static const uint8_t zero[PART];
    static uint8_t mixed[PART];
    unsigned unused = 0;
    for (unsigned k = 0; map && k < PAGES && first + k < bits; ++k) {
        uint64_t page = first + k;
        unused |= (unsigned)(map[page / 8] >> (page % 8) & 1) << k;
    }
    if (unused == (1u << PAGES) - 1) return NULL;
    if (unused) {
        for (unsigned k = 0; k < PAGES; ++k)
            memcpy(mixed + k * PAGE, unused & (1u << k) ? zero : data + k * PAGE, PAGE);
        data = mixed;
    }
    return memcmp(data, zero, PART) ? data : NULL;
}

// This program becomes the machine `which` that tries the new snapshot.
static _Noreturn void try(const char *path, int which) {
#if defined(__linux__)
    int line[2], nothing = open("/dev/null", O_WRONLY | O_CLOEXEC);
    const char *input = getenv("LINUX_TRY");
    size_t size = input && *input ? strlen(input) : 0;
    if (!size || size > 4096) { input = "echo 'a' \"b\"\nuname -a\npoweroff -f\n"; size = strlen(input); } // More might not fit into the pipe.
    if (which == FREEZE) size = 0;
    char number[2] = {(char)('0' + which), 0};
    if (nothing < 0 || pipe(line) || (size && write(line[1], input, size) != (ssize_t)size)) fail("try");
    close(line[1]);
    unsetenv("LINUX_SAVE");
    setenv("LINUX_SNAPSHOT", path, 1);
    setenv("LINUX_LEARN", number, 1);
    dup2(line[0], 0);
    dup2(nothing, 1);
    char *args[] = {"blood-linux", NULL};
    execv("/proc/self/exe", args);
    fail("try");
#endif
    exit(0);
}

static int new_file(const char *path, char *next, size_t size) {
    snprintf(next, size, "%s.%d", path, (int)getpid());
    int f = open(next, O_RDWR | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
    if (f < 0) fail(next);
    return f;
}

// Writes the machine's memory. The bits in `map` say which pages are free. Returns where the file goes on.
static uint64_t put_memory(int f, const uint8_t *m, size_t len, const void *g, const uint8_t *map, uint64_t bits) {
    head *h = &file.h;
    int32_t pages64;
    memcpy(&pages64, g, 4);
    uint64_t parts = (uint64_t)pages64 * 65536 / PART, at = HEAD, last = 0;
    memset(h, 0, sizeof *h);
    memcpy(h->magic, "blood-linux 8", 14);
    strncpy(h->id, KERNEL_ID, sizeof h->id - 1);
    memcpy(h->build, build(), sizeof h->build);
    h->length = len;
    wasm2blood_disks_known(h->disks);
    wasm2blood_net_known(h->network);
    h->clock = now() - wasm2blood_start;
    memcpy(h->globals, g, GLOBALS);
    // Adjacent retained parts can share one write. Flush at a hole or
    // a mixed part before advancing the file offset past it.
    size_t pending = 0;
    for (uint64_t i = 0; i < parts; i++) {
        const uint8_t *data = m + i * PART;
        const uint8_t *part = saved_part(data, i * (PART / PAGE), map, bits);
        if (pending && (pending >= 1048576 || part != data)) {
            if (!write_at(f, data - pending, pending, at - pending)) return 0;
            pending = 0;
        }
        if (!part) continue;
        run *r = h->runs ? &h->run[h->runs - 1] : NULL;
        // A small hole is cheaper than another mapping.
        if (r && (i - last <= NEAR || h->runs == RUNS)) { at += (i - last - 1) * PART; r->size = (i + 1) * PART - r->at; }
        else { r = &h->run[h->runs++]; r->at = i * PART; r->size = PART; r->from = at; }
        if (part == data) pending += PART;
        else if (!write_at(f, part, PART, at)) return 0;
        at += PART;
        last = i;
    }
    if (pending && !write_at(f, m + parts * PART - pending, pending, at - pending)) return 0;
    return at;
}

static uint64_t put_code(int f, uint64_t at) {
    uint64_t code = wasm2blood_guest_save(f, at);
    if (code) file.h.translated = at;
    return code;
}

static void finish(int f, const char *next, const char *path) {
    put(f, file.bytes, HEAD, 0);
    if (close(f) || rename(next, path)) fail(path);
}

static void say(const char *what, uint64_t size, uint64_t code) {
    fprintf(stderr, "snapshot: %s%.1f MB in %llu parts, %.1f MB of it translated code\n", what, (double)size / 1e6, (unsigned long long)file.h.runs, (double)code / 1e6);
}

// Whether what a stack holds is right in another process as well: all of this program is where it was.
static int fixed(void) {
#if defined(__linux__)
    return sysconf(_SC_PAGESIZE) == PAGE;
#else
    return 0;
#endif
}

static struct { uint8_t *m; size_t len; void *g; } cold;

// All tasks sleep, and this is a stack of its own. The file has the memory, the stacks at the offsets that they have from the first
// one, and the code.
static _Noreturn void put_all(void) {
    const char *path = getenv("LINUX_SNAPSHOT");
    head *h = &file.h;
    char next[4096];
    int f = new_file(path, next, sizeof next);
    uint64_t at = put_memory(f, cold.m, cold.len, cold.g, NULL, 0), end = at, size = 0, first = (uint64_t)wasm2blood_stacks_at();
    if (!at) fail("write");
    int n = cold.m == (uint8_t *)MEMORY ? wasm2blood_stacks(h->stack, STACKS, &size) : 0;
    if (!n) { // The first snapshot is still there.
        fprintf(stderr, "snapshot: cannot keep the stacks\n");
        unlink(next);
        try(path, TRANSLATE);
    }
    for (int i = 0; i < n; i++) {
        uint64_t from = (uint64_t)h->stack[i][1] & -(uint64_t)PAGE, to = wasm2blood_stack_end(h->stack[i][2]);
        put(f, (uint8_t *)from, to - from, at + from - first);
        if (at + to - first > end) end = at + to - first;
    }
    h->stacks = (uint64_t)n; h->stacks_size = end - at; h->stacks_from = at;
    uint64_t code = put_code(f, end);
    finish(f, next, path);
    say("with stacks, ", end + code, code);
    try(path, TRANSLATE);
}

// The kernel's task calls this that parks the others, when it is about to do so. Returns 1 in a machine that goes on from here.
int32_t wasm2blood_freeze(uint8_t *m, size_t len, void *g) {
    if (wasm2blood_learning() != FREEZE || !asked) return 0;
    wasm2blood_reset(m, len, g, wasm2blood_processor);
    cold.m = m; cold.len = len; cold.g = g;
    wasm2blood_aside(put_all);
    return 1;
}

static const char live_magic[16] = "blood-live 1";

// The harness keeps the newly created file open from before the first
// write through fsync. Report its identity along with the mounted disks.
static int save_live(int dir, const uint8_t *m, size_t len, const void *g, const uint8_t *map,
                     uint64_t bits, uint64_t identity[17][2]) {
    int fd = openat(dir, "memory", O_RDWR | O_NONBLOCK | O_NOFOLLOW | O_CLOEXEC);
    if (fd < 0) return 0;
    struct stat st;
    if (fstat(fd, &st) || !S_ISREG(st.st_mode) || st.st_nlink != 1 || st.st_size ||
        st.st_uid != geteuid() || (st.st_mode & 077)) {
        close(fd);
        return 0;
    }
    identity[16][0] = st.st_dev;
    identity[16][1] = st.st_ino;
    uint64_t at = put_memory(fd, m, len, g, map, bits);
    memcpy(file.h.magic, live_magic, sizeof live_magic);
    int ok = at && wasm2blood_live_disks(file.h.disks, identity);
    if (ok && !put_code(fd, at)) ok = !ftruncate(fd, (off_t)at);
    ok = ok && write_at(fd, file.bytes, HEAD, 0);
    return !close(fd) && ok;
}

// The CPU is parked and block I/O is synchronous. Hold this exact
// point until the harness has made independent copies of all disks.
// A disconnected client or a lost acknowledgement aborts publication.
static char capture(int client, const char *key, uint8_t *m, size_t len, void *g, int result,
                    const uint8_t *map, uint64_t bits) {
    if (result) return 'P';
    if (!*key) return 'B';
    const char *root = getenv("LINUX_LIVE");
    char path[4096];
    int n = root ? snprintf(path, sizeof path, "%s/save-%s", root, key) : -1;
    if (n < 0 || (size_t)n >= sizeof path) return 'F';
    int dir = open(path, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    if (dir < 0) return 'F';
    uint64_t identity[17][2] = {{0}};
    wasm2blood_reset(m, len, g, wasm2blood_processor);
    int ok = save_live(dir, m, len, g, map, bits, identity);
    close(dir);
    if (!ok) return 'F';
    if (send(client, "H", 1, MSG_NOSIGNAL) != 1 ||
        send(client, identity, sizeof identity, MSG_NOSIGNAL) != sizeof identity) return 'F';
    struct pollfd p = {client, POLLIN, 0};
    char reply;
    if (poll(&p, 1, 60000) != 1 || recv(client, &reply, 1, 0) != 1 || reply != 'D') return 'T';
    return 'K';
}

// Every task is at rest: what is in memory is the whole machine.
int32_t wasm2blood_snapshot(uint8_t *m, size_t len, void *g, int32_t result, int64_t blocker, int64_t map, int64_t bits) {
    char key[17];
    int client = wasm2blood_checkpoint_take(key);
    if (client >= 0) {
        char answer = capture(client, key, m, len, g, result, map ? m + map : NULL, (uint64_t)bits);
        send(client, &answer, 1, MSG_NOSIGNAL);
        wasm2blood_checkpoint_done();
        return answer == 'K' ? 0 : -16;
    }
    const char *path = getenv("LINUX_SAVE");
    if (!path || !asked) return -16;
    if (result) { fprintf(stderr, "snapshot: a task did not come to rest: %.64s (%d)\n", (const char *)m + blocker, result); exit(5); }
    wasm2blood_reset(m, len, g, wasm2blood_processor); // Instead of in every machine that goes on from here.
    char next[4096];
    int f = new_file(path, next, sizeof next);
    uint64_t at = put_memory(f, m, len, g, map ? m + map : NULL, (uint64_t)bits);
    if (!at) fail("write");
    uint64_t code = put_code(f, at);
    finish(f, next, path);
    say("", at + code, code);
    try(path, fixed() ? FREEZE : TRANSLATE);
}

#if defined(__linux__)
// The snapshot in `f` with this machine's translated code, as a new file, which is not what this machine has mapped.
static int with_new_code(int f, const char *path, char *next, size_t size) {
    head *h = &file.h;
    int to = new_file(path, next, size);
    static uint8_t part[PART]; // With larger parts, more of the file would be there for each page that is needed.
    for (uint64_t at = 0; at < h->translated;) {
        ssize_t n = pread(f, part, h->translated - at < sizeof part ? h->translated - at : sizeof part, (off_t)at);
        if (n <= 0) fail("read");
        for (ssize_t i = 0; i < n; i++) if (part[i]) { put(to, part, (size_t)n, at); break; } // Holes stay holes.
        at += (uint64_t)n;
    }
    if (!wasm2blood_guest_save(to, h->translated)) fail("the translated code");
    return to;
}
#endif

#if defined(__linux__)
static void *memory_for(size_t size) {
    void *p = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
    if (p == MAP_FAILED) fail("memory");
    return p;
}

// Notes the pages that were written since they were mapped, but for those of earlier phases. Those with fewer than `gap` between
// them count as one part.
static int note(head *h, int phase, uint64_t entry[4096], uint32_t gap) {
    int pages = open("/proc/self/pagemap", O_RDONLY | O_CLOEXEC);
    uint64_t first = phase ? h->until[phase - 1] : 0, end = first, at_of[PHASES] = {0};
    for (int p = 1; p < phase; p++) at_of[p] = h->until[p - 1];
    h->until[phase] = first;
    for (uint32_t a = 0; pages >= 0 && a < sizeof area / sizeof *area; a++)
        for (uint64_t i = 0, n = area[a].size / PAGE; i < n; i += 4096) {
            ssize_t got = pread(pages, entry, 4096 * sizeof *entry, (off_t)(((uint64_t)area[a].at / PAGE + i) * 8));
            for (uint64_t k = 0; got > 0 && k < (uint64_t)got / 8 && i + k < n; k++) {
                if (!(entry[k] >> 62) || entry[k] >> 61 & 1) continue; // Not there, or still the file's.
                uint32_t at = a * AREA + (uint32_t)(i + k);
                int known = 0;
                for (int p = 0; p < phase; p++) {
                    uint64_t *in = &at_of[p];
                    while (*in < h->until[p] && at >= h->span[*in].page + h->span[*in].pages) ++*in;
                    if (*in < h->until[p] && at >= h->span[*in].page) known = 1;
                }
                if (known || madvise(area[a].at + (i + k) * PAGE, PAGE, MADV_POPULATE_WRITE)) continue; // Or must not be written any more.
                span *last = end > first ? &h->span[end - 1] : NULL;
                if (last && last->page / AREA == a && at - (last->page + last->pages) < gap) last->pages = at + 1 - last->page;
                else if (end == SPANS) { close(pages); return 0; }
                else h->span[end++] = (span){at, 1};
            }
        }
    if (pages >= 0) close(pages);
    h->until[phase] = end;
    return 1;
}

static struct { head *h; uint64_t *entry; } noted; // Not in this program's own data, which is noted as well.
static void note_phase(int phase) {
    if (!noted.h) { noted.h = memory_for(sizeof *noted.h); noted.entry = memory_for(4096 * sizeof *noted.entry); }
    for (uint32_t gap = 1; gap < AREA && !note(noted.h, phase, noted.entry, gap); gap *= 2) {}
}

// Gets the pages at once that are known to be needed. Where the system cannot do this, they
// come one by one.
static void populate(const head *h, uint64_t from, uint64_t to) {
    enum { AT_ONCE = 128, MYSELF = -10000 };
    int one_by_one = 0;
    struct iovec part[AT_ONCE];
    for (uint64_t i = from; i < to;) {
        int n = 0;
        ssize_t all = 0;
        for (; i < to && n < AT_ONCE; i++) {
            uint32_t in = h->span[i].page / AREA;
            uint64_t at = (uint64_t)(h->span[i].page % AREA) * PAGE, size = (uint64_t)h->span[i].pages * PAGE;
            if (at + size <= area[in].size) { part[n++] = (struct iovec){area[in].at + at, size}; all += (ssize_t)size; }
        }
        if (!one_by_one && syscall(SYS_process_madvise, MYSELF, part, (size_t)n, MADV_POPULATE_WRITE, 0) == all) continue;
        one_by_one = 1; // Older systems.
        for (int k = 0; k < n; k++) if (madvise(part[k].iov_base, part[k].iov_len, MADV_POPULATE_WRITE)) return;
    }
}
#endif

// Whether the machine wants to know what its programs do.
int wasm2blood_watching;
static int phase, answer; // `answer`: 1 if a program writes one, 2 if some of it is out.
#if defined(__linux__)
static const head *known; // The snapshot, if it says which pages this one will write.
#endif
static void reached(int to) {
#if defined(__linux__)
    if (known && to > phase) { populate(known, known->until[phase], known->until[to]); phase = to; }
    else while (phase < to) note_phase(phase++);
#endif
    wasm2blood_watching = phase < LAST;
}
void wasm2blood_output(void) { if (answer == 1) answer = 2; } // Before that, there is only the echo of the input.
void wasm2blood_called(uint64_t call) {
    enum { WRITE = 64, WRITEV = 66, REBOOT = 142, CLONE = 220, CLONE3 = 435 };
    if (call == CLONE || call == CLONE3) reached(PROGRAM);
    else if (call == REBOOT) reached(LAST);
    else if (answer == 2) reached(ANSWERED); // Not sooner: the rest of the answer would have to wait.
    else if (call == WRITE || call == WRITEV) answer = 1;
}

// Puts what this machine has learned into the snapshot that it came from.
void wasm2blood_learn(void) {
#if defined(__linux__)
    int which = wasm2blood_learning();
    if (which == FREEZE) return;
    head *h = &file.h;
    if (which == NOTE) {
        note_phase(phase);
        while (++phase < PHASES) noted.h->until[phase] = noted.h->until[phase - 1];
    }
    const char *path = getenv("LINUX_SNAPSHOT");
    int f = open(path, O_RDWR | O_CLOEXEC);
    if (f < 0 || pread(f, file.bytes, HEAD, 0) != HEAD) fail("the new snapshot");
    if (which == TRANSLATE) {
        char next[4096];
        int again = h->translated && wasm2blood_processor; // If no program ran, because all of them slept on, the code there stays.
        if (again) f = with_new_code(f, path, next, sizeof next);
        put(f, file.bytes, HEAD, 0);
        off_t end = lseek(f, 0, SEEK_END);
        if (close(f) || (again && rename(next, path))) fail(path);
        if (again) fprintf(stderr, "snapshot: a start needs %.1f MB of translated code\n", (double)((uint64_t)end - h->translated) / 1e6);
        try(path, NOTE);
    }
    memcpy(h->until, noted.h->until, sizeof h->until);
    memcpy(h->span, noted.h->span, sizeof h->span);
    put(f, file.bytes, HEAD, 0);
    if (close(f)) fail(path);
    double mb[PHASES] = {0};
    for (uint64_t i = 0, p = 0; i < h->until[LAST]; i++) { while (i >= h->until[p]) p++; mb[p] += h->span[i].pages * (PAGE / 1e6); }
    fprintf(stderr, "snapshot: a start writes %.1f MB until it has answered, %.1f until it starts a program, %.1f until it switches off and %.1f then, in %llu parts\n",
            mb[START], mb[ANSWERED], mb[PROGRAM], mb[LAST], (unsigned long long)h->until[LAST]);
#endif
    exit(0);
}

#if defined(__linux__)
// The memory of a machine that boots. Blood asks calloc for it, which puts 16 bytes of its own in front of what it returns.
// Then a page of the guest lies on two of the host, and none can be guarded. So this one comes from mmap. It never grows.
void *__real_calloc(size_t count, size_t size);
void __real_free(void *p);
void *__real__dl_early_allocate(size_t size);
static void *memory;
static int memory_is_next;
void *__wrap_calloc(size_t count, size_t size) {
    if (!memory_is_next || count * size < 64 << 20) return __real_calloc(count, size);
    memory_is_next = 0;
    // It begins where a large page can. So the large pages hold the same parts of the guest's memory in every machine, and where the
    // guest's memory is full, so are they.
    const size_t large = 2 << 20;
    void *p = mmap(NULL, count * size + large, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON | MAP_NORESERVE, -1, 0);
    if (p == MAP_FAILED) return NULL;
    memory = (void *)(((uintptr_t)p + large - 1) & -(uintptr_t)large);
    // A machine that boots writes to thousands of pages. With large ones it takes a tenth more memory, and a sixth less time.
    const char *small = getenv("LINUX_SMALL");
    if (!small || !*small) madvise(memory, count * size, MADV_HUGEPAGE);
    wasm2blood_stamp("ram");
    return memory;
}
void __wrap_free(void *p) {
    if (!p || p != memory) __real_free(p);
}

// The C library gets the memory for thread-local variables from the end of the heap, which is at another place in every process.
// The stacks in a snapshot refer to them.
void *__wrap__dl_early_allocate(size_t size) {
    static char locals[16384] __attribute__((aligned(4096)));
    return size <= sizeof locals ? locals : __real__dl_early_allocate(size);
}

// Before main, the C library finds out where this program lies and where shared libraries would be. Nothing here loads any.
const char *__wrap__dl_get_origin(void) { return (const char *)-1; }
void __wrap__dl_init_paths(const char *path, const char *source, const char *first, const char *mask) {}
#endif

// Clears a part of the kernel's memory. When it boots, whole large pages go back to the system instead, which has them ready as 0 if
// they are ever needed.
void wasm2blood_clear(uint8_t *m, size_t len, int64_t at, int64_t size) {
    uint8_t *from = m + at, *to = from + size;
#if defined(__linux__)
    const uintptr_t large = 2 << 20;
    uint8_t *a = (uint8_t *)(((uintptr_t)from + large - 1) & -large), *b = (uint8_t *)((uintptr_t)to & -large);
    if (m == memory && a < b && !madvise(a, (size_t)(b - a), MADV_DONTNEED)) {
        memset(from, 0, (size_t)(a - from));
        from = b;
    }
#endif
    memset(from, 0, (size_t)(to - from));
}

// The code that machines have translated which boot. `code_path`: where this one has to leave its own.
typedef struct { char magic[16]; uint8_t build[24]; } code_head;
static const char CODE[16] = "linux code 1";
static const char *code_path, *boot_path;
static void take_code(void) {
    const char *path = getenv("LINUX_CODE");
    int at_boot = !path;
    if (at_boot) path = getenv("LINUX_BOOT_CODE");
    if (!path || !*path) return;
    code_head h;
    int f = open(path, O_RDONLY | O_CLOEXEC | (at_boot ? O_NOFOLLOW | O_NONBLOCK : 0));
    if (at_boot) {
        if (f < 0 && errno != ENOENT) return;
        struct stat s;
        if (f >= 0 && (fstat(f, &s) || !S_ISREG(s.st_mode) || s.st_uid != geteuid() || (s.st_mode & 077))) {
            close(f);
            return;
        }
    }
    if (f >= 0 && pread(f, &h, sizeof h, 0) == sizeof h && !memcmp(h.magic, CODE, sizeof CODE) && !memcmp(h.build, build(), sizeof h.build)) {
        wasm2blood_guest_load(f, PART);
        return;
    }
    if (f >= 0) close(f);
    if (at_boot) boot_path = path;
    else code_path = path;
}

static void leave_code(const char *path) {
    if (!path) return;
    char next[4096];
    int n = snprintf(next, sizeof next, "%s.XXXXXX", path);
    if (n < 0 || (size_t)n >= sizeof next) return;
    int f = mkstemp(next);
    if (f < 0) {
        if (path != boot_path) fprintf(stderr, "translated code: %s: %s\n", next, strerror(errno));
        return;
    }
    if (fcntl(f, F_SETFD, FD_CLOEXEC)) { close(f); unlink(next); return; }
    code_head h;
    memcpy(h.magic, CODE, sizeof CODE);
    memcpy(h.build, build(), sizeof h.build);
    int done = wasm2blood_guest_save(f, PART) && pwrite(f, &h, sizeof h, 0) == sizeof h;
    if (close(f) || !done || rename(next, path)) unlink(next); // Or nothing was translated.
}

void wasm2blood_leave_code(void) { leave_code(code_path); }

void wasm2blood_boot_code(void) {
    leave_code(boot_path);
    boot_path = NULL;
}

static _Noreturn void go_on(void) {
    wasm2blood_resume(cold.m, cold.len, globals);
    fprintf(stderr, "the kernel returned\n");
    abort();
}

void wasm2blood_restore(void) {
    const char *path = getenv("LINUX_SNAPSHOT");
    const char *live = getenv("LINUX_LIVE_FD");
    if (live && (path || getenv("LINUX_SAVE") || getenv("LINUX_DISKS") || !getenv("LINUX_LIVE") ||
                 (*live != '3' && *live != '4') || live[1])) { fprintf(stderr, "snapshot: invalid live configuration\n"); exit(5); }
#if defined(__linux__)
    memory_is_next = !path && !live;
#endif
    wasm2blood_disks(path || getenv("LINUX_SAVE"));
    if (live) path = "container snapshot";
    if (!path) { take_code(); wasm2blood_stamp("code"); return; }
    int f = live ? *live - '0' : open(path, O_RDONLY | O_CLOEXEC);
    struct stat s;
    if (f < 0 || fstat(f, &s)) fail(path);
    const head *h = s.st_size < HEAD ? NULL : mmap(NULL, HEAD, PROT_READ, MAP_PRIVATE, f, 0);
    if (h == MAP_FAILED) fail(path);
    if (!h || (live ? memcmp(h->magic, live_magic, sizeof live_magic) || h->stacks || !S_ISREG(s.st_mode) ||
               s.st_uid != geteuid() || (s.st_mode & 077) || (fcntl(f, F_GETFL) & O_ACCMODE) != O_RDONLY
             : strncmp(h->magic, "blood-linux 8", sizeof h->magic)) || h->runs > RUNS || h->stacks > STACKS) {
        fprintf(stderr, "snapshot: %s is not one\n", path);
        exit(5);
    }
    if (strncmp(h->id, KERNEL_ID, sizeof h->id) || memcmp(h->build, build(), sizeof h->build)) { fprintf(stderr, "snapshot: %s belongs to another build\n", path); exit(5); }
    uint64_t disks[16][2];
    if (live) wasm2blood_live_disks(disks, NULL);
    else wasm2blood_disks_known(disks);
    if (memcmp(h->disks, disks, sizeof disks)) { fprintf(stderr, "snapshot: %s was made with other disks, or they have changed\n", path); exit(5); }
    if (!wasm2blood_net_again(h->network)) { fprintf(stderr, "snapshot: %s was made with%s a network and with%s AF_VSOCK\n", path, h->network[0] & 1 ? "" : "out", h->network[0] & 2 ? "" : "out"); exit(5); }
    wasm2blood_stamp("head");
    uint8_t *m = mmap((void *)MEMORY, h->length, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON | MAP_NORESERVE, -1, 0);
    if (m == MAP_FAILED) fail("memory");
    if (h->stacks) {
        void *at = wasm2blood_stacks_at();
        uint8_t *stacks = mmap(at, h->stacks_size, PROT_READ | PROT_WRITE, MAP_PRIVATE, f, (off_t)h->stacks_from);
        if (m != (uint8_t *)MEMORY || stacks != at || !fixed()) { fprintf(stderr, "snapshot: its addresses are not free\n"); exit(5); }
        area[6].at = stacks;
        area[6].size = h->stacks_size;
    }
    int maps = sysconf(_SC_PAGESIZE) <= PART;
    for (uint64_t i = 0; i < h->runs; i++) {
        run r = h->run[i];
        if (r.at > h->length || r.size > h->length - r.at || r.from > (uint64_t)s.st_size || r.size > (uint64_t)s.st_size - r.from || r.at % PART || r.from % PART) { fprintf(stderr, "snapshot: %s is damaged\n", path); exit(5); }
        if (maps) { if (mmap(m + r.at, r.size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_FIXED, f, (off_t)r.from) == MAP_FAILED) fail("map"); }
        else for (uint64_t done = 0; done < r.size;) {
            ssize_t n = pread(f, m + r.at + done, r.size - done, (off_t)(r.from + done));
            if (n <= 0) fail("read");
            done += (uint64_t)n;
        }
    }
    wasm2blood_stamp("ram");
    area[0].at = m;
    area[0].size = h->length;
    int translated = h->translated && wasm2blood_learning() != TRANSLATE;
#if defined(__linux__)
    const char *hot = getenv("LINUX_HOT");
    int same = sysconf(_SC_PAGESIZE) == PAGE, valid = h->until[LAST] <= SPANS;
    for (int p = START; p < LAST; p++) valid = valid && h->until[p] <= h->until[p + 1];
    if (same && valid && h->until[LAST] && !(hot && *hot == '0')) known = h;
    area[1].at = (uint8_t *)__executable_start;
    area[1].size = (uint64_t)(_end - __executable_start);
    if (translated) {
        void *at[4];
        uint64_t size[4];
        wasm2blood_guest_memory(at, size);
        for (int i = 0; i < 4; i++) { area[2 + i].at = at[i]; area[2 + i].size = at[i] ? size[i] : 0; }
    }
#endif
    wasm2blood_stamp("cpu");
    if (translated) wasm2blood_guest_load(f, h->translated);
    else close(f);
#if defined(__linux__)
    wasm2blood_stamp("code");
    if (known) populate(h, 0, h->until[START]);
    wasm2blood_stamp("private");
    wasm2blood_watching = known || (same && wasm2blood_learning() == NOTE);
#endif
    if (translated) wasm2blood_guest_begin(m);
    wasm2blood_start = now() - h->clock;
    wasm2blood_stamp("mapped");
    memcpy(globals, h->globals, sizeof globals);
    if (h->stacks) {
        static int64_t stack[STACKS][3];
        memcpy(stack, h->stack, h->stacks * sizeof *stack);
        wasm2blood_stacks_go(stack, (int)h->stacks, h->stacks_size);
    }
    cold.m = m; cold.len = h->length;
    wasm2blood_run(go_on);
}
