#include <stdio.h>
#include <stdlib.h>

#define MAX_ELEM 100

// Reads floating-point numbers into array a, stores count in nb_elem
// Returns 0 on success, -1 on failure
int read_array(double *a, int max_elem, int *nb_elem) {
    if (a == NULL || nb_elem == NULL || max_elem <= 0) {
        return -1;
    }

    int count = 0;
    printf("Enter floating-point numbers (end with a non-number or EOF):\n");

    // Read numbers one by one until EOF or non-numeric input
    while (count < max_elem && scanf("%lf", &a[count]) == 1) {
        count++;
    }

    // Check if an input error occurred
    if (ferror(stdin)) {
        return -1;
    }

    // Return the number of elements read via pointer
    *nb_elem = count;

    // Return -1 if no numbers were provided, 0 on success
    if (count == 0) {
        return -1;
    }

    return 0;
}

// Sorts the array in ascending order using bubble sort
void sort_array(double *a, int nb_elem) {
    for (int i = 0; i < nb_elem - 1; i++) {
        for (int j = 0; j < nb_elem - i - 1; j++) {
            if (a[j] > a[j + 1]) {
                double temp = a[j];
                a[j] = a[j + 1];
                a[j + 1] = temp;
            }
        }
    }
}

// Displays all elements of the array
void display_array(double *a, int nb_elem) {
    printf("Sorted array:\n");
    for (int i = 0; i < nb_elem; i++) {
        printf("%.2f ", a[i]);
    }
    printf("\n");
}

int main(void) {
    double a[MAX_ELEM];
    int nb_elem = 0;

    // Read values into array
    if (read_array(a, MAX_ELEM, &nb_elem) != 0) {
        printf("Error: Failed to read numbers or no valid numbers provided.\n");
        return EXIT_FAILURE;
    }

    // Sort the array
    sort_array(a, nb_elem);

    // Display the sorted array
    display_array(a, nb_elem);

    return EXIT_SUCCESS;
}
