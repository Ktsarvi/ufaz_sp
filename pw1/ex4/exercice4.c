#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BUFFER_SIZE 256

// Translates C escape sequences in src back into real characters in dest
void from_c_representation(const char *src, char *dest, size_t dest_size) {
    size_t j = 0;

    for (size_t i = 0; src[i] != '\0'; i++) {
        // Ensure there is room for the next character and null terminator
        if (j + 1 >= dest_size) {
            break;
        }

        // Check if an escape sequence begins with a backslash
        if (src[i] == '\\' && src[i + 1] != '\0') {
            i++; // Advance past the backslash

            switch (src[i]) {
                // Control characters
                case 'n':
                    dest[j++] = '\n';
                    break;
                case 'r':
                    dest[j++] = '\r';
                    break;
                case 't':
                    dest[j++] = '\t';
                    break;
                case 'b':
                    dest[j++] = '\b';
                    break;

                // Escaped symbols
                case '\\':
                    dest[j++] = '\\';
                    break;
                case '\'':
                    dest[j++] = '\'';
                    break;
                case '\"':
                    dest[j++] = '\"';
                    break;

                // Octal escape sequence (\ooo: 1 to 3 octal digits)
                case '0': case '1': case '2': case '3':
                case '4': case '5': case '6': case '7': {
                    int val = 0;
                    int count = 0;
                    while (count < 3 && src[i] >= '0' && src[i] <= '7') {
                        val = val * 8 + (src[i] - '0');
                        i++;
                        count++;
                    }
                    i--; // Step back one because the loop increments i
                    dest[j++] = (char)val;
                    break;
                }

                // If unrecognized escape sequence, keep the character
                default:
                    dest[j++] = src[i];
                    break;
            }
        } else {
            // Regular character
            dest[j++] = src[i];
        }
    }

    dest[j] = '\0';
}

int main(void) {
    char src[BUFFER_SIZE];
    char dest[BUFFER_SIZE];

    printf("Enter a C-escaped string: ");
    if (fgets(src, sizeof(src), stdin) == NULL) {
        return EXIT_FAILURE;
    }

    // Remove trailing newline character from fgets
    size_t len = strlen(src);
    if (len > 0 && src[len - 1] == '\n') {
        src[len - 1] = '\0';
    }

    // Translate escape sequences back into actual characters
    from_c_representation(src, dest, sizeof(dest));

    // Display the translated string
    printf("\nTranslated string:\n");
    puts(dest);

    return EXIT_SUCCESS;
}
