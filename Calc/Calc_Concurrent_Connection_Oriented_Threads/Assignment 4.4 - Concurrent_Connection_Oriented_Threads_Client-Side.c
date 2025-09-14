#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8081 
#define BUFFER_SIZE 1024

int main() {
    int sock;
    struct sockaddr_in server_addr;
    char buffer[BUFFER_SIZE];

    // Create socket
    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == -1) {
        perror("Socket creation failed");
        return 1;
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);

    // Convert IPv4 address from text to binary form
    if (inet_pton(AF_INET, "192.168.164.10", &server_addr.sin_addr) <= 0) {
        perror("Invalid address or address not supported");
        close(sock);
        return 1;
    }

    // Connect to the server
    if (connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("Connection to server failed");
        close(sock);
        return 1;
    }
    printf("Connected to server on port %d.\n", PORT);

    // Communication loop
    while (1) {
        printf("Enter calculation (e.g., 5 + 3) or 'exit' to quit: ");
        if (fgets(buffer, BUFFER_SIZE, stdin) == NULL) {
            perror("Input error");
            break;
        }

        // Remove the trailing newline character if it's present
        buffer[strcspn(buffer, "\n")] = 0;

        // If user types 'exit', send it to the server and then break the loop
        if (strncmp(buffer, "exit", 4) == 0) {
            printf("Closing connection...\n");
            if (send(sock, buffer, strlen(buffer), 0) < 0) {
                perror("Send failed for exit command");
            }
            break;
        }

        // Send the message to the server
        if (send(sock, buffer, strlen(buffer), 0) < 0) {
            perror("Send failed");
            break;
        }

        // Receive the response from the server
        int bytes_received = recv(sock, buffer, BUFFER_SIZE, 0);
        if (bytes_received < 0) {
            perror("Receive failed");
            break;
        } else if (bytes_received == 0) {
            printf("Server closed the connection.\n");
            break;
        }
        buffer[bytes_received] = '\0'; // Null-terminate the received string

        // Display the result
        printf("Server Response: %s\n", buffer);
    }

    close(sock); // Close the client socket
    return 0;
}