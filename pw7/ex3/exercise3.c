#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static int open_input(const char *file_path) {
    int input_fd = open(file_path, O_RDONLY);
    if (input_fd < 0) {
        fprintf(stderr, "Cannot open '%s': %s\n", file_path, strerror(errno));
    }
    return input_fd;
}

static int copy_bytes(int input_fd) {
    char byte;
    while (1) {
        ssize_t bytes_read = read(input_fd, &byte, 1);
        if (bytes_read == 0) {
            return 0;
        }
        if (bytes_read < 0) {
            if (errno == EINTR) {
                continue;
            }
            perror("Cannot read the input file");
            return 1;
        }

        ssize_t bytes_written;
        do {
            bytes_written = write(STDOUT_FILENO, &byte, 1);
        } while (bytes_written < 0 && errno == EINTR);

        if (bytes_written != 1) {
            perror("Cannot write to standard output");
            return 1;
        }
    }
}

static int wait_for_reader(void) {
    int child_status;
    pid_t finished_pid;
    do {
        finished_pid = wait(&child_status);
    } while (finished_pid < 0 && errno == EINTR);

    if (finished_pid < 0) {
        perror("Cannot wait for the reader");
        return 1;
    }
    return !WIFEXITED(child_status) || WEXITSTATUS(child_status) != 0;
}

int main(int arg_count, char *args[]) {
    if (arg_count != 2) {
        fprintf(stderr, "Usage: %s <input-file>\n", args[0]);
        return 1;
    }

    const char *file_path = args[1];
    int separate_inputs = getenv("OPEN_AFTER_FORK") != NULL;
    int input_fd = -1;

    // Opening before fork gives the parent and child one shared file offset.
    if (!separate_inputs) {
        input_fd = open_input(file_path);
        if (input_fd < 0) {
            return 1;
        }
    }

    pid_t reader_pid = fork();
    if (reader_pid < 0) {
        perror("Cannot start the file reader");
        if (input_fd >= 0) {
            close(input_fd);
        }
        return 1;
    }

    if (separate_inputs) {
        input_fd = open_input(file_path);
    }

    int copy_failed = 1;
    if (input_fd >= 0) {
        copy_failed = copy_bytes(input_fd);
        close(input_fd);
    }
    if (reader_pid == 0) {
        return copy_failed;
    }

    // Wait for the child even if the parent's copy failed.
    int child_failed = wait_for_reader();
    return child_failed || copy_failed;
}
