/* Conceptual Server algorithm:
 1. Create a socket.
 2. Bind the socket to a well-known address for the service being offered.
 3. Repeat the following steps indefinitely:
    a. Read a request from the client.
    b. Process the request.
    c. Formulate a response based on the processed request.
    d. Send the reply back to the client according to the application protocol.*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 8080
#define BUFFER_SIZE 1024

int main() {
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

    printf("UDP Server listening on port %d\n", PORT);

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
        else {
            snprintf(response, sizeof(response), "ERROR,Invalid message format\n");
            sendto(sock, response, strlen(response), 0,
                   (struct sockaddr *)&client_addr, addr_len);
            continue;
        }

        // Parse input: "operation,num1,num2"
        char *operation = strtok(buffer, ",");
        char *num1_str = strtok(NULL, ",");
        char *num2_str = strtok(NULL, ",");

        if (!operation || !num1_str || !num2_str) {
            snprintf(response, sizeof(response), "ERROR,Invalid request format\n");
        } else {
            char *endptr1, *endptr2;
            double num1 = strtod(num1_str, &endptr1);
            double num2 = strtod(num2_str, &endptr2);

            if (*endptr1 != '\0' || *endptr2 != '\0') {
                snprintf(response, sizeof(response), "ERROR,Invalid number format\n");
            } else {
                double result;
                if (strcmp(operation, "add") == 0) {
                    result = num1 + num2;
                    snprintf(response, sizeof(response), "SUCCESS,%.2f\n", result);
                } else if (strcmp(operation, "subtract") == 0) {
                    result = num1 - num2;
                    snprintf(response, sizeof(response), "SUCCESS,%.2f\n", result);
                } else if (strcmp(operation, "multiply") == 0) {
                    result = num1 * num2;
                    snprintf(response, sizeof(response), "SUCCESS,%.2f\n", result);
                } else if (strcmp(operation, "divide") == 0) {
                    if (num2 == 0) {
                        snprintf(response, sizeof(response), "ERROR,Division by zero is not allowed.\n");
                    } else {
                        result = num1 / num2;
                        snprintf(response, sizeof(response), "SUCCESS,%.2f\n", result);
                    }
                } else {
                    snprintf(response, sizeof(response), "ERROR,Unknown operation\n");
                }
            }
        }

        // Send response
        sendto(sock, response, strlen(response), 0,
               (struct sockaddr *)&client_addr, addr_len);
        
        // sleep
        sleep(5);
    }

    close(sock);
    return 0;
}
