#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/wait.h>

static int use_file(const char *path, int flags, int stream_fd) {
    int file_fd = open(path, flags, 0666);
    if (file_fd < 0) {
        fprintf(stderr, "Cannot open '%s': %s\n", path, strerror(errno));
        return -1;
    }

    int redirected = dup2(file_fd, stream_fd);
    if (redirected < 0) {
        perror("Cannot redirect the process stream");
    }
    if (file_fd != stream_fd) {
        close(file_fd);
    }
    return redirected;
}

static int exit_code(pid_t child_pid) {
    int child_status;
    pid_t finished_pid;
    do {
        finished_pid = waitpid(child_pid, &child_status, 0);
    } while (finished_pid < 0 && errno == EINTR);

    if (finished_pid < 0) {
        perror("Cannot wait for the command");
        return 2;
    }
    return WIFEXITED(child_status) ? WEXITSTATUS(child_status) : 2;
}

static int save_processes(void) {
    pid_t ps_pid = fork();
    if (ps_pid < 0) {
        perror("Cannot start the ps process");
        return 2;
    }
    if (ps_pid == 0) {
        if (use_file("foo", O_WRONLY | O_CREAT | O_TRUNC, STDOUT_FILENO) < 0) {
            _exit(2);
        }
        execlp("ps", "ps", "eaux", (char *)NULL);
        perror("Cannot run ps");
        _exit(127);
    }

    return exit_code(ps_pid);
}

static int look_for_user(const char *pattern) {
    pid_t grep_pid = fork();
    if (grep_pid < 0) {
        perror("Cannot start the grep process");
        return 2;
    }
    if (grep_pid == 0) {
        if (use_file("foo", O_RDONLY, STDIN_FILENO) < 0 ||
            use_file("/dev/null", O_WRONLY, STDOUT_FILENO) < 0) {
            _exit(2);
        }
        execlp("grep", "grep", pattern, (char *)NULL);
        perror("Cannot run grep");
        _exit(127);
    }

    return exit_code(grep_pid);
}

int main(int arg_count, char *args[]) {
    if (arg_count != 2) {
        fprintf(stderr, "Usage: %s <username>\n", args[0]);
        return 1;
    }

    // Finish writing the process list before grep opens it.
    int result = save_processes();
    if (result != 0) {
        return result;
    }

    const char *user = args[1];
    size_t pattern_size = strlen(user) + sizeof "^ ";
    char *pattern = malloc(pattern_size);
    if (pattern == NULL) {
        perror("Cannot allocate the search pattern");
        return 2;
    }

    // Match the username at the start of the row, followed by a space.
    snprintf(pattern, pattern_size, "^%s ", user);
    result = look_for_user(pattern);
    free(pattern);

    if (result == 0) {
        if (printf("Active processes found for %s\n", user) < 0 || fflush(stdout) == EOF) {
            perror("Cannot write the result");
            return 2;
        }
    }
    return result;
}
