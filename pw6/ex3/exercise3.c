#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define PATH_BUFFER_SIZE 4096

static int scan_devices(const char *folder, const struct stat *terminal,
                        char *terminal_path, size_t path_size) {
    DIR *devices = opendir(folder);
    if (devices == NULL) {
        return 0;
    }

    int found = 0;
    for (struct dirent *entry = readdir(devices); entry != NULL; entry = readdir(devices)) {
        const char *device_name = entry->d_name;

        // The standard stream links can point at the terminal itself.
        if (device_name[0] == '.' ||
            strcmp(device_name, "stdin") == 0 ||
            strcmp(device_name, "stdout") == 0 ||
            strcmp(device_name, "stderr") == 0) {
            continue;
        }

        int written = snprintf(terminal_path, path_size, "%s/%s", folder, device_name);
        if (written < 0 || (size_t)written >= path_size) {
            continue;
        }

        struct stat device_info;
        // The device and inode together identify the terminal.
        if (stat(terminal_path, &device_info) == 0 && S_ISCHR(device_info.st_mode) &&
            device_info.st_dev == terminal->st_dev && device_info.st_ino == terminal->st_ino) {
            found = 1;
            break;
        }
    }

    closedir(devices);
    return found;
}

static int find_tty(int descriptor, char *terminal_path, size_t path_size) {
    struct stat terminal_info;
    if (!isatty(descriptor) || fstat(descriptor, &terminal_info) < 0) {
        return 0;
    }

    // Linux pseudo-terminals are usually under /dev/pts.
    return scan_devices("/dev/pts", &terminal_info, terminal_path, path_size) ||
           scan_devices("/dev", &terminal_info, terminal_path, path_size);
}

int main(void) {
    char terminal_path[PATH_BUFFER_SIZE];
    if (!find_tty(STDIN_FILENO, terminal_path, sizeof terminal_path)) {
        puts("Cannot find a terminal name for standard input");
        return 1;
    }
    puts(terminal_path);
    return 0;
}
