#include <signal.h>
#include <stdio.h>
#include <unistd.h>

enum { INTERRUPT_LIMIT = 5 };

volatile sig_atomic_t counter = 0;

static void record_interrupt(int signal_number) {
    (void)signal_number;
    counter++;

    // Write directly because stdio is unsafe in a signal handler.
    char line[] = "Counter: 0\n";
    line[sizeof "Counter: " - 1] = '0' + counter;
    ssize_t written = write(STDOUT_FILENO, line, sizeof line - 1);
    if (written != (ssize_t)(sizeof line - 1)) {
        _exit(1);
    }
    if (counter == INTERRUPT_LIMIT) {
        _exit(0);
    }
}

int main(void) {
    struct sigaction action = {0};
    sigemptyset(&action.sa_mask);

    // Exercise 2 uses the default SIGQUIT action to generate a core dump.
    action.sa_handler = SIG_DFL;
    if (sigaction(SIGQUIT, &action, NULL) < 0) {
        perror("Cannot restore the SIGQUIT action");
        return 1;
    }

    action.sa_handler = record_interrupt;
    if (sigaction(SIGINT, &action, NULL) < 0) {
        perror("Cannot install the SIGINT handler");
        return 1;
    }

    if (printf("PID: %ld\n", (long)getpid()) < 0 || fflush(stdout) == EOF) {
        return 1;
    }

    while (1) {
        pause();
    }
}
