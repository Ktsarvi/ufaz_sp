#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

#define BUFFER_SIZE 4096

static int write_all(int fd, const char *buf, size_t len) {
    size_t offset = 0;

    while (offset < len) {
        ssize_t written = write(fd, buf + offset, len - offset);
        if (written < 0) {
            if (errno == EINTR) {
                continue;
            }
            perror("Error writing to destination");
            return 1;
        }
        offset += (size_t)written;
    }

    return 0;
}

static int copy_fd(int src_fd, int dst_fd) {
    char buffer[BUFFER_SIZE];

    for (;;) {
        ssize_t count = read(src_fd, buffer, sizeof buffer);
        if (count == 0) {
            return 0;
        }
        if (count < 0) {
            if (errno == EINTR) {
                continue;
            }
            perror("Error reading from source");
            return 1;
        }
        if (write_all(dst_fd, buffer, (size_t)count) != 0) {
            return 1;
        }
    }
}

static int parse_positive_int(const char *arg, int *out) {
    char *end;

    // Clear errno so ERANGE can only come from this strtol() call.
    errno = 0;
    long val = strtol(arg, &end, 10);
    if (end == arg || *end != '\0' || errno == ERANGE || val < 1 || val > INT_MAX) {
        fputs("n must be a positive integer\n", stderr);
        return -1;
    }

    *out = (int)val;
    return 0;
}

static int wait_all_children(int count) {
    int status_err = 0;

    for (int i = 0; i < count; i++) {
        int child_status;
        pid_t finished_pid;

        do {
            finished_pid = wait(&child_status);
        } while (finished_pid < 0 && errno == EINTR);

        if (finished_pid < 0) {
            perror("Error waiting for child");
            return 1;
        }
        if (!WIFEXITED(child_status) || WEXITSTATUS(child_status) != 0) {
            status_err = 1;
        }
    }

    return status_err;
}

int main(int arg_count, char *args[]) {
    if (arg_count != 2) {
        fprintf(stderr, "Usage: %s n\n", args[0]);
        return 1;
    }

    int n;
    if (parse_positive_int(args[1], &n) < 0) {
        return 1;
    }

    int input = STDIN_FILENO;
    int started = 0;
    int setup_err = 0;

    // Only the parent continues the loop to create the next stage.
    for (; started < n - 1; started++) {
        int ends[2];
        if (pipe(ends) < 0) {
            perror("Error creating pipe");
            setup_err = 1;
            break;
        }

        pid_t child_pid = fork();
        if (child_pid < 0) {
            perror("Error forking child");
            close(ends[0]);
            close(ends[1]);
            setup_err = 1;
            break;
        }

        if (child_pid == 0) {
            close(ends[0]);
            if (input != STDIN_FILENO) {
                close(STDIN_FILENO);
            }
            int child_status = copy_fd(input, ends[1]);
            close(input);
            close(ends[1]);
            _exit(child_status);
        }

        // Keep only the read end needed by the next stage.
        if (input != STDIN_FILENO) {
            close(input);
        }
        close(ends[1]);
        input = ends[0];
    }

    if (input != STDIN_FILENO) {
        close(STDIN_FILENO);
    }

    int copy_err = (setup_err == 0) ? copy_fd(input, STDOUT_FILENO) : 1;
    close(input);

    // Drain the final pipe before waiting so upstream children do not block on write().
    int wait_err = wait_all_children(started);
    return (setup_err == 0 && copy_err == 0 && wait_err == 0) ? 0 : 1;
}
