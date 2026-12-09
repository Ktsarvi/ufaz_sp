#include <stdio.h>
#include <sys/stat.h>
#include <sys/types.h>

static char type_char(mode_t file_mode) {
    if (S_ISREG(file_mode)) {
        return '-';
    }
    if (S_ISDIR(file_mode)) {
        return 'd';
    }
    if (S_ISCHR(file_mode)) {
        return 'c';
    }
    if (S_ISFIFO(file_mode)) {
        return 'p';
    }

    return '?';
}

static void mode_to_text(mode_t file_mode, char mode_text[11]) {
    // The permission letters are grouped by owner, group, and others.
    const mode_t permission_bits[] = {
        S_IRUSR, S_IWUSR, S_IXUSR,
        S_IRGRP, S_IWGRP, S_IXGRP,
        S_IROTH, S_IWOTH, S_IXOTH
    };
    const char permission_letters[] = "rwxrwxrwx";

    mode_text[0] = type_char(file_mode);
    for (size_t index = 0; index < sizeof permission_bits / sizeof permission_bits[0]; index++) {
        mode_text[index + 1] = (file_mode & permission_bits[index]) ? permission_letters[index] : '-';
    }
    mode_text[10] = '\0';

    // Use uppercase if the special bit is set and execute is off.
    if (file_mode & 04000) {
        mode_text[3] = (file_mode & S_IXUSR) ? 's' : 'S';
    }
    if (file_mode & 02000) {
        mode_text[6] = (file_mode & S_IXGRP) ? 's' : 'S';
    }
    if (file_mode & 01000) {
        mode_text[9] = (file_mode & S_IXOTH) ? 't' : 'T';
    }
}

int main(int arg_count, char *args[]) {
    if (arg_count != 2) {
        fprintf(stderr, "Usage: %s <file-or-directory>\n", args[0]);
        return 1;
    }

    const char *target = args[1];
    struct stat file_info;
    if (stat(target, &file_info) < 0) {
        fprintf(stderr, "Cannot read file status for '%s'\n", target);
        return 1;
    }

    char mode_text[11];
    mode_to_text(file_info.st_mode, mode_text);
    printf("%s %s\n", mode_text, target);
    return 0;
}
