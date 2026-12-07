#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define MY_BUFSIZ 4096

/* Opening modes supported by MYFILE */
typedef enum {
    MY_MODE_READ,
    MY_MODE_WRITE
} MyFileMode;

/*
 * Buffered file stream built on top of POSIX file descriptors.
 * - In read mode:  buffer[0..len-1] holds prefetched bytes; pos is the next index to read.
 * - In write mode: buffer[0..pos-1] holds pending bytes not yet flushed via write().
 */
typedef struct {
    int fd;
    MyFileMode mode;
    unsigned char buffer[MY_BUFSIZ];
    size_t pos;
    size_t len;
    int eof;
    int error;
} MYFILE;

/*
 * Flush any pending bytes in a write-mode stream to its underlying descriptor.
 * Returns 0 on success, or EOF on error / invalid stream.
 */
static int my_flush(MYFILE *stream) {
    if (stream == NULL || stream->mode != MY_MODE_WRITE) {
        return EOF;
    }

    size_t offset = 0;
    while (offset < stream->pos) {
        ssize_t written = write(stream->fd, stream->buffer + offset, stream->pos - offset);
        if (written == -1) {
            if (errno == EINTR) {
                continue;
            }
            stream->error = 1;
            return EOF;
        }
        offset += (size_t)written;
    }

    stream->pos = 0;
    return 0;
}

/*
 * Open a file at `path` in mode "r" (read-only) or "w" (write, create/truncate).
 * Returns a newly allocated MYFILE* on success, or NULL on failure.
 */
MYFILE *my_open(const char *path, const char *mode) {
    if (path == NULL || mode == NULL) {
        return NULL;
    }

    int flags;
    MyFileMode file_mode;

    if (strcmp(mode, "r") == 0) {
        flags = O_RDONLY;
        file_mode = MY_MODE_READ;
    } else if (strcmp(mode, "w") == 0) {
        flags = O_WRONLY | O_CREAT | O_TRUNC;
        file_mode = MY_MODE_WRITE;
    } else {
        return NULL;
    }

    MYFILE *stream = malloc(sizeof *stream);
    if (stream == NULL) {
        return NULL;
    }

    int fd = (file_mode == MY_MODE_WRITE) ? open(path, flags, 0644) : open(path, flags);
    if (fd == -1) {
        free(stream);
        return NULL;
    }

    stream->fd = fd;
    stream->mode = file_mode;
    stream->pos = 0;
    stream->len = 0;
    stream->eof = 0;
    stream->error = 0;
    return stream;
}

/*
 * Read the next character from a read-mode stream using internal buffering.
 * Returns the byte as an unsigned char cast to int, or EOF on end-of-file/error.
 */
int my_getc(MYFILE *stream) {
    if (stream == NULL || stream->mode != MY_MODE_READ || stream->eof || stream->error) {
        return EOF;
    }

    /* Refill buffer only when all previously read bytes have been consumed */
    if (stream->pos >= stream->len) {
        ssize_t bytes_read;
        do {
            bytes_read = read(stream->fd, stream->buffer, sizeof stream->buffer);
        } while (bytes_read == -1 && errno == EINTR);

        if (bytes_read == 0) {
            stream->eof = 1;
            return EOF;
        }
        if (bytes_read < 0) {
            stream->error = 1;
            return EOF;
        }

        stream->len = (size_t)bytes_read;
        stream->pos = 0;
    }

    return (int)stream->buffer[stream->pos++];
}

/*
 * Write a single byte `c` to a write-mode stream using internal buffering.
 * Flushes automatically when the buffer is full.
 * Returns the written byte (as unsigned char cast to int) or EOF on error.
 */
int my_putc(int c, MYFILE *stream) {
    if (stream == NULL || stream->mode != MY_MODE_WRITE || stream->error) {
        return EOF;
    }

    if (stream->pos >= sizeof stream->buffer) {
        if (my_flush(stream) == EOF) {
            return EOF;
        }
    }

    unsigned char byte = (unsigned char)c;
    stream->buffer[stream->pos++] = byte;
    return (int)byte;
}

/*
 * Flush any buffered output (for write streams), close the file descriptor,
 * and free the MYFILE structure.
 * Returns 0 on success, or EOF if flushing or closing fails.
 */
int my_close(MYFILE *stream) {
    if (stream == NULL) {
        return EOF;
    }

    int status = 0;
    if (stream->mode == MY_MODE_WRITE && stream->pos > 0) {
        if (my_flush(stream) == EOF) {
            status = EOF;
        }
    }

    if (close(stream->fd) == -1) {
        status = EOF;
    }

    free(stream);
    return status;
}

int main(void) {
    MYFILE *f1 = my_open("foo1", "r");
    if (f1 == NULL) {
        perror("my_open foo1");
        return EXIT_FAILURE;
    }

    MYFILE *f2 = my_open("foo2", "r");
    if (f2 == NULL) {
        perror("my_open foo2");
        my_close(f1);
        return EXIT_FAILURE;
    }

    /* Buffered wrapper around STDOUT_FILENO to exercise my_putc as well */
    MYFILE out = {
        .fd = STDOUT_FILENO,
        .mode = MY_MODE_WRITE,
        .pos = 0,
        .len = 0,
        .eof = 0,
        .error = 0
    };

    /*
     * Read one character at a time from both files and output them to stdout.
     * Stop as soon as the first file (foo1) reaches EOF.
     */
    for (;;) {
        int c1 = my_getc(f1);
        if (c1 == EOF) {
            break;
        }
        if (my_putc(c1, &out) == EOF) {
            perror("my_putc");
            my_close(f1);
            my_close(f2);
            return EXIT_FAILURE;
        }

        int c2 = my_getc(f2);
        if (c2 != EOF) {
            if (my_putc(c2, &out) == EOF) {
                perror("my_putc");
                my_close(f1);
                my_close(f2);
                return EXIT_FAILURE;
            }
        }
    }

    int exit_code = EXIT_SUCCESS;
    if (my_flush(&out) == EOF) {
        perror("my_flush stdout");
        exit_code = EXIT_FAILURE;
    }
    if (my_close(f1) == EOF) {
        perror("my_close foo1");
        exit_code = EXIT_FAILURE;
    }
    if (my_close(f2) == EOF) {
        perror("my_close foo2");
        exit_code = EXIT_FAILURE;
    }

    return exit_code;
}
