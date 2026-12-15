#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>

static void close_pipe(int fds[2]) {
    close(fds[0]);
    close(fds[1]);
}

static void close_pipes(int first[2], int second[2]) {
    close_pipe(first);
    close_pipe(second);
}

static int redirect_fds(int in_fd, int out_fd) {
    if (in_fd != STDIN_FILENO && dup2(in_fd, STDIN_FILENO) < 0) {
        perror("Error redirecting stdin");
        return -1;
    }
    if (out_fd != STDOUT_FILENO && dup2(out_fd, STDOUT_FILENO) < 0) {
        perror("Error redirecting stdout");
        return -1;
    }
    return 0;
}

static void wait_child_any(pid_t child_pid) {
    pid_t finished_pid;
    do {
        finished_pid = waitpid(child_pid, NULL, 0);
    } while (finished_pid < 0 && errno == EINTR);
}

static char *build_user_pattern(int arg_count, char *args[]) {
    const char *name = (arg_count == 2) ? args[1] : getenv("USER");
    if (name == NULL || name[0] == '\0') {
        fputs("Missing username: set USER or pass a name argument\n", stderr);
        return NULL;
    }

    size_t pattern_size = strlen(name) + sizeof "^";
    char *pattern = malloc(pattern_size);
    if (pattern == NULL) {
        perror("Error allocating pattern");
        return NULL;
    }

    // Match the username at the start of the line.
    snprintf(pattern, pattern_size, "^%s", name);
    return pattern;
}

int main(int arg_count, char *args[]) {
    if (arg_count > 2) {
        fprintf(stderr, "Usage: %s [name]\n", args[0]);
        return 1;
    }

    char *pattern = build_user_pattern(arg_count, args);
    if (pattern == NULL) {
        return 1;
    }

    // first: ps -> grep; second: grep -> wc.
    int first[2], second[2];
    if (pipe(first) < 0) {
        perror("Error creating ps-to-grep pipe");
        free(pattern);
        return 1;
    }
    if (pipe(second) < 0) {
        perror("Error creating grep-to-wc pipe");
        close_pipe(first);
        free(pattern);
        return 1;
    }

    pid_t ps_pid = fork();
    if (ps_pid < 0) {
        perror("Error forking ps");
        close_pipes(first, second);
        free(pattern);
        return 1;
    }
    if (ps_pid == 0) {
        if (redirect_fds(STDIN_FILENO, first[1]) < 0) {
            _exit(1);
        }
        close_pipes(first, second);
        execlp("ps", "ps", "eaux", (char *)NULL);
        perror("Error executing ps");
        _exit(127);
    }

    pid_t grep_pid = fork();
    if (grep_pid < 0) {
        perror("Error forking grep");
        close_pipes(first, second);
        free(pattern);
        wait_child_any(ps_pid);
        return 1;
    }
    if (grep_pid == 0) {
        if (redirect_fds(first[0], second[1]) < 0) {
            _exit(1);
        }
        close_pipes(first, second);
        execlp("grep", "grep", pattern, (char *)NULL);
        perror("Error executing grep");
        _exit(127);
    }

    free(pattern);

    // Replace the parent with wc -l so only two children are needed.
    int dup_ok = (redirect_fds(second[0], STDOUT_FILENO) == 0);
    close_pipes(first, second);

    if (dup_ok) {
        execlp("wc", "wc", "-l", (char *)NULL);
        perror("Error executing wc");
    }

    close(STDIN_FILENO);
    wait_child_any(ps_pid);
    wait_child_any(grep_pid);
    return 1;
}
