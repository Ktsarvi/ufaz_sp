#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MONTH_COUNT 12
#define BUFFER_SIZE 64

// Structure as defined in the exercise
struct month {
    char name[9 + 1]; /* name */
    int days;         /* number of days in the month */
};

// Constant array of the 12 months with their days (February is 28)
const struct month months[MONTH_COUNT] = {
    {"January", 31},
    {"February", 28},
    {"March", 31},
    {"April", 30},
    {"May", 31},
    {"June", 30},
    {"July", 31},
    {"August", 31},
    {"September", 30},
    {"October", 31},
    {"November", 30},
    {"December", 31}
};

// Helper function to compare two strings case-insensitively
int match_month(const char *s1, const char *s2) {
    while (*s1 && *s2) {
        if (tolower((unsigned char)*s1) != tolower((unsigned char)*s2)) {
            return 0;
        }
        s1++;
        s2++;
    }
    return (*s1 == '\0' && *s2 == '\0');
}

int main(void) {
    char input[BUFFER_SIZE];

    printf("Enter month name: ");
    if (fgets(input, sizeof(input), stdin) == NULL) {
        return EXIT_FAILURE;
    }

    // Remove the newline character left by fgets
    size_t len = strlen(input);
    if (len > 0 && input[len - 1] == '\n') {
        input[len - 1] = '\0';
    }

    // Search for the month in our constant array
    int found_index = -1;
    for (int i = 0; i < MONTH_COUNT; i++) {
        if (match_month(input, months[i].name)) {
            found_index = i;
            break;
        }
    }

    // Display the result or error if not found
    if (found_index != -1) {
        printf("Month number: %d\n", found_index + 1);
        printf("Days: %d\n", months[found_index].days);
    } else {
        printf("Error: '%s' is not a valid month name.\n", input);
    }

    return EXIT_SUCCESS;
}
