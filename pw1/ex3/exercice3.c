#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BUFFER_SIZE 256
// In the worst case, each character could become 4 characters (e.g. \007) plus null terminator
#define DEST_SIZE (BUFFER_SIZE * 4 + 1)

// Converts a string into its C representation
void to_c_representation(const char *src, char *dest, size_t dest_size) {
    size_t j = 0;

    for (size_t i = 0; src[i] != '\0'; i++) {
        unsigned char c = (unsigned char)src[i];

        // Make sure there is enough room for worst-case 4 chars + null byte
        if (j + 5 >= dest_size) {
            break;
        }

        switch (c) {
            // Control characters
            case '\n':
                dest[j++] = '\\';
                dest[j++] = 'n';
                break;
            case '\r':
                dest[j++] = '\\';
                dest[j++] = 'r';
                break;
            case '\t':
                dest[j++] = '\\';
                dest[j++] = 't';
                break;
            case '\b':
                dest[j++] = '\\';
                dest[j++] = 'b';
                break;

            // Characters requiring backslash escape
            case '\\':
                dest[j++] = '\\';
                dest[j++] = '\\';
                break;
            case '\'':
                dest[j++] = '\\';
                dest[j++] = '\'';
                break;
            case '\"':
                dest[j++] = '\\';
                dest[j++] = '\"';
                break;

            default:
                // Regular printable ASCII characters (32 to 126)
                if (c >= 32 && c <= 126) {
                    dest[j++] = (char)c;
                } else {
                    // Values between 0-31 or >= 127 represented in octal (\ooo)
                    snprintf(dest + j, dest_size - j, "\\%03o", c);
                    j += 4;
                }
                break;
        }
    }

    dest[j] = '\0';
}

int main(void) {
    char src[BUFFER_SIZE];
    char dest[DEST_SIZE];

    printf("Enter a string: ");
    if (fgets(src, sizeof(src), stdin) == NULL) {
        return EXIT_FAILURE;
    }

    // Remove trailing newline character from fgets
    size_t len = strlen(src);
    if (len > 0 && src[len - 1] == '\n') {
        src[len - 1] = '\0';
    }

    // Convert string to its C representation
    to_c_representation(src, dest, sizeof(dest));

    // Display the result
    printf("\nC representation:\n");
    puts(dest);

    return EXIT_SUCCESS;
}
