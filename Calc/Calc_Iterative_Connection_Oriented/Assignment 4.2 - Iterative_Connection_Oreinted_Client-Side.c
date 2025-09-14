#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <ctype.h>

#define PORT 12345
#define BUFFER_SIZE 1024

// Function to trim leading and trailing whitespace
void trim_whitespace(char *str) {
    char *end;

    // Trim leading spaces
    while (isspace((unsigned char)*str)) str++;

    // Trim trailing spaces
    end = str + strlen(str) - 1;
    while (end > str && isspace((unsigned char)*end)) end--;

    // Write the new null terminator
    *(end + 1) = '\0';
}

int main() {
    int sock = 0;
    struct sockaddr_in serv_addr;
    char buffer[BUFFER_SIZE] = {0};
    char operation[10];
    double num1, num2;

    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        printf("\nSocket creation error\n");
        return -1;
    }

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);

    // Get server IP
    char server_ip[50];
    printf("Enter server IP address: ");
    scanf("%s", server_ip);

    if (inet_pton(AF_INET, server_ip, &serv_addr.sin_addr) <= 0) {
        printf("\nInvalid address / Address not supported\n");
        return -1;
    }

    if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        printf("\nConnection Failed\n");
        return -1;
    }

    while (1) {
        printf("Enter operation (add, multiply, divide) and two numbers (e.g., add,5,3): ");
        getchar();  // Clear newline
        fgets(buffer, BUFFER_SIZE, stdin);

        // Remove newline character from input
        buffer[strcspn(buffer, "\n")] = 0;
        trim_whitespace(buffer); // Trim whitespace

        // Validate input format
        if (sscanf(buffer, "%[^,],%lf,%lf", operation, &num1, &num2) != 3) {
            printf("Invalid input format. Please use: operation,num1,num2\n");
            continue;
        }

        trim_whitespace(operation); // Ensure operation is clean

        // Send to server
        send(sock, buffer, strlen(buffer), 0);

        // Receive response
        memset(buffer, 0, BUFFER_SIZE);
        read(sock, buffer, BUFFER_SIZE);
        printf("Result from server: %s\n", buffer);

        char continue_choice[2];
        printf("Continue? (y/n): ");
        scanf("%s", continue_choice);
        if (strcmp(continue_choice, "n") == 0) {
            break;
        }
    }

    close(sock);
    return 0;
}
