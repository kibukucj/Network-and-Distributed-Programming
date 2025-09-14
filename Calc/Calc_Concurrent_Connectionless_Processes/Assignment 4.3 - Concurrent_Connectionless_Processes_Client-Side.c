#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 12345
#define BUFFER_SIZE 1024

int main() {
    int sockfd;
    struct sockaddr_in server_addr;
    char request[BUFFER_SIZE];
    char response[BUFFER_SIZE];
    char operation[20];
    double num1, num2;
    char cont;

    // Create socket
    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        perror("socket creation failed");
        return EXIT_FAILURE;
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    // server_addr.sin_addr.s_addr = inet_addr("16.170.165.172");  // Server IP for EC2 machine
    server_addr.sin_addr.s_addr = inet_addr("127.0.0.1");  // Server IP for EC2 machine

    do {
        // Get user input
        printf("\nEnter operation (add, subtract, multiply, divide): ");
        if (scanf("%19s", operation) != 1) {
            fprintf(stderr, "Invalid operation\n");
            break;
        }

        printf("Enter first number: ");
        if (scanf("%lf", &num1) != 1) {
            fprintf(stderr, "Invalid number\n");
            break;
        }

        printf("Enter second number: ");
        if (scanf("%lf", &num2) != 1) {
            fprintf(stderr, "Invalid number\n");
            break;
        }

        // Construct request
        snprintf(request, sizeof(request), "%s,%.2f,%.2f\n", operation, num1, num2);

        // Send request
        if (sendto(sockfd, request, strlen(request), 0,
                   (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
            perror("sendto failed");
            break;
        }

        // Receive response
        socklen_t addr_len = sizeof(server_addr);
        ssize_t n = recvfrom(sockfd, response, BUFFER_SIZE - 1, 0,
                             (struct sockaddr *)&server_addr, &addr_len);
        if (n < 0) {
            perror("recvfrom failed");
            break;
        }
        response[n] = '\0';

        // Parse and display result
        char *status = strtok(response, ",");
        char *message = strtok(NULL, ",");

        if (status && message) {
            if (strcmp(status, "SUCCESS") == 0) {
                printf("Result: %s\n", message);
            } else {
                fprintf(stderr, "Server Error: %s\n", message);
            }
        } else {
            fprintf(stderr, "Invalid response format\n");
        }

        // Ask if user wants to continue
        printf("\nDo you want to continue? (y/n): ");
        while ((getchar()) != '\n'); // Clear input buffer
        cont = getchar();

    } while (cont == 'y' || cont == 'Y');

    close(sockfd);
    printf("Client exiting.\n");
    return 0;
}
