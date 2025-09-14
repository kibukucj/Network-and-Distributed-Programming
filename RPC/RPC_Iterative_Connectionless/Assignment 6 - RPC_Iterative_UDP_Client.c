#include "client_stub.h"

int main() {
    char operation_str[20];
    double num1, num2;
    rpc_response res;

    // --- Get User Input ---
    printf("Enter operation (add, subtract, multiply, divide): ");
    if (scanf("%19s", operation_str) != 1) {
        fprintf(stderr, "Error reading operation.\n");
        return EXIT_FAILURE;
    }

    printf("Enter first number: ");
    if (scanf("%lf", &num1) != 1) {
        fprintf(stderr, "Error reading first number.\n");
        return EXIT_FAILURE;
    }

    printf("Enter second number: ");
    if (scanf("%lf", &num2) != 1) {
        fprintf(stderr, "Error reading second number.\n");
        return EXIT_FAILURE;
    }

    // --- Make RPC Calls (these look like local calls!) ---
    if (strcmp(operation_str, "add") == 0) {
        res = add(num1, num2);
    } else if (strcmp(operation_str, "subtract") == 0) {
        res = subtract(num1, num2);
    } else if (strcmp(operation_str, "multiply") == 0) {
        res = multiply(num1, num2);
    } else if (strcmp(operation_str, "divide") == 0) {
        res = divide(num1, num2);
    } else {
        fprintf(stderr, "Error: Unknown operation '%s'.\n", operation_str);
        return EXIT_FAILURE;
    }

    // --- Process RPC Response ---
    if (res.status == RPC_SUCCESS) {
        printf("RPC Result: %.2f\n", res.data.result);
    } else {
        fprintf(stderr, "RPC Error: %s\n", res.data.error_message);
    }

    return EXIT_SUCCESS;
}