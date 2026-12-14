#include <errno.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/time.h>
#include <sys/wait.h>

static int show_time(const char *label, struct timeval *timestamp) {
    if (gettimeofday(timestamp, NULL) < 0) {
        perror("Cannot read the current time");
        return 1;
    }
    printf("%s: %ld.%06ld\n", label, (long)timestamp->tv_sec, (long)timestamp->tv_usec);
    return 0;
}

int main(int arg_count, char *args[]) {
    if (arg_count != 2) {
        fprintf(stderr, "Usage: %s <directory>\n", args[0]);
        return 1;
    }

    struct timeval started;
    if (show_time("Listing started at", &started) != 0) {
        return 1;
    }
    // Print the starting time before the child's listing can appear.
    fflush(stdout);

    pid_t listing_pid = fork();
    if (listing_pid < 0) {
        perror("Cannot start the listing process");
        return 1;
    }
    if (listing_pid == 0) {
        execlp("ls", "ls", "-l", "--", args[1], (char *)NULL);
        perror("Cannot run ls");
        _exit(127);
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

    struct timeval finished;
    if (show_time("Listing finished at", &finished) != 0) {
        return 1;
    }

    double elapsed = finished.tv_sec - started.tv_sec;
    elapsed += (finished.tv_usec - started.tv_usec) / 1000000.0;
    printf("Listing took %.6f seconds\n", elapsed);
    return WIFEXITED(child_status) ? WEXITSTATUS(child_status) : 1;
}
