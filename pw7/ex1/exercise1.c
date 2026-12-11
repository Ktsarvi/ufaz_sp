#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

static int child_report(void) {
    pid_t my_pid = getpid();
    printf("Child %ld has parent %ld\n", (long)my_pid, (long)getppid());

    // Use the last digit of the child's PID as its exit code.
    return (int)(my_pid % 10);
}

int main(void) {
    pid_t child_pid = fork();
    if (child_pid < 0) {
        perror("Cannot start the child");
        return 1;
    }
    if (child_pid == 0) {
        return child_report();
    }

    printf("Parent started child %ld\n", (long)child_pid);
    fflush(stdout);

    int child_status;
    pid_t finished_pid;
    // Retry the wait if a signal interrupts it.
    do {
        finished_pid = wait(&child_status);
    } while (finished_pid < 0 && errno == EINTR);

    if (finished_pid < 0) {
        perror("Cannot wait for the child");
        return 1;
    }
    if (!WIFEXITED(child_status)) {
        puts("Child ended without a normal exit");
        return 1;
    }

    printf("Child returned %d\n", WEXITSTATUS(child_status));
    return 0;
}
