#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define BUFFER_SIZE 100

// Get rid of whitespace at ends
void trim(char *str) {
    int i = 0;
    int j = strlen(str) - 1;

    // leading spaces
    while (isspace((unsigned char)str[i])) i++;

    // trailing spaces
    while (j >= i && isspace((unsigned char)str[j])) j--;

    // Shift everything to the beginning
    int k = 0;
    while (i <= j) {
        str[k++] = str[i++];
    }
    str[k] = '\0';
}

// Parse input
int parse_expression(const char *input, float *num1, char *op, float *num2) {
    // Temporary string for tokenisation
    char temp[BUFFER_SIZE];
    strncpy(temp, input, BUFFER_SIZE);
    temp[BUFFER_SIZE - 1] = '\0'; // Ensure null termination

    // Remove leading/trailing whitespace
    trim(temp);

    // Look for operator
    const char *ops = "+-*/";
    char *op_ptr = NULL;
    for (int i = 0; temp[i]; ++i) {
        if (strchr(ops, temp[i]) != NULL) {
            *op = temp[i];
            op_ptr = &temp[i];
            break;
        }
    }

    if (!op_ptr) return 0; // No operator found

    // Split into two parts around the operator
    *op_ptr = '\0';
    char *left = temp;
    char *right = op_ptr + 1;

    trim(left);
    trim(right);

    // Check if there's any extra non-space characters after right operand
    for (char *p = right; *p; ++p) {
        if (!isdigit(*p) && *p != '.' && !isspace(*p)) {
            return 0;
        }
    }

    if (sscanf(left, "%f", num1) != 1 || sscanf(right, "%f", num2) != 1)
        return 0; // Failed to parse numbers

    return 1;
}

// Perform the actual calculation
int calculate(float num1, char op, float num2, float *result) {
    switch (op) {
        case '+':
            *result = num1 + num2;
            return 1;
        case '-':
            *result = num1 - num2;
            return 1;
        case '*':
            *result = num1 * num2;
            return 1;
        case '/':
            if (num2 == 0) return 0; // Division by zero
            *result = num1 / num2;
            return 1;
        default:
            return 0;
    }
}

int main() {
    char input[BUFFER_SIZE];
    printf("=== Simple Calculator ===\n");
    printf("Takes in only 2 numbers\nSupported operations: +  -  *  /\n");
    printf("Type 'exit' to quit.\n\n");

    while (1) {
        printf("Enter expression : ");
        if (!fgets(input, BUFFER_SIZE, stdin)) break;

        // Remove newline character
        input[strcspn(input, "\n")] = '\0';

        // Check for exit
        if (strcmp(input, "exit") == 0) {
            printf("Goodbye!\n");
            break;
        }

        float num1, num2, result;
        char op;

        if (!parse_expression(input, &num1, &op, &num2)) {
            printf("Invalid input. Please enter exactly two numbers and one operator (e.g. 4 + 5).\n");
            continue;
        }

        if (!calculate(num1, op, num2, &result)) {
            if (op == '/' && num2 == 0) {
                printf("Error: Division by zero is undefined.\n");
            } else {
                printf("Error: Invalid operator. Use one of +, -, *, /\n");
            }
            continue;
        }

        printf("Result: %.4f\n", result);
    }

    return 0;
}
