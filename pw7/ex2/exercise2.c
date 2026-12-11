#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

static int read_count(const char *text) {
    char *end;
    errno = 0;
    long value = strtol(text, &end, 10);
    if (end == text || *end != '\0' || errno == ERANGE || value < 0 || value > INT_MAX) {
        return -1;
    }
    return (int)value;
}

static int report_children(int remaining) {
    int failed = 0;
    while (remaining > 0) {
        int child_status;
        pid_t finished_pid;
        do {
            finished_pid = wait(&child_status);
        } while (finished_pid < 0 && errno == EINTR);

        if (finished_pid < 0) {
            perror("Cannot wait for a child");
            return 1;
        }
        if (WIFEXITED(child_status)) {
            printf("Child %ld returned %d\n", (long)finished_pid, WEXITSTATUS(child_status));
        } else {
            printf("Child %ld ended without a normal exit\n", (long)finished_pid);
            failed = 1;
        }
        remaining--;
    }
    return failed;
}

int main(int arg_count, char *args[]) {
    if (arg_count != 2) {
        fprintf(stderr, "Usage: %s <child-count>\n", args[0]);
        return 1;
    }

    int requested = read_count(args[1]);
    if (requested < 0) {
        fputs("Enter a child count from 0 through INT_MAX\n", stderr);
        return 1;
    }

    int started = 0;
    while (started < requested) {
        pid_t child_pid = fork();
        if (child_pid < 0) {
            perror("Cannot start another child");
            break;
        }
        if (child_pid == 0) {
            _exit((int)(getpid() % 10));
        }
        started++;
    }

    // Collect every child that started, even if a later fork failed.
    int report_failed = report_children(started);
    return report_failed || started != requested;
}
