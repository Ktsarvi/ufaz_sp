#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define BUFFER_SIZE 4096

int my_getchar(void) {
    // Keep the current block and its next unread position across calls
    static unsigned char input_buffer[BUFFER_SIZE];
    static size_t buffered_length = 0;
    static size_t next_index = 0;

    // Refill only after every byte from the previous read has been returned
    if (next_index == buffered_length) {
        ssize_t bytes_read = read(STDIN_FILENO, input_buffer, sizeof input_buffer);
        if (bytes_read <= 0) {
            return EOF;
        }
        buffered_length = (size_t)bytes_read;
        next_index = 0;
    }

    return input_buffer[next_index++];
}

int main(void) {
    // Input is buffered, and output is still written one byte at a time
    for (int value = my_getchar(); value != EOF; value = my_getchar()) {
        unsigned char output_byte = (unsigned char)value;
        write(STDOUT_FILENO, &output_byte, sizeof output_byte);
    }
    return EXIT_SUCCESS;
}
