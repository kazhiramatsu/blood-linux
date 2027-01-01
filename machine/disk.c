// Disks. LINUX_DISKS names files of the host, with `:` between them. The guest has them as /dev/wda, /dev/wdb and so on. It can
// only read one with `,ro` behind its name, or one that the host does not let this program write.
//
// The kernel gets the answer to a request at once: with one processor, nothing else could run in the meantime but another task of
// the same machine, and the host has most of what is read in memory.
#if defined(__linux__)
#define _GNU_SOURCE // fallocate
#endif
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/uio.h>
#include <unistd.h>

enum { DISKS = 16, SECTOR = 512, PARTS = 256 };
enum { READ, WRITE, FLUSH, DISCARD, ZEROES };
enum { READ_ONLY = 1, FLUSHES = 2, DISCARDS = 4, WRITES_ZEROES = 8 };
enum { IO = -5, NO_DEVICE = -19, NO_SPACE = -28, NOT_WRITABLE = -30, NOT_SUPPORTED = -95 }; // Linux's, not the host's.

// As the kernel has it in its memory: the parts follow.
typedef struct { uint32_t disk, op; uint64_t sector, bytes; uint32_t parts; int32_t status; } request;
typedef struct { uint64_t at, size; } part;

static struct { int file, writes; uint64_t size, changed; const char *name; } disk[DISKS];
static int disks;

int wasm2blood_timing(void);
uint64_t wasm2blood_now(void);
void wasm2blood_event(const char *what, uint64_t since, uint64_t wanted, const uint8_t *text, size_t size);

static _Noreturn void fail(const char *name, const char *why) { fprintf(stderr, "disk: %s: %s\n", name, why); exit(6); }

/// Opens the disks. `kept`: this machine goes on from a snapshot, or will be one.
void wasm2blood_disks(int kept) {
    // Containers pass the open, locked files themselves. Never reopen a
    // volume by name between validation and the first guest request.
    const char *fds = getenv("LINUX_DISK_FDS");
    int inherited = fds && *fds;
    const char *names = inherited ? fds : getenv("LINUX_DISKS");
    if (!names || !*names) return;
    char *list = strdup(names);
    for (char *name = list, *next; name; name = next) {
        if ((next = strchr(name, ':'))) *next++ = 0;
        if (disks == DISKS) fail(name, "there can be 16 disks");
        int f = -1, writes;
        if (inherited) {
            char *end;
            long fd = strtol(name, &end, 10);
            if (*end || fd < 3 || fd > INT_MAX) fail(name, "invalid inherited disk");
            f = (int)fd;
            int mode = fcntl(f, F_GETFL);
            if (mode < 0 || fcntl(f, F_SETFD, FD_CLOEXEC)) fail(name, strerror(errno));
            writes = (mode & O_ACCMODE) == O_RDWR;
            if ((!writes && (mode & O_ACCMODE) != O_RDONLY) || (mode & O_APPEND)) fail(name, "invalid disk access mode");
        } else {
            size_t length = strlen(name);
            writes = !(length > 3 && !strcmp(name + length - 3, ",ro"));
            if (!writes) name[length - 3] = 0;
            else f = open(name, O_RDWR | O_CLOEXEC);
            if (writes && f < 0 && (errno == EACCES || errno == EPERM || errno == EROFS)) writes = 0;
            if (!writes) f = open(name, O_RDONLY | O_CLOEXEC);
        }
        struct stat s;
        if (f < 0 || fstat(f, &s)) fail(name, strerror(errno));
        if (inherited && !S_ISREG(s.st_mode)) fail(name, "expected a regular disk file");
        // What a machine knows of a file system would be wrong as soon as another one has written to it.
        if (writes && kept) fail(name, "a snapshot can only have disks that nobody writes: add \",ro\"");
        if (flock(f, (writes ? LOCK_EX : LOCK_SH) | LOCK_NB)) {
            if (errno == EWOULDBLOCK) fail(name, writes ? "another machine uses it" : "another machine writes to it");
            if (inherited) fail(name, strerror(errno));
        }
        off_t end = lseek(f, 0, SEEK_END); // Of a device as well.
        if (end < SECTOR) fail(name, "it is not as long as one sector");
#if defined(__APPLE__)
        uint64_t changed = (uint64_t)s.st_mtimespec.tv_sec * 1000000000u + (uint64_t)s.st_mtimespec.tv_nsec;
#else
        uint64_t changed = (uint64_t)s.st_mtim.tv_sec * 1000000000u + (uint64_t)s.st_mtim.tv_nsec;
#endif
        disk[disks].file = f; disk[disks].writes = writes; disk[disks].size = (uint64_t)end & -(uint64_t)SECTOR;
        disk[disks].changed = changed; disk[disks++].name = name;
    }
}

/// What tells whether the disks are those that a snapshot was made with: the size of each, and when it was changed.
void wasm2blood_disks_known(uint64_t known[DISKS][2]) {
    for (int i = 0; i < DISKS; i++) { known[i][0] = i < disks ? disk[i].size : 0; known[i][1] = i < disks ? disk[i].changed : 0; }
}

// A managed restore supplies fresh private copies through inherited
// descriptors. Compare geometry and access modes on every restore.
// During capture, also identify the exact locked files to the harness.
int wasm2blood_live_disks(uint64_t known[DISKS][2], uint64_t identity[DISKS][2]) {
    memset(known, 0, DISKS * 2 * sizeof(uint64_t));
    for (int i = 0; i < disks; i++) {
        known[i][0] = disk[i].size;
        known[i][1] = disk[i].writes;
        if (identity) {
            struct stat s;
            if (fstat(disk[i].file, &s) || !S_ISREG(s.st_mode) || s.st_nlink != 1 ||
                (uint64_t)s.st_size != disk[i].size) return 0;
            identity[i][0] = (uint64_t)s.st_dev;
            identity[i][1] = (uint64_t)s.st_ino;
        }
    }
    return 1;
}

int32_t wasm2blood_disk_info(uint8_t *m, size_t len, uint32_t number, uint64_t info) {
    if (number >= (uint32_t)disks) return NO_DEVICE;
    uint32_t more[2] = {disk[number].writes ? FLUSHES : READ_ONLY, SECTOR};
#if defined(__linux__)
    if (disk[number].writes) more[0] |= DISCARDS | WRITES_ZEROES;
#endif
    if (info > len || len - info < 16) abort();
    memcpy(m + info, &disk[number].size, 8);
    memcpy(m + info + 8, more, 8);
    return 0;
}

static int32_t failed(uint32_t number) {
    if (errno == EOPNOTSUPP || errno == ENOSYS) return NOT_SUPPORTED;
    int32_t answer = errno == ENOSPC || errno == EDQUOT ? NO_SPACE : IO;
    fprintf(stderr, "disk: %s: %s\n", disk[number].name, strerror(errno));
    return answer;
}

// One part after the other. The system does not write to a page that has a guard (cpu.c), so such a page gets its bytes from here.
static int one_by_one(int f, int writes, uint64_t at, const struct iovec *parts, uint32_t n) {
    for (uint32_t i = 0; i < n; i++)
        for (uint64_t done = 0; done < parts[i].iov_len;) {
            uint8_t *p = (uint8_t *)parts[i].iov_base + done, some[4096];
            size_t left = parts[i].iov_len - done;
            ssize_t r = writes ? pwrite(f, p, left, (off_t)at) : pread(f, p, left, (off_t)at);
            if (r < 0 && errno == EFAULT && !writes) {
                r = pread(f, some, left < sizeof some ? left : sizeof some, (off_t)at);
                if (r > 0) memcpy(p, some, (size_t)r);
            }
            if (r < 0 && errno == EINTR) continue;
            if (!r) errno = EIO; // The file has become shorter.
            if (r <= 0) return 0;
            done += (uint64_t)r;
            at += (uint64_t)r;
        }
    return 1;
}

static int32_t transfer(uint8_t *m, size_t len, const request *q, const uint8_t *from) {
    struct iovec parts[PARTS];
    int f = disk[q->disk].file, writes = q->op == WRITE;
    uint64_t at = q->sector * SECTOR;
    for (uint32_t i = 0; i < q->parts;) {
        uint32_t n = 0;
        uint64_t size = 0;
        for (; i < q->parts && n < PARTS; i++, n++) {
            part p;
            memcpy(&p, from + i * sizeof p, sizeof p);
            if (p.at > len || p.size > len - p.at) abort();
            parts[n] = (struct iovec){m + p.at, p.size};
            size += p.size;
        }
        ssize_t r = writes ? pwritev(f, parts, (int)n, (off_t)at) : preadv(f, parts, (int)n, (off_t)at);
        if (r != (ssize_t)size && !one_by_one(f, writes, at, parts, n)) return failed(q->disk);
        at += size;
    }
    return 0;
}

static int32_t answer(uint8_t *m, size_t len, const request *q, const uint8_t *parts) {
    if (q->disk >= (uint32_t)disks) return NO_DEVICE;
    int f = disk[q->disk].file;
    uint64_t sectors = disk[q->disk].size / SECTOR;
    if (q->op != FLUSH && (q->sector > sectors || q->bytes > (sectors - q->sector) * SECTOR)) return IO;
    if (q->op != READ && q->op != FLUSH && !disk[q->disk].writes) return NOT_WRITABLE;
    switch (q->op) {
    case READ: case WRITE: return transfer(m, len, q, parts);
    case FLUSH:
#if defined(__APPLE__)
        return !fcntl(f, F_FULLFSYNC) || !fsync(f) ? 0 : failed(q->disk);
#else
        return !fdatasync(f) ? 0 : failed(q->disk);
#endif
#if defined(__linux__)
    case DISCARD: case ZEROES: // A hole reads as zeros.
        return !fallocate(f, FALLOC_FL_PUNCH_HOLE | FALLOC_FL_KEEP_SIZE, (off_t)(q->sector * SECTOR), (off_t)q->bytes) ? 0 : failed(q->disk);
#endif
    default: return NOT_SUPPORTED;
    }
}

/// Does what the kernel asks for at `at`. 0, or what went wrong.
int32_t wasm2blood_disk_request(uint8_t *m, size_t len, uint64_t at) {
    request q;
    if (at > len || len - at < sizeof q) abort();
    memcpy(&q, m + at, sizeof q);
    if (q.parts > (len - at - sizeof q) / sizeof(part)) abort();
    uint64_t since = wasm2blood_timing() ? wasm2blood_now() : 0;
    int32_t result = answer(m, len, &q, m + at + sizeof q);
    if (since) {
        static const char *const names[] = {"read", "write", "flush", "discard", "zeroes"};
        char text[41];
        int size = snprintf(text, sizeof text, "%c %s %llu at %llu: %d", (char)('a' + q.disk), q.op <= ZEROES ? names[q.op] : "?", (unsigned long long)q.bytes, (unsigned long long)q.sector, result);
        wasm2blood_event("disk", since, 0, (const uint8_t *)text, size < 40 ? (size_t)size : 40);
    }
    return result;
}
