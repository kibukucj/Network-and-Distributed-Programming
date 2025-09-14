#include "client_stub.h"

// Internal helper for client stub to handle common network logic
static rpc_response perform_rpc_call(const char *operation, double num1, double num2) {
    int sock;
    struct sockaddr_in serv_addr;
    char request[BUFFER_SIZE];
    char buffer[BUFFER_SIZE] = {0};
    rpc_response rpc_res;

    // Socket Creation
    if ((sock = socket(AF_INET, SOCK_DGRAM, 0)) == -1) {
        perror("socket creation error");
        rpc_res.status = RPC_ERROR;
        snprintf(rpc_res.data.error_message, BUFFER_SIZE, "Socket creation failed.");
        return rpc_res;
    }

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);
    if (inet_pton(AF_INET, SERVER_IP, &serv_addr.sin_addr) <= 0) {
        perror("Invalid address/ Address not supported");
        close(sock);
        rpc_res.status = RPC_ERROR;
        snprintf(rpc_res.data.error_message, BUFFER_SIZE, "Invalid server IP address.");
        return rpc_res;
    }

    // Marshalling: Formulate the request message
    snprintf(request, sizeof(request), "%s,%.2f,%.2f\n", operation, num1, num2);
    printf("[Client Stub] Sending request: %s", request);

    // Send the request to the server
    if (sendto(sock, request, strlen(request), 0, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) == -1) {
        perror("sendto failed");
        close(sock);
        rpc_res.status = RPC_ERROR;
        snprintf(rpc_res.data.error_message, BUFFER_SIZE, "Failed to send request.");
        return rpc_res;
    }

    // Receive response
    socklen_t addr_len = sizeof(serv_addr);
    ssize_t bytes_received = recvfrom(sock, buffer, BUFFER_SIZE - 1, 0, (struct sockaddr *)&serv_addr, &addr_len);
    if (bytes_received < 0) {
        perror("recvfrom failed");
        close(sock);
        rpc_res.status = RPC_ERROR;
        snprintf(rpc_res.data.error_message, BUFFER_SIZE, "Failed to receive response.");
        return rpc_res;
    }

    buffer[bytes_received] = '\0';
    char *newline_pos = strchr(buffer, '\n');
    if (newline_pos) *newline_pos = '\0';

    printf("[Client Stub] Received response: %s\n", buffer);

    // Unmarshalling: Parse response
    char temp_buffer[BUFFER_SIZE];
    strncpy(temp_buffer, buffer, BUFFER_SIZE - 1);
    temp_buffer[BUFFER_SIZE - 1] = '\0';

    char *status_str = strtok(temp_buffer, ",");
    char *message_str = strtok(NULL, ",");

    if (status_str && message_str) {
        if (strcmp(status_str, "SUCCESS") == 0) {
            rpc_res.status = RPC_SUCCESS;
            rpc_res.data.result = strtod(message_str, NULL);
        } else {
            rpc_res.status = RPC_ERROR;
            strncpy(rpc_res.data.error_message, message_str, BUFFER_SIZE - 1);
            rpc_res.data.error_message[BUFFER_SIZE - 1] = '\0';
        }
    } else {
        rpc_res.status = RPC_ERROR;
        snprintf(rpc_res.data.error_message, BUFFER_SIZE, "Invalid response format received from server.");
    }

    close(sock);
    return rpc_res;
}

// Client-side "local" functions calling the RPC helper
rpc_response add(double num1, double num2) {
    return perform_rpc_call("add", num1, num2);
}

rpc_response subtract(double num1, double num2) {
    return perform_rpc_call("subtract", num1, num2);
}

rpc_response multiply(double num1, double num2) {
    return perform_rpc_call("multiply", num1, num2);
}

rpc_response divide(double num1, double num2) {
    return perform_rpc_call("divide", num1, num2);
}