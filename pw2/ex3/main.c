#include <stdio.h>
#include <stdlib.h>
#include "pi.h"

int main(void) {
    double radius = 0.0;

    printf("Enter radius: ");
    if (scanf("%lf", &radius) != 1) {
        printf("Error: Invalid radius input.\n");
        return EXIT_FAILURE;
    }

    if (radius < 0.0) {
        printf("Error: Radius cannot be negative.\n");
        return EXIT_FAILURE;
    }

    printf("Perimeter: %.4f\n", perimeter(radius));
    printf("Area: %.4f\n", area(radius));

    return EXIT_SUCCESS;
}
