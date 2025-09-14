#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <ctype.h>

#define PORT 12345
#define BUFFER_SIZE 1024

// Function to trim trailing whitespace
void trim_whitespace(char *str) {
    char *end;

    // Trim leading spaces
    while (isspace((unsigned char)*str)) str++;

    // Trim trailing spaces
    end = str + strlen(str) - 1;
    while (end > str && isspace((unsigned char)*end)) end--;

    *(end + 1) = '\0';  // Null-terminate
}

int main() {
    int server_fd, new_socket, valread;
    struct sockaddr_in address;
    int opt = 1;
    int addrlen = sizeof(address);
    char buffer[BUFFER_SIZE] = {0};
    char response[BUFFER_SIZE] = {0};
    char operation[10];
    double num1, num2, result;

    // Create socket file descriptor
    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    // Attach socket to port
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR | SO_REUSEPORT, &opt, sizeof(opt))) {
        perror("setsockopt failed");
        exit(EXIT_FAILURE);
    }
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    // Bind socket
    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("Bind failed");
        exit(EXIT_FAILURE);
    }

    // Listen for incoming connections
    if (listen(server_fd, 3) < 0) {
        perror("Listen failed");
        exit(EXIT_FAILURE);
    }

    printf("Server listening on port %d...\n", PORT);

    if ((new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t *)&addrlen)) < 0) {
        perror("Accept failed");
        exit(EXIT_FAILURE);
    }

    printf("Connection accepted from %s:%d\n", inet_ntoa(address.sin_addr), ntohs(address.sin_port));

    while ((valread = read(new_socket, buffer, BUFFER_SIZE)) > 0) {
        buffer[valread] = '\0';
        trim_whitespace(buffer);  // Ensure correct input

        printf("Server received: '%s'\n", buffer); // ADDED THIS LINE

        if (sscanf(buffer, "%[^,],%lf,%lf", operation, &num1, &num2) == 3) {
            trim_whitespace(operation);  // Ensure clean operation string
            printf("Operation after trim: '%s'\n", operation); // ADDED THIS LINE

            // Perform the requested operation
            if (strcmp(operation, "add") == 0) {
                result = num1 + num2;
            } else if (strcmp(operation, "multiply") == 0) {
                result = num1 * num2;
            } else if (strcmp(operation, "divide") == 0) {
                if (num2 != 0) {
                    result = num1 / num2;
                } else {
                    strcpy(response, "Error: Division by zero");
                    send(new_socket, response, strlen(response), 0);
                    continue;
                }
            } else {
                strcpy(response, "Invalid operation");
                send(new_socket, response, strlen(response), 0);
                continue;
            }
            snprintf(response, BUFFER_SIZE, "%.2lf", result);
        } else {
            strcpy(response, "Invalid input format");
        }
        send(new_socket, response, strlen(response), 0);
        memset(buffer, 0, BUFFER_SIZE); // Clear buffer
        memset(response, 0, BUFFER_SIZE); // Clear response
    }

    close(new_socket);
    close(server_fd);
    return 0;
}