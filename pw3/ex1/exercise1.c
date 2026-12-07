#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>

#define BUFFER_SIZE 4096

static int copy_contents(int source_fd, int destination_fd) {
    char block[BUFFER_SIZE];
    ssize_t block_length;

    // Finish writing the current block before the next read reuses the buffer
    while ((block_length = read(source_fd, block, sizeof block)) > 0) {
        // A successful write can consume only part of the remaining data
        ssize_t offset = 0;

        while (offset < block_length) {
            ssize_t written = write(destination_fd, block + offset, block_length - offset);
            if (written == -1) {
                perror("Write: Error writing to the file");
                return EXIT_FAILURE;
            }
            offset += written;
        }
    }

    // Zero marks end of file. A negative result means the copy stopped early
    if (block_length == -1) {
        perror("Read: Error reading the file");
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}

int main(void) {
    // Open the source first so a failed lookup leaves the output untouched
    char source_path[256];
    printf("Enter the filename to copy: ");
    scanf("%255s", source_path);

    int source_fd = open(source_path, O_RDONLY);
    if (source_fd == -1) {
        perror("Open source: Error opening the file");
        return EXIT_FAILURE;
    }

    // Read the destination response. The open call currently targets bar.txt
    char requested_path[256];
    printf("Enter the filename to copy to: ");
    scanf("%255s", requested_path);

    int destination_fd = open("bar.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (destination_fd == -1) {
        perror("Open destination: Error opening the file");
        close(source_fd);
        return EXIT_FAILURE;
    }

    int status = copy_contents(source_fd, destination_fd);

    // Close both descriptors and report the first error
    if (close(source_fd) == -1 && status == EXIT_SUCCESS) {
        perror("Close source: Error closing the file");
        status = EXIT_FAILURE;
    }
    if (close(destination_fd) == -1 && status == EXIT_SUCCESS) {
        perror("Close destination: Error closing the file");
        status = EXIT_FAILURE;
    }
    return status;
}
