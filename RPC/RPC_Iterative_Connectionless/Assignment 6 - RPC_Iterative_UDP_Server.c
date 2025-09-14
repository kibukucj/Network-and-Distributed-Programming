#include "server_stub.h"

// --- Server-Side Service Procedures (Actual Business Logic) ---
double add_procedure(double num1, double num2) {
    printf("[Server Procedure] Executing add: %.2f + %.2f\n", num1, num2);
    return num1 + num2;
}

double subtract_procedure(double num1, double num2) {
    printf("[Server Procedure] Executing subtract: %.2f - %.2f\n", num1, num2);
    return num1 - num2;
}

double multiply_procedure(double num1, double num2) {
    printf("[Server Procedure] Executing multiply: %.2f * %.2f\n", num1, num2);
    return num1 * num2;
}

double divide_procedure(double num1, double num2) {
    printf("[Server Procedure] Executing divide: %.2f / %.2f\n", num1, num2);
    if (num2 == 0) {
        return 0.0; // Indicate error - stub will handle this
    }
    return num1 / num2;
}

// Main function
int main() {
    printf("Starting RPC Server...\n");
    start_rpc_server(); // Start the server stub
    return 0;
}