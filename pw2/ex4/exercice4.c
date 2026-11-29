#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define DEFAULT_LINES 10
#define CHUNK_SIZE 512

// Displays the last n lines of the specified file
void tail_file(FILE *fp, int n) {
    if (n <= 0) {
        return;
    }

    // Determine the total size of the file
    if (fseek(fp, 0, SEEK_END) != 0) {
        printf("Error: Unable to seek file.\n");
        return;
    }
    long file_size = ftell(fp);
    if (file_size <= 0) {
        return; // Empty file
    }

    long pos = file_size;
    int newlines_found = 0;
    long start_pos = 0;

    // If the file ends with a newline, ignore it so it doesn't count as an extra line
    fseek(fp, file_size - 1, SEEK_SET);
    if (fgetc(fp) == '\n') {
        pos = file_size - 1;
    }

    // Read backward in chunks of m (CHUNK_SIZE) bytes
    while (pos > 0 && newlines_found < n) {
        long bytes_to_read = (pos > CHUNK_SIZE) ? CHUNK_SIZE : pos;
        pos -= bytes_to_read;

        fseek(fp, pos, SEEK_SET);

        char buffer[CHUNK_SIZE];
        size_t bytes_read = fread(buffer, 1, bytes_to_read, fp);

        // Count newlines from the end of the chunk backwards
        for (long i = (long)bytes_read - 1; i >= 0; i--) {
            if (buffer[i] == '\n') {
                newlines_found++;
                if (newlines_found == n) {
                    start_pos = pos + i + 1;
                    break;
                }
            }
        }
    }

    // Print from start_pos until the end of the file
    fseek(fp, start_pos, SEEK_SET);
    char print_buf[CHUNK_SIZE];
    size_t bytes;
    while ((bytes = fread(print_buf, 1, sizeof(print_buf), fp)) > 0) {
        fwrite(print_buf, 1, bytes, stdout);
    }
}

int main(int argc, char *argv[]) {
    int n = DEFAULT_LINES;
    int opt;

    // Parse options using getopt
    while ((opt = getopt(argc, argv, "n:")) != -1) {
        switch (opt) {
            case 'n':
                n = atoi(optarg);
                if (n <= 0) {
                    printf("Error: Number of lines must be positive.\n");
                    return EXIT_FAILURE;
                }
                break;
            default:
                printf("Usage: %s [-n lines] filename\n", argv[0]);
                return EXIT_FAILURE;
        }
    }

    // Verify filename argument
    if (optind >= argc) {
        printf("Error: Missing filename.\n");
        printf("Usage: %s [-n lines] filename\n", argv[0]);
        return EXIT_FAILURE;
    }

    const char *filename = argv[optind];
    FILE *fp = fopen(filename, "rb");
    if (fp == NULL) {
        printf("Error: Could not open file '%s'.\n", filename);
        return EXIT_FAILURE;
    }

    tail_file(fp, n);
    fclose(fp);

    return EXIT_SUCCESS;
}
