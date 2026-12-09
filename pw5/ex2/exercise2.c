#include <dirent.h>
#include <stdint.h>
#include <locale.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>

typedef struct {
    char **items;
    size_t count;
    size_t capacity;
} NameList;

static int by_name(const void *left, const void *right) {
    char *const *left_name = left;
    char *const *right_name = right;
    return strcoll(*left_name, *right_name);
}

static int add_name(NameList *list, const char *entry_name) {
    if (list->count == list->capacity) {
        // Make sure the new array size in bytes fits in size_t.
        if (list->capacity > SIZE_MAX / sizeof *list->items / 2) {
            return 1;
        }
        size_t new_capacity = list->capacity == 0 ? 16 : list->capacity * 2;
        char **resized_items = realloc(list->items, new_capacity * sizeof *resized_items);
        if (resized_items == NULL) {
            return 1;
        }
        list->items = resized_items;
        list->capacity = new_capacity;
    }

    // Copy the name now because readdir can reuse the same buffer.
    size_t name_size = strlen(entry_name) + 1;
    char *saved_name = malloc(name_size);
    if (saved_name == NULL) {
        return 1;
    }
    memcpy(saved_name, entry_name, name_size);
    list->items[list->count++] = saved_name;
    return 0;
}

static int load_names(DIR *directory, NameList *list) {
    for (;;) {
        // Clear errno so we can tell a read error from the end of the list.
        errno = 0;
        struct dirent *entry = readdir(directory);
        if (entry == NULL) {
            if (errno == 0) {
                return 0;
            }
            perror("Directory read failed");
            return 1;
        }
        // Skip dotfiles as well as "." and "..".
        if (entry->d_name[0] == '.') {
            continue;
        }
        if (add_name(list, entry->d_name) != 0) {
            fputs("Cannot allocate space for directory names\n", stderr);
            return 1;
        }
    }
}

int main(int arg_count, char *args[]) {
    if (arg_count != 2) {
        fprintf(stderr, "Usage: %s <directory>\n", args[0]);
        return 1;
    }

    const char *directory_path = args[1];
    DIR *directory = opendir(directory_path);
    if (directory == NULL) {
        fprintf(stderr, "Cannot open '%s' as a directory\n", directory_path);
        return 1;
    }

    NameList visible_names = {0};
    int read_status = load_names(directory, &visible_names);
    closedir(directory);

    if (read_status == 0) {
        if (visible_names.count > 1) {
            setlocale(LC_COLLATE, "");
            qsort(visible_names.items, visible_names.count,
                  sizeof *visible_names.items, by_name);
        }
        for (size_t index = 0; index < visible_names.count; index++) {
            puts(visible_names.items[index]);
        }
    }

    for (size_t index = 0; index < visible_names.count; index++) {
        free(visible_names.items[index]);
    }
    free(visible_names.items);
    return read_status;
}
