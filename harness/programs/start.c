// start ROUNDS [NAME INPUT [VARIABLE=VALUE...] PROGRAM [ARGUMENT...] ---]...: starts programs by turns, again and again. It
// writes down for each start: the name, the ms until the program answered, the ms until it ended, and its peak memory in the
// units of `getrusage`. The answer is the first line that ends in "ready" or begins with "Linux ", or else the end.
//
// This is not a part of the harness itself because of its size and speed: a program begins with the peak memory of the one that
// started it, and with as little delay as that one allows.
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

extern char **environ;

typedef struct {
    char *name, *input, **words, **variables;
} Job;

static void stop(const char *why) {
    perror(why);
    exit(1);
}

static double now(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1e3 + t.tv_nsec / 1e6;
}

/// The environment with `count` more variables, which replace those of the same name.
static char **with(char **more, int count) {
    int all = 0;
    while (environ[all]) all++;
    char **made = malloc((all + count + 1) * sizeof *made);
    int n = 0;
    for (int i = 0; i < count; i++) made[n++] = more[i];
    for (int i = 0; i < all; i++) {
        size_t name = strcspn(environ[i], "=") + 1;
        int replaced = 0;
        for (int k = 0; k < count; k++) replaced |= strncmp(environ[i], more[k], name) == 0;
        if (!replaced) made[n++] = environ[i];
    }
    made[n] = NULL;
    return made;
}

/// Where a line that is an answer ends, or 0.
static int answers(const char *text, int size) {
    for (int from = 0; from < size;) {
        const char *newline = memchr(text + from, '\n', size - from);
        if (!newline) return 0;
        int end = newline - text, last = end;
        while (last > from && text[last - 1] == '\r') last--;
        if (last - from >= 5 && memcmp(text + last - 5, "ready", 5) == 0) return end + 1;
        if (last - from >= 6 && memcmp(text + from, "Linux ", 6) == 0) return end + 1;
        from = end + 1;
    }
    return 0;
}

static void start(const Job *job) {
    static char text[1 << 20];
    int in[2], out[2], size = 0, status;
    if (pipe(in) || pipe(out)) stop("pipe");
    for (int i = 0; i < 2; i++) {
        fcntl(in[i], F_SETFD, FD_CLOEXEC);
        fcntl(out[i], F_SETFD, FD_CLOEXEC);
    }
    posix_spawn_file_actions_t actions;
    posix_spawn_file_actions_init(&actions);
    posix_spawn_file_actions_adddup2(&actions, in[0], 0);
    posix_spawn_file_actions_adddup2(&actions, out[1], 1);
    pid_t child;
    double from = now(), answer = 0;
    int refused = posix_spawn(&child, job->words[0], &actions, NULL, job->words, job->variables);
    if (refused) {
        errno = refused;
        stop(job->words[0]);
    }
    close(in[0]);
    close(out[1]);
    int length = strlen(job->input);
    if (length && write(in[1], job->input, length) != length) stop("write");
    // This does not sleep until there is output but keeps asking for it. Otherwise the system may wake it on the processor on
    // which the program goes on running, and it sees some answers much too late.
    struct pollfd output = {.fd = out[0], .events = POLLIN};
    while (size < (int)sizeof text) {
        while (poll(&output, 1, 0) == 0)
            if (now() - from > 60000) stop("hangs");
        int more = read(out[0], text + size, sizeof text - size);
        if (more <= 0) break;
        double heard = now();
        size += more;
        if (!answer && answers(text, size)) answer = heard - from;
    }
    struct rusage used;
    if (wait4(child, &status, 0, &used) != child) stop("wait4");
    double end = now() - from;
    close(in[1]);
    close(out[0]);
    posix_spawn_file_actions_destroy(&actions);
    if (status || (length && !answer)) {
        fprintf(stderr, "%s: status %x, %s\n%.*s\n", job->name, status, answer ? "answered" : "no answer", size, text);
        exit(1);
    }
    printf("%s %.4f %.4f %ld\n", job->name, answer ? answer : end, end, used.ru_maxrss);
}

int main(int count, char **words) {
    if (count < 5) return 2;
    static Job jobs[64];
    int all = 0, rounds = atoi(words[1]);
    for (int at = 2; at < count && all < 64;) {
        Job *job = &jobs[all++];
        job->name = words[at++];
        job->input = words[at++];
        int first = at;
        while (at < count && strchr(words[at], '=')) at++;
        job->variables = with(words + first, at - first);
        job->words = words + at;
        while (at < count && strcmp(words[at], "---")) at++;
        if (at == count) return 2;
        words[at++] = NULL;
    }
    for (int i = 0; i < rounds; i++)
        for (int k = 0; k < all; k++) start(&jobs[k]);
}
