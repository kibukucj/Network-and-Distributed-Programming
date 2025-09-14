/* CONCEPTUAL SERVER ALGORITHM (CONCURRENT CONNECTION ORIENTED WITH PROCESSES)*/
/*
1. Create a socket for the server.
2. Bind the socket to a specific port (e.g., 8080).
3. Put the socket in passive mode to listen for incoming connections.
4. Enter an infinite loop to accept incoming connections.
5. For each accepted connection REPEAT:
   a. Fork a new process to handle the client.
   b. In the child process:
      i. Read the request from the client.
      ii. Parse the request to extract operation and numbers.
      iii. Perform the requested operation (add, subtract, multiply, divide).
      iv. Format the response and send it back to the client.
   c. In the parent process:
      i. Close the client socket and continue accepting new connections.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <signal.h>
#include <errno.h> // For errno

#define PORT 8080
#define BUFFER_SIZE 1024 

void sigchld_handler(int s) {
    int saved_errno = errno;
    while (waitpid(-1, NULL, WNOHANG) > 0);
    errno = saved_errno;
}

// Function to handle a single client connection (read, process, formulate response, and send it back)
void handle_client(int client_socket) {
    char buffer[BUFFER_SIZE];
    ssize_t bytes_received;


    int total_bytes_read = 0;
    while ((bytes_received = read(client_socket, buffer + total_bytes_read, sizeof(buffer) - 1 - total_bytes_read)) > 0) {
        total_bytes_read += bytes_received;
        // Check for newline delimiter
        if (strchr(buffer, '\n') != NULL) {
            break; // Found newline, end of message
        }
        if (total_bytes_read >= sizeof(buffer) - 1) {
             // Buffer full, potential error or message too long
             fprintf(stderr, "Error: Received message too long.\n");
             char *response = "ERROR,Message too long\n";
             write(client_socket, response, strlen(response));
             close(client_socket);
             exit(EXIT_FAILURE);
        }
    }

    if (bytes_received < 0) {
        perror("read");
        close(client_socket);
        exit(EXIT_FAILURE);
    }
    // Null-terminate the received data
    buffer[total_bytes_read] = '\0';

    // Remove the newline character if present
    char *newline_pos = strchr(buffer, '\n');
    if (newline_pos != NULL) {
        *newline_pos = '\0';
    } else {
         // No newline found, invalid format
         fprintf(stderr, "Error: Received message without newline delimiter.\n");
         char *response = "ERROR,Invalid message format\n";
         write(client_socket, response, strlen(response));
         close(client_socket);
         exit(EXIT_FAILURE);
    }


    // Parse the request string: "operation,number1,number2"
    char *operation = strtok(buffer, ",");
    char *num1_str = strtok(NULL, ",");
    char *num2_str = strtok(NULL, ",");

    char response[BUFFER_SIZE];

    // Validate parsing and number of arguments
    if (operation == NULL || num1_str == NULL || num2_str == NULL) {
        snprintf(response, sizeof(response), "ERROR,Invalid request format\n");
    } else {
        // Convert number strings to double
        char *endptr1, *endptr2;
        double num1 = strtod(num1_str, &endptr1);
        double num2 = strtod(num2_str, &endptr2);

        // Check if conversion was successful and entire string was consumed
        if (*endptr1 != '\0' || *endptr2 != '\0') {
             snprintf(response, sizeof(response), "ERROR,Invalid number format\n");
        } else {
            double result;
            // Perform calculation based on operation
            if (strcmp(operation, "add") == 0) {
                result = num1 + num2;
                snprintf(response, sizeof(response), "SUCCESS,%.2f\n", result); // Format result to 2 decimal places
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

    // Send the response back to the client
    write(client_socket, response, strlen(response));

    // Close the client socket
    close(client_socket);

    // Child process exits
    exit(EXIT_SUCCESS);
}

int main() {
    int server_fd, new_socket;
    struct sockaddr_in address;
    int opt = 1;
    int addrlen = sizeof(address);
    struct sigaction sa;


    sa.sa_handler = sigchld_handler; // Set the handler function
    sigemptyset(&sa.sa_mask); 
    sa.sa_flags = SA_RESTART; 
    if (sigaction(SIGCHLD, &sa, NULL) == -1) {
        perror("sigaction");
        exit(EXIT_FAILURE);
    }

    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
        perror("socket failed");
        exit(EXIT_FAILURE);
    }

    // Forcefully attach socket to the port 8080 (helps with restarting server quickly)
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR | SO_REUSEPORT, &opt, sizeof(opt)) == -1) {
        perror("setsockopt");
        exit(EXIT_FAILURE);
    }

    address.sin_family = AF_INET; // IPv4
    address.sin_addr.s_addr = INADDR_ANY; 
    address.sin_port = htons(PORT); 

    // Bind the socket to the specified IP and port
    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) == -1) {
        perror("bind failed");
        exit(EXIT_FAILURE);
    }

    // Listen for incoming connections
    if (listen(server_fd, 10) == -1) { // 10 is the maximum length of the queue of pending connections
        perror("listen");
        exit(EXIT_FAILURE);
    }
    // --- End Socket Creation and Setup ---

    printf("Server listening on port %d\n", PORT);

    // --- Main Server Loop (Accepting Connections and Forking) ---
    while (1) {
        // Accept a new connection
        if ((new_socket = accept(server_fd, (struct sockaddr )&address, (socklen_t)&addrlen)) == -1) {
            if (errno == EINTR) {
                continue;
            }
            perror("accept");
            continue; // Continue the loop on accept error
        }

        printf("Accepted connection from %s:%d\n", inet_ntoa(address.sin_addr), ntohs(address.sin_port));

        // Fork a child process to handle the client
        pid_t pid = fork();

        if (pid < 0) {
            // Fork failed
            perror("fork failed");
            close(new_socket); 
        } else if (pid == 0) { // Child process
            // Close the server socket in the child process
            close(server_fd); 
            // Handle the client connection
            handle_client(new_socket);
        } else {
            // Parent process
            // Close the client socket in the parent process and continue to accept new connections
            close(new_socket); 
        }
    }

    close(server_fd);
    return 0;
}