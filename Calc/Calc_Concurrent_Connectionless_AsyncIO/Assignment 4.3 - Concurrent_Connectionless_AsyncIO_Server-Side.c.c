// udp_async_calculator_server.c
/*
 * This program implements a concurrent, connectionless UDP server using asynchronous I/O with `select()`.
 * It fits the conceptual algorithm for a concurrent connectionless client-server model as follows:
 *
 * 1. Socket creation: A UDP socket is created using `socket(AF_INET, SOCK_DGRAM, 0)`.
 * 2. Binding: The socket is bound to a specific port (9090) and any remote IP using `bind()`.
 * 3. Readiness monitoring: The server uses `select()` in an infinite loop to wait for incoming data,
 *    enabling it to handle multiple clients asynchronously without blocking.
 * 4. Receiving data: When data is available, the server uses `recvfrom()` to receive messages along
 *    with the sender's address, enabling response to multiple clients without maintaining connections.
 * 5. Processing requests: The server parses and evaluates arithmetic expressions in the format
 *    "operation,num1,num2\n" where operation is add, subtract, multiply, or divide.
 * 6. Sending responses: Replies are sent back using `sendto()` with the original client address.
 *
 * Since the server uses UDP, it does not maintain any state or connection context for each client.
 * The use of `select()` enables asynchronous I/O, allowing the server to remain responsive to all clients.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/select.h>

#define PORT 9090
#define BUFFER_SIZE 100

int main() {
    int sockfd;
    struct sockaddr_in server_addr, client_addr;
    char buffer[BUFFER_SIZE];

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("socket failed");
        exit(EXIT_FAILURE);
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind failed");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    printf("=== UDP Async Calculator Server (Port %d) ===\n", PORT);

    fd_set read_fds; // File descriptor set for select
    while (1) {
        FD_ZERO(&read_fds); // Clear the set
        FD_SET(sockfd, &read_fds); // Add the socket to the set

        // Wait for data on the socket
        if (select(sockfd + 1, &read_fds, NULL, NULL, NULL) < 0) {
            perror("select failed");
            break;
        }

        // Check if the socket is ready for reading
        if (FD_ISSET(sockfd, &read_fds)) {
            socklen_t len = sizeof(client_addr);
            ssize_t recv_len = recvfrom(sockfd, buffer, BUFFER_SIZE - 1, 0,
                                        (struct sockaddr*)&client_addr, &len);
            if (recv_len < 0) {
                perror("recvfrom failed");
                continue;
            }

            // Process the received message
            buffer[recv_len] = '\0'; // Null-terminate the received message
            printf("Received: '%s' from %s:%d\n", buffer,
                   inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));

            // Prepare response
            // Check if the input is valid
            char response[BUFFER_SIZE];
            char op[20];
            double num1, num2, result;

            char *token;
            char *rest = buffer;

            // Get operation
            token = strsep(&rest, ",");
            if (token == NULL) {
                snprintf(response, sizeof(response), "ERROR,Invalid input format\n");
                goto send_response;
            }
            strncpy(op, token, sizeof(op) - 1);
            op[sizeof(op) - 1] = '\0';

            // Get first number
            token = strsep(&rest, ",");
            if (token == NULL || sscanf(token, "%lf", &num1) != 1) {
                snprintf(response, sizeof(response), "ERROR,Invalid first number\n");
                goto send_response;
            }

            // Get second number
            token = strsep(&rest, "\n");
            if (token == NULL || sscanf(token, "%lf", &num2) != 1) {
                snprintf(response, sizeof(response), "ERROR,Invalid second number\n");
                goto send_response;
            }

            // Perform operation
            if (strcmp(op, "add") == 0) {
                result = num1 + num2;
                snprintf(response, sizeof(response), "SUCCESS,%.2f\n", result);
            } else if (strcmp(op, "subtract") == 0) {
                result = num1 - num2;
                snprintf(response, sizeof(response), "SUCCESS,%.2f\n", result);
            } else if (strcmp(op, "multiply") == 0) {
                result = num1 * num2;
                snprintf(response, sizeof(response), "SUCCESS,%.2f\n", result);
            } else if (strcmp(op, "divide") == 0) {
                if (num2 == 0) {
                    snprintf(response, sizeof(response), "ERROR,Division by zero\n");
                } else {
                    result = num1 / num2;
                    snprintf(response, sizeof(response), "SUCCESS,%.2f\n", result);
                }
            } else {
                snprintf(response, sizeof(response), "ERROR,Unknown operation\n");
            }

        send_response:
            sendto(sockfd, response, strlen(response), 0,
                   (struct sockaddr*)&client_addr, len);
        }
    }

    close(sockfd);
    return 0;
}
