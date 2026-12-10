#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

#define PATH_BUFFER_SIZE 4096

static int use_cdpath(const char *folder) {
    if (folder[0] == '\0' || folder[0] == '/' || folder[0] == '\\' ||
        folder[1] == ':') {
        return 0;
    }

    // Paths starting with . or .. already tell us where to look.
    size_t first_part = strcspn(folder, "/\\");
    return !(folder[0] == '.' &&
             (first_part == 1 || (first_part == 2 && folder[1] == '.')));
}

static int enter_folder(const char *folder) {
    const char *base = getenv("CDPATH");
    if (base == NULL || !use_cdpath(folder)) {
        return chdir(folder);
    }

    char full_path[PATH_BUFFER_SIZE];
    while (1) {
        size_t base_size = strcspn(base, ":");
        if (base_size < sizeof full_path) {
            // An empty entry is the current directory, so it needs no prefix.
            const char *slash = base_size == 0 || base[base_size - 1] == '/' ? "" : "/";
            int written = snprintf(full_path, sizeof full_path, "%.*s%s%s",
                                   (int)base_size, base, slash, folder);
            if (written >= 0 && (size_t)written < sizeof full_path && chdir(full_path) == 0) {
                return 0;
            }
        }

        if (base[base_size] == '\0') {
            return chdir(folder);
        }
        base += base_size + 1;
    }
}

int main(int arg_count, char *args[]) {
    if (arg_count != 2) {
        fprintf(stderr, "Usage: %s <folder>\n", args[0]);
        return 1;
    }

    const char *folder = args[1];
    if (enter_folder(folder) < 0) {
        fprintf(stderr, "Cannot enter directory '%s'\n", folder);
        return 1;
    }

    char current_path[PATH_BUFFER_SIZE];
    if (getcwd(current_path, sizeof current_path) == NULL) {
        perror("Cannot read the current directory");
        return 1;
    }
    puts(current_path);
    return 0;
}
