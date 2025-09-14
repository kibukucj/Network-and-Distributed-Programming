// udp_calculator_client.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define SERVER_PORT 9090
#define BUFFER_SIZE 100

int main() {
    int sockfd; // declare socket file descriptor
    struct sockaddr_in server_addr; // declare server address structure
    char buffer[BUFFER_SIZE]; // buffer for sending and receiving messages
    char operation[20]; // buffer for operation name
    double num1, num2; // variables for numbers to operate on

    // Create UDP socket
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("socket failed");
        exit(EXIT_FAILURE);
    }

    // Set server address
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(SERVER_PORT);
    server_addr.sin_addr.s_addr = inet_addr("192.168.0.109");

    printf("=== UDP Calculator Client ===\n");
    printf("Enter operations like: add 4 5\nSupported ops: add, subtract, multiply, divide\nType 'exit' to quit.\n\n");

    while (1) {
        printf("Enter operation and two numbers: ");

        if (!fgets(buffer, BUFFER_SIZE, stdin)) {
            break;
        }

        buffer[strcspn(buffer, "\n")] = '\0'; // Strip newline

        if (strcmp(buffer, "exit") == 0) {
            printf("Exiting client.\n");
            break;
        }

        // Parse user input
        if (sscanf(buffer, "%19s %lf %lf", operation, &num1, &num2) != 3) {
            printf("Invalid format. Use: operation num1 num2 (e.g., add 4 5)\n\n");
            continue;
        }

        // Format message for server: "operation,num1,num2\n"
        snprintf(buffer, BUFFER_SIZE, "%s,%.2f,%.2f\n", operation, num1, num2);

        // Send message to server
        ssize_t sent = sendto(sockfd, buffer, strlen(buffer), 0,
                              (struct sockaddr*)&server_addr, sizeof(server_addr));
        if (sent < 0) {
            perror("sendto failed");
            continue;
        }

        // Receive response from server
        socklen_t addr_len = sizeof(server_addr);
        ssize_t received = recvfrom(sockfd, buffer, BUFFER_SIZE - 1, 0,
                                    (struct sockaddr*)&server_addr, &addr_len);
        if (received < 0) {
            perror("recvfrom failed");
            continue;
        }

        buffer[received] = '\0';  // Null-terminate response
        printf("Server response: %s\n\n", buffer);
    }

    close(sockfd);
    return 0;
}
