#include <dirent.h>
#include <errno.h>
#include <locale.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char **items;
    size_t count;
    size_t capacity;
} NameList;

static int compare_names(const void *a, const void *b) {
    char *const *first = a;
    char *const *second = b;
    return strcoll(*first, *second);
}

static int append_name(NameList *names, const char *name) {
    if (names->count == names->capacity) {
        // Make sure the new array size in bytes fits in size_t.
        if (names->capacity > SIZE_MAX / sizeof *names->items / 2) {
            return 1;
        }
        size_t capacity = names->capacity == 0 ? 16 : names->capacity * 2;
        char **items = realloc(names->items, capacity * sizeof *items);
        if (items == NULL) {
            return 1;
        }
        names->items = items;
        names->capacity = capacity;
    }

    // Copy the name now because readdir can reuse the same buffer.
    size_t length = strlen(name) + 1;
    char *copy = malloc(length);
    if (copy == NULL) {
        return 1;
    }
    memcpy(copy, name, length);
    names->items[names->count++] = copy;
    return 0;
}

static int read_names(DIR *dir, NameList *names) {
    for (;;) {
        // Clear errno so we can tell a read error from the end of the list.
        errno = 0;
        struct dirent *entry = readdir(dir);
        if (entry == NULL) {
            if (errno == 0) {
                return 0;
            }
            perror("readdir");
            return 1;
        }
        // Skip dotfiles as well as "." and "..".
        if (entry->d_name[0] == '.') {
            continue;
        }
        if (append_name(names, entry->d_name) != 0) {
            fputs("Could not store directory names\n", stderr);
            return 1;
        }
    }
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s directory\n", argv[0]);
        return 1;
    }

    const char *path = argv[1];
    DIR *dir = opendir(path);
    if (dir == NULL) {
        fprintf(stderr, "Could not open directory %s\n", path);
        return 1;
    }

    NameList names = {0};
    int status = read_names(dir, &names);
    closedir(dir);

    if (status == 0) {
        if (names.count > 1) {
            setlocale(LC_COLLATE, "");
            qsort(names.items, names.count, sizeof *names.items, compare_names);
        }
        for (size_t i = 0; i < names.count; i++) {
            puts(names.items[i]);
        }
    }

    for (size_t i = 0; i < names.count; i++) {
        free(names.items[i]);
    }
    free(names.items);
    return status;
}
