// trace FUNCTIONS OUT PROGRAM [ARGUMENT...]: runs a program and writes down which of its functions run, in the order in which
// they first do. FUNCTIONS has the address of each as a hexadecimal number per line, in ascending order. Each of them begins with
// a breakpoint, which goes when it is reached. For Linux on ARM.
#include <elf.h>
#include <fcntl.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/ptrace.h>
#include <sys/uio.h>
#include <sys/wait.h>
#include <unistd.h>

static const uint32_t BREAK = 0xd4200000;

static void stop(const char *why) {
    perror(why);
    exit(1);
}

int main(int count, char **words) {
    if (count < 4) return 2;
    FILE *list = fopen(words[1], "r"), *out = fopen(words[2], "w");
    if (!list || !out) stop("trace");
    uint64_t *places = malloc(8 << 20), at; // 60,000 functions fit in well.
    size_t functions = 0;
    while (functions < 1 << 20 && fscanf(list, "%lx", &at) == 1) places[functions++] = at;
    uint32_t *code = malloc(4 * functions);

    pid_t child = fork();
    if (child == 0) {
        ptrace(PTRACE_TRACEME, 0, 0, 0);
        execv(words[3], words + 3);
        stop(words[3]);
    }
    int status;
    if (child < 0 || waitpid(child, &status, 0) != child) stop("trace"); // It stops before its first instruction.
    char path[64];
    snprintf(path, sizeof path, "/proc/%d/mem", child);
    int memory = open(path, O_RDWR);
    if (memory < 0) stop(path);
    for (size_t i = 0; i < functions; i++) {
        code[i] = BREAK;
        // A few symbols are only numbers, and nothing is there.
        if (pread(memory, &code[i], 4, places[i]) == 4 && pwrite(memory, &BREAK, 4, places[i]) != 4) stop("trace: a breakpoint");
    }
    while (!WIFEXITED(status) && !WIFSIGNALED(status)) {
        long pass = WSTOPSIG(status);
        if (pass == SIGTRAP) {
            uint64_t registers[34];
            struct iovec space = {registers, sizeof registers};
            ptrace(PTRACE_GETREGSET, child, NT_PRSTATUS, &space);
            pass = 0;
            size_t low = 0, high = functions;
            while (low < high) {
                size_t middle = (low + high) / 2;
                if (places[middle] < registers[32]) low = middle + 1; else high = middle;
            }
            if (low < functions && places[low] == registers[32]) {
                if (pwrite(memory, &code[low], 4, places[low]) != 4) stop("trace: a breakpoint");
                fprintf(out, "%lx\n", places[low]);
            }
        }
        ptrace(PTRACE_CONT, child, 0, pass);
        if (waitpid(child, &status, 0) != child) stop("trace");
    }
    return fclose(out) || status;
}
