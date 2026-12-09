#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>

static char file_type(mode_t mode) {
    if (S_ISREG(mode)) {
        return '-';
    }
    if (S_ISDIR(mode)) {
        return 'd';
    }
    if (S_ISCHR(mode)) {
        return 'c';
    }
    if (S_ISFIFO(mode)) {
        return 'p';
    }

    return '?';
}

static void format_mode(mode_t mode, char permissions[11]) {
    // The permission letters are grouped by owner, group, and others.
    const mode_t masks[] = {
        S_IRUSR, S_IWUSR, S_IXUSR,
        S_IRGRP, S_IWGRP, S_IXGRP,
        S_IROTH, S_IWOTH, S_IXOTH
    };
    const char letters[] = "rwxrwxrwx";

    permissions[0] = file_type(mode);
    for (size_t i = 0; i < sizeof masks / sizeof masks[0]; i++) {
        permissions[i + 1] = (mode & masks[i]) ? letters[i] : '-';
    }
    permissions[10] = '\0';

    // Use uppercase if the special bit is set and execute is off.
    if (mode & 04000) {
        permissions[3] = (mode & S_IXUSR) ? 's' : 'S';
    }
    if (mode & 02000) {
        permissions[6] = (mode & S_IXGRP) ? 's' : 'S';
    }
    if (mode & 01000) {
        permissions[9] = (mode & S_IXOTH) ? 't' : 'T';
    }
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s path\n", argv[0]);
        return 1;
    }

    const char *path = argv[1];
    struct stat info;
    if (stat(path, &info) < 0) {
        fprintf(stderr, "Could not get information for %s\n", path);
        return 1;
    }

    char permissions[11];
    format_mode(info.st_mode, permissions);
    printf("%s %s\n", permissions, path);
    return 0;
}
