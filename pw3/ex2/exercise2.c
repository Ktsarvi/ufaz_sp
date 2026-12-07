#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

// Read one byte per call. A read that yields no byte maps to EOF
int my_getchar(void) {
    // Returning an unsigned byte as int keeps 0xFF distinct from EOF
    unsigned char input_byte;

    if (read(STDIN_FILENO, &input_byte, sizeof input_byte) != 1) {
        return EOF;
    }
    return input_byte;
}

int main(void) {
    // Check the int result for EOF before converting it back to a byte
    for (int value = my_getchar(); value != EOF; value = my_getchar()) {
        unsigned char output_byte = (unsigned char)value;
        write(STDOUT_FILENO, &output_byte, sizeof output_byte);
    }
    return EXIT_SUCCESS;
}
