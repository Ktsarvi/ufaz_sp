#include <errno.h>
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/times.h>
#include <sys/wait.h>

static void run_listing(const char *folder) {
    int sink = open("/dev/null", O_WRONLY);
    if (sink < 0) {
        perror("Cannot open /dev/null");
        _exit(1);
    }

    // Redirect only stdout so ls can still report errors.
    if (dup2(sink, STDOUT_FILENO) < 0) {
        perror("Cannot redirect the listing");
        _exit(1);
    }
    if (sink != STDOUT_FILENO) {
        close(sink);
    }

    execlp("ls", "ls", "-R", "--", folder, (char *)NULL);
    perror("Cannot run ls");
    _exit(127);
}

int main(int arg_count, char *args[]) {
    if (arg_count != 2) {
        fprintf(stderr, "Usage: %s <directory>\n", args[0]);
        return 1;
    }

    struct tms before;
    if (times(&before) == (clock_t)-1) {
        perror("Cannot read the starting CPU time");
        return 1;
    }

    pid_t listing_pid = fork();
    if (listing_pid < 0) {
        perror("Cannot start the listing process");
        return 1;
    }
    if (listing_pid == 0) {
        run_listing(args[1]);
    }

    int child_status;
    pid_t finished_pid;
    do {
        finished_pid = waitpid(listing_pid, &child_status, 0);
    } while (finished_pid < 0 && errno == EINTR);

    if (finished_pid < 0) {
        perror("Cannot wait for ls");
        return 1;
    }

    // The child's CPU time is counted after waitpid collects it.
    struct tms after;
    if (times(&after) == (clock_t)-1) {
        perror("Cannot read the final CPU time");
        return 1;
    }

    long clock_rate = sysconf(_SC_CLK_TCK);
    if (clock_rate <= 0) {
        fputs("Cannot determine the clock tick rate\n", stderr);
        return 1;
    }

    double child_ticks = (after.tms_cutime - before.tms_cutime) +
                         (after.tms_cstime - before.tms_cstime);
    printf("Listing used %.6f CPU seconds\n", child_ticks / clock_rate);
    return WIFEXITED(child_status) ? WEXITSTATUS(child_status) : 1;
}
