#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[]) {
    // Use "foo" and "bar" by default, or command line arguments if provided
    const char *src_name = (argc > 1) ? argv[1] : "foo";
    const char *dest_name = (argc > 2) ? argv[2] : "bar";

    // Open source file for reading
    FILE *src = fopen(src_name, "rb");
    if (src == NULL) {
        printf("Error: Could not open source file '%s'.\n", src_name);
        return EXIT_FAILURE;
    }

    // Open/create destination file for writing
    FILE *dest = fopen(dest_name, "wb");
    if (dest == NULL) {
        printf("Error: Could not create destination file '%s'.\n", dest_name);
        fclose(src);
        return EXIT_FAILURE;
    }

    // Copy character by character (int is required to properly handle EOF)
    int ch;
    while ((ch = getc(src)) != EOF) {
        putc(ch, dest);
    }

    // Close both files
    fclose(src);
    fclose(dest);

    printf("File '%s' successfully copied to '%s'.\n", src_name, dest_name);
    return EXIT_SUCCESS;
}
