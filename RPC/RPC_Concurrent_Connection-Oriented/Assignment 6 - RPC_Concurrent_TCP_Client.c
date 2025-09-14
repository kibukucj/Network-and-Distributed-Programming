#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "client_stub.h"

#define INPUT_SIZE 64

int main() {
    char operation[INPUT_SIZE];
    double num1, num2, result;

    printf("Connected to RPC Calculator.\nType 'QUIT' to exit.\n\n");

    while (1) {
        printf("Enter operation (add, subtract, multiply, divide) or QUIT: ");
        if (!fgets(operation, sizeof(operation), stdin)) break;
        operation[strcspn(operation, "\n")] = '\0';  // Remove newline

        if (strcmp(operation, "QUIT") == 0) {
            quit();
            break;
        }

        if (strcmp(operation, "add") != 0 && strcmp(operation, "subtract") != 0 &&
            strcmp(operation, "multiply") != 0 && strcmp(operation, "divide") != 0) {
            fprintf(stderr, "Unknown operation: %s\n", operation);
            continue;
        }

        printf("Enter first number: ");
        if (scanf("%lf", &num1) != 1) {
            fprintf(stderr, "Invalid input.\n");
            while (getchar() != '\n');
            continue;
        }

        printf("Enter second number: ");
        if (scanf("%lf", &num2) != 1) {
            fprintf(stderr, "Invalid input.\n");
            while (getchar() != '\n');
            continue;
        }
        while (getchar() != '\n'); // Clear newline

        int status = -1;
        if (strcmp(operation, "add") == 0) {
            status = add(num1, num2, &result);
        } else if (strcmp(operation, "subtract") == 0) {
            status = subtract(num1, num2, &result);
        } else if (strcmp(operation, "multiply") == 0) {
            status = multiply(num1, num2, &result);
        } else if (strcmp(operation, "divide") == 0) {
            status = divide(num1, num2, &result);
        }

        if (status == 0) {
            printf("Result: %.2f\n", result);
        } else {
            printf("Failed to compute result.\n");
        }
    }

    return 0;
}
