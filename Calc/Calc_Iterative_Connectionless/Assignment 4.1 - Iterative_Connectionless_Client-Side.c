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
    struct sockaddr_in serv_addr;
    char buffer[BUFFER_SIZE] = {0};
    char request[BUFFER_SIZE];
    char operation[20];
    double num1, num2;

    // --- Get User Input ---
    printf("Enter operation (add, subtract, multiply, divide): ");
    if (scanf("%19s", operation) != 1) {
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

    // --- Socket Creation ---
    if ((sock = socket(AF_INET, SOCK_DGRAM, 0)) == -1) {
        perror("socket creation error");
        return EXIT_FAILURE;
    }

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);
    serv_addr.sin_addr.s_addr = inet_addr("192.168.164.10");

    snprintf(request, sizeof(request), "%s,%.2f,%.2f\n", operation, num1, num2);

    // Send the request to the server
    if (sendto(sock, request, strlen(request), 0, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) == -1) {
        perror("sendto failed");
        close(sock);
        return EXIT_FAILURE;
    }
    printf("Request sent: %s", request);

    // Receive response
    socklen_t addr_len = sizeof(serv_addr);
    ssize_t bytes_received = recvfrom(sock, buffer, BUFFER_SIZE - 1, 0, (struct sockaddr *)&serv_addr, &addr_len);
    if (bytes_received < 0) {
        perror("recvfrom failed");
        close(sock);
        return EXIT_FAILURE;
    }

    buffer[bytes_received] = '\0';
    char *newline_pos = strchr(buffer, '\n');
    if (newline_pos) *newline_pos = '\0';

    // Parse response
    char *status = strtok(buffer, ",");
    char *message = strtok(NULL, ",");

    if (status && message) {
        if (strcmp(status, "SUCCESS") == 0) {
            printf("Result: %s\n", message);
        } else {
            fprintf(stderr, "Server Error: %s\n", message);
        }
    } else {
        fprintf(stderr, "Invalid response format received.\n");
    }

    close(sock);
    return EXIT_SUCCESS;
}
