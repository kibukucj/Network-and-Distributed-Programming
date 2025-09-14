#include "server_stub.h"

// Helper function to handle request parsing and procedure dispatch
static void handle_request(const char *request_str, char *response_buffer, size_t response_buffer_size) {
    char temp_buffer[BUFFER_SIZE];
    strncpy(temp_buffer, request_str, BUFFER_SIZE - 1);
    temp_buffer[BUFFER_SIZE - 1] = '\0';

    char *operation = strtok(temp_buffer, ",");
    char *num1_str = strtok(NULL, ",");
    char *num2_str = strtok(NULL, ",");

    printf("[Server Stub] Unmarshalling request for operation: %s\n", operation ? operation : "NULL");

    if (!operation || !num1_str || !num2_str) {
        snprintf(response_buffer, response_buffer_size, "ERROR,Invalid request format\n");
        return;
    }

    char *endptr1, *endptr2;
    double num1 = strtod(num1_str, &endptr1);
    double num2 = strtod(num2_str, &endptr2);

    if (*endptr1 != '\0' || *endptr2 != '\0') {
        snprintf(response_buffer, response_buffer_size, "ERROR,Invalid number format\n");
        return;
    }

    double result;
    // Dispatch to appropriate server procedure
    if (strcmp(operation, "add") == 0) {
        result = add_procedure(num1, num2); // Call server procedure
        snprintf(response_buffer, response_buffer_size, "SUCCESS,%.2f\n", result);
    } else if (strcmp(operation, "subtract") == 0) {
        result = subtract_procedure(num1, num2); // Call server procedure
        snprintf(response_buffer, response_buffer_size, "SUCCESS,%.2f\n", result);
    } else if (strcmp(operation, "multiply") == 0) {
        result = multiply_procedure(num1, num2); // Call server procedure
        snprintf(response_buffer, response_buffer_size, "SUCCESS,%.2f\n", result);
    } else if (strcmp(operation, "divide") == 0) {
        if (num2 == 0) {
            snprintf(response_buffer, response_buffer_size, "ERROR,Division by zero is not allowed.\n");
        } else {
            result = divide_procedure(num1, num2); // Call server procedure
            snprintf(response_buffer, response_buffer_size, "SUCCESS,%.2f\n", result);
        }
    } else {
        snprintf(response_buffer, response_buffer_size, "ERROR,Unknown operation\n");
    }
    
    printf("[Server Stub] Marshalling response: %s", response_buffer);
}

// Main server stub function - handles all networking
void start_rpc_server(void) {
    int sock;
    struct sockaddr_in server_addr, client_addr;
    char buffer[BUFFER_SIZE], response[BUFFER_SIZE];
    socklen_t addr_len = sizeof(client_addr);

    // Create UDP socket
    if ((sock = socket(AF_INET, SOCK_DGRAM, 0)) == -1) {
        perror("socket failed");
        exit(EXIT_FAILURE);
    }

    // Server address config
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    // Bind socket
    if (bind(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1) {
        perror("bind failed");
        close(sock);
        exit(EXIT_FAILURE);
    }

    printf("[Server Stub] UDP RPC Server listening on port %d\n", PORT);

    while (1) {
        ssize_t bytes_received = recvfrom(sock, buffer, BUFFER_SIZE - 1, 0,
                                          (struct sockaddr *)&client_addr, &addr_len);
        if (bytes_received < 0) {
            perror("recvfrom failed");
            continue;
        }

        buffer[bytes_received] = '\0';
        char *newline_pos = strchr(buffer, '\n');
        if (newline_pos) *newline_pos = '\0';

        printf("[Server Stub] Received request from %s:%d: '%s'\n",
               inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port), buffer);

        // Handle the request (unmarshal, dispatch, marshal response)
        handle_request(buffer, response, sizeof(response));

        // Send response back to client
        sendto(sock, response, strlen(response), 0,
               (struct sockaddr *)&client_addr, addr_len);
        
        printf("[Server Stub] Sent response to %s:%d: '%s'\n",
               inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port), response);
    }

    close(sock);
}