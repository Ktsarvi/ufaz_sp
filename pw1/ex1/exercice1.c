#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BUFFER_SIZE 256

int main(void) {
    char src[BUFFER_SIZE];
    char dest[BUFFER_SIZE];

    printf("Enter a string: ");
    if (fgets(src, sizeof(src), stdin) == NULL) {
        return EXIT_FAILURE;
    }

    // Remove trailing newline character added by fgets
    size_t len = strlen(src);
    if (len > 0 && src[len - 1] == '\n') {
        src[len - 1] = '\0';
    }

    // Copy the string into dest and ensure null termination
    strncpy(dest, src, sizeof(dest) - 1);
    dest[sizeof(dest) - 1] = '\0';

    // Display the copied string
    printf("\nCopied string:\n");
    puts(dest);

    // Print the string length
    printf("Length: %zu\n", strlen(dest));

    return EXIT_SUCCESS;
}
