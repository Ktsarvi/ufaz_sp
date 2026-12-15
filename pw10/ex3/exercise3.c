#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static volatile sig_atomic_t received_signal;

static void remember_signal(int signal_number) {
    if (received_signal == 0) {
        received_signal = signal_number;
    }
}

static int prepare_signals(sigset_t *waiting_mask) {
    struct sigaction action = {0};
    action.sa_handler = remember_signal;
    sigfillset(&action.sa_mask);

    // Keep signals pending until the handlers and the PID line are ready.
    if (sigprocmask(SIG_BLOCK, &action.sa_mask, NULL) < 0) {
        perror("Cannot block signals during setup");
        return 1;
    }

    sigfillset(waiting_mask);
    int signal_number = 1;
    while (signal_number < NSIG) {
        if (signal_number != SIGKILL && signal_number != SIGSTOP &&
            sigaction(signal_number, &action, NULL) == 0) {
            sigdelset(waiting_mask, signal_number);
        }
        signal_number++;
    }
    return 0;
}

int main(void) {
    sigset_t waiting_mask;
    if (prepare_signals(&waiting_mask) != 0) {
        return 1;
    }
    if (printf("PID: %ld\n", (long)getpid()) < 0 || fflush(stdout) == EOF) {
        return 1;
    }

    // Temporarily unblock the handled signals while waiting for one.
    while (received_signal == 0) {
        sigsuspend(&waiting_mask);
    }

    const char *description = strsignal((int)received_signal);
    return puts(description != NULL ? description : "Unknown signal") == EOF ||
           fflush(stdout) == EOF;
}
