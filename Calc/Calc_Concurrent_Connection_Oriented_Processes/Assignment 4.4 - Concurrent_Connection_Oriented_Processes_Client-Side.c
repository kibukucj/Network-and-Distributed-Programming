#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 8080
#define BUFFER_SIZE 1024
#define DELIMITER ";" 

// Helper function to read a line from stdin, handles potential buffer overflow
void read_line(char *buffer, int max_len) {
    if (fgets(buffer, max_len, stdin) == NULL) {
        // Handle EOF or error
        buffer[0] = '\0'; // Empty string
        return;
    }
    // Remove trailing newline character
    buffer[strcspn(buffer, "\n")] = '\0';
}

int main(int argc, char const *argv[]) {
    int sock = 0;
    struct sockaddr_in serv_addr;
    char buffer[BUFFER_SIZE] = {0};
    char request_str[BUFFER_SIZE];
    char operation[20];
    double num1, num2;

    // --- Socket Creation and Connection ---
    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
        perror("socket creation error");
        return EXIT_FAILURE;
    }

    serv_addr.sin_family = AF_INET; // IPv4
    serv_addr.sin_port = htons(PORT); // Convert port number to network byte order

    // Convert IPv4 and IPv6 addresses from text to binary form
    if (inet_pton(AF_INET, "192.168.1.99", &serv_addr.sin_addr) == -1) {
        perror("Invalid address/ Address not supported");
        close(sock); // Ensure socket is closed on error
        return EXIT_FAILURE;
    }

    // Connect to the server
    if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) == -1) {
        perror("connection failed");
        close(sock); 
        return EXIT_FAILURE;
    }
    printf("Connected to server. Type 'QUIT' to exit.\n");
    printf("Example: add,10,5\n");

    // --- Main Client Loop ---
    while (1) {
        printf("\nEnter operation (add, subtract, multiply, divide) or QUIT: ");
        read_line(operation, sizeof(operation)); // This reads the operation 

        if (strcmp(operation, "QUIT") == 0) {
            snprintf(request_str, sizeof(request_str), "QUIT%s", DELIMITER);
            if (send(sock, request_str, strlen(request_str), 0) == -1) {
                perror("send failed");
            }
            break; 
        }

        if (strcmp(operation, "add") != 0 && strcmp(operation, "subtract") != 0 &&
            strcmp(operation, "multiply") != 0 && strcmp(operation, "divide") != 0) {
            fprintf(stderr, "Unknown operation: %s\n", operation);
            continue; 
        }

        printf("Enter first number: ");
        if (scanf("%lf", &num1) != 1) {
            fprintf(stderr, "Error reading first number. Please enter a valid number.\n");
            // Clear remaining input from line to prevent issues with next input
            while (getchar() != '\n'); 
            continue; 
        }

        printf("Enter second number: ");
        // Clear the input buffer to avoid issues with leftover newline characters
        if (scanf("%lf", &num2) != 1) {
            fprintf(stderr, "Error reading second number. Please enter a valid number.\n");
            while (getchar() != '\n');
            continue; 
        }

        // --- Construct and Send Request ---
        snprintf(request_str, sizeof(request_str), "%s,%.2f,%.2f%s", operation, num1, num2, DELIMITER);

        if (send(sock, request_str, strlen(request_str), 0) == -1) {
            perror("send failed");
            close(sock);
            return EXIT_FAILURE;
        }
        printf("Request sent: %s\n", request_str);

        // --- Receive and Parse Response ---
        memset(buffer, 0, BUFFER_SIZE); // Clear buffer for new response
        int total_bytes_read = 0;
        ssize_t bytes_received;
        char *delimiter_pos = NULL;

        while (total_bytes_read < BUFFER_SIZE - 1) { 
            bytes_received = read(sock, buffer + total_bytes_read, sizeof(buffer) - 1 - total_bytes_read);
            if (bytes_received <= 0) {
                if (bytes_received == 0) {
                    printf("Server closed connection.\n");
                } else {
                    perror("read failed");
                }
                close(sock);
                return EXIT_FAILURE;
            }
            total_bytes_read += bytes_received;
            buffer[total_bytes_read] = '\0'; 

            delimiter_pos = strchr(buffer, *DELIMITER); 
            if (delimiter_pos != NULL) {
                *delimiter_pos = '\0'; // Null-terminate at the delimiter
                break; // Found delimiter, end of message
            }
        }

        // Parse the response string: "status,message"
        char *status = strtok(buffer, ",");
        char *message = strtok(NULL, ",");

        // Display the response
        if (status != NULL) {
            if (strcmp(status, "SUCCESS") == 0) {
                printf("Result: %s\n", message ? message : "N/A");
            } else if (strcmp(status, "ERROR") == 0) {
                fprintf(stderr, "Server Error: %s\n", message ? message : "Unknown error");
            } else if (strcmp(status, "GOODBYE") == 0) {
                printf("Server acknowledged QUIT. Disconnecting.\n");
                break;
            } else {
                fprintf(stderr, "Unknown status received: %s\n", status);
            }
        } else {
            fprintf(stderr, "Invalid response format received.\n");
        }
    }

    // Close the socket
    close(sock);
    printf("Disconnected from server.\n");

    return EXIT_SUCCESS;
}