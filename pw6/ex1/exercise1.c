#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <stdlib.h>

#define PATH_BUFFER_SIZE 4096

static char path_delimiter(const char *path_list) {
    // Keep the colon in a Windows drive path intact.
    if (getenv("PATHEXT") != NULL &&
        (path_list[0] == '\\' ||
         (isalpha((unsigned char)path_list[0]) && path_list[1] == ':' &&
          (path_list[2] == '\\' || path_list[2] == '/')))) {
        return ';';
    }
    return ':';
}

static int can_run(const char *file_path) {
    struct stat file_info;
    return stat(file_path, &file_info) == 0 &&
           S_ISREG(file_info.st_mode) && (file_info.st_mode & 0111) != 0 &&
           access(file_path, X_OK) == 0;
}

static int print_match(const char *folder, size_t folder_size, const char *command) {
    char full_path[PATH_BUFFER_SIZE];
    if (folder_size >= sizeof full_path) {
        return 0;
    }

    if (folder_size == 0) {
        folder = ".";
        folder_size = 1;
    }
    const char *slash = folder[folder_size - 1] == '/' ? "" : "/";
    int written = snprintf(full_path, sizeof full_path, "%.*s%s%s",
                           (int)folder_size, folder, slash, command);
    if (written < 0 || (size_t)written >= sizeof full_path || !can_run(full_path)) {
        return 0;
    }

    puts(full_path);
    return 1;
}

static int scan_path(const char *path_list, const char *command) {
    const char separator[] = {path_delimiter(path_list), '\0'};

    // Walk the entries in place so adjacent separators keep the empty entry.
    const char *folder = path_list;
    while (1) {
        size_t folder_size = strcspn(folder, separator);
        if (command == NULL) {
            if (folder_size == 0) {
                puts(".");
            } else {
                fwrite(folder, 1, folder_size, stdout);
                putchar('\n');
            }
        } else if (print_match(folder, folder_size, command)) {
            return 0;
        }

        if (folder[folder_size] == '\0') {
            return command == NULL ? 0 : 1;
        }
        folder += folder_size + 1;
    }
}

int main(int arg_count, char *args[]) {
    if (arg_count > 2) {
        fprintf(stderr, "Usage: %s [command-name]\n", args[0]);
        return 1;
    }

    const char *path_list = getenv("PATH");
    if (path_list == NULL) {
        fputs("Set PATH before running this program\n", stderr);
        return 1;
    }

    const char *command = args[1];
    // A command containing a slash already names a path to check.
    if (command != NULL && strchr(command, '/') != NULL) {
        if (can_run(command)) {
            puts(command);
            return 0;
        }
    } else if (scan_path(path_list, command) == 0) {
        return 0;
    }

    fprintf(stderr, "No executable found for '%s'\n", command);
    return 1;
}
