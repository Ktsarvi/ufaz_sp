#include <errno.h>
#include <stdio.h>
#include <string.h>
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

static int wait_child(pid_t child_pid) {
    int child_status;
    pid_t finished_pid;
    do {
        finished_pid = waitpid(child_pid, &child_status, 0);
    } while (finished_pid < 0 && errno == EINTR);

    if (finished_pid < 0) {
        perror("Error waiting for child");
        return 1;
    }
    return (WIFEXITED(child_status) && WEXITSTATUS(child_status) == 0) ? 0 : 1;
}

int main(int arg_count, char *args[]) {
    if (arg_count == 2 && strcmp(args[1], "--copy") == 0) {
        return copy_fd(STDIN_FILENO, STDOUT_FILENO);
    }
    if (arg_count != 1) {
        fprintf(stderr, "Usage: %s [--copy]\n", args[0]);
        return 1;
    }

    int ends[2];
    if (pipe(ends) < 0) {
        perror("Error creating pipe");
        return 1;
    }

    pid_t child_pid = fork();
    if (child_pid < 0) {
        perror("Error forking child");
        close(ends[0]);
        close(ends[1]);
        return 1;
    }
    if (child_pid == 0) {
        close(ends[1]);
        int status = copy_fd(ends[0], STDOUT_FILENO);
        close(ends[0]);
        _exit(status);
    }

    close(ends[0]);
    int copy_status = copy_fd(STDIN_FILENO, ends[1]);
    // Close the write end so the child sees EOF after draining the pipe.
    close(ends[1]);

    if (wait_child(child_pid) != 0 || copy_status != 0) {
        return 1;
    }
    return 0;
}
