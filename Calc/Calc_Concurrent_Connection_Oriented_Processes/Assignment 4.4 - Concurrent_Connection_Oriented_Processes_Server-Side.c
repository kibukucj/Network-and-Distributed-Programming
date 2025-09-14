/* 
1. Create a socket and configure it.
2. Bind the socket to an address and port.
3. Put the socket in passive listening mode.
Loop indefinitely:
4. Accept a connection from a client.
5. Fork a new process to handle the client.
In the child process:
    5.1. Close its copy of the listening socket.
    REPEAT:
        5.2. Read data from the client's dedicated socket.
        5.3. Decode the request.
        5.4. Execute the request (e.g., "add,1,2") by calling process_request().
        5.5. Formulate and send the response back to the client.
    UNTIL: If the client's message was "QUIT", break the loop.
In the parent process: 
    6.1. Close its copy of the newly accepted client socket.
    6.2. Continue listening for new connections.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/wait.h> 
#include <signal.h>   
#include <errno.h>

#define PORT 8080
#define BUFFER_SIZE 1024
#define MESSAGE_DELIMITER ';' // Delimiter for the end of a complete message

// Helper function to find and null-terminate at the message delimiter
char* find_and_terminate_message(char *buffer, int current_len) {
    for (int i = 0; i < current_len; i++) {
        if (buffer[i] == MESSAGE_DELIMITER) {
            buffer[i] = '\0'; // Null-terminate at the delimiter
            return &buffer[i + 1]; // Return pointer to char after delimiter
        }
    }
    return NULL;
}

// Handle a complete client request and generate response
// Returns 1 if client sent "QUIT", 0 otherwise
int process_request(char *request, char *response) {
    // Make a copy of the request because strtok modifies the string
    char request_copy[BUFFER_SIZE];
    strncpy(request_copy, request, BUFFER_SIZE - 1);
    request_copy[BUFFER_SIZE - 1] = '\0'; // Ensure null termination

    // Check for "QUIT;" command
    if (strcmp(request_copy, "QUIT") == 0) {
        snprintf(response, BUFFER_SIZE, "GOODBYE%c", MESSAGE_DELIMITER);
        return 1; // Indicate that client wants to quit
    }

    // Arguments are delimited by commas
    char *operation = strtok(request_copy, ",");
    char *num1_str = strtok(NULL, ",");
    char *num2_str = strtok(NULL, ",");

    if (!operation || !num1_str || !num2_str) {
        snprintf(response, BUFFER_SIZE, "ERROR,Invalid request format%c", MESSAGE_DELIMITER);
        return 0;
    }

    char *endptr1, *endptr2;
    double num1 = strtod(num1_str, &endptr1);
    double num2 = strtod(num2_str, &endptr2);

    // Check if strtod converted the entire string (i.e., no junk characters after the number)
    if (*endptr1 != '\0' || *endptr2 != '\0') {
        snprintf(response, BUFFER_SIZE, "ERROR,Invalid number format%c", MESSAGE_DELIMITER);
        return 0;
    }

    if (strcmp(operation, "add") == 0) {
        snprintf(response, BUFFER_SIZE, "SUCCESS,%.2f%c", add(num1,num2), MESSAGE_DELIMITER);
    } else if (strcmp(operation, "subtract") == 0) {
        snprintf(response, BUFFER_SIZE, "SUCCESS,%.2f%c", subtract(num1,num2), MESSAGE_DELIMITER);
    } else if (strcmp(operation, "multiply") == 0) {
        snprintf(response, BUFFER_SIZE, "SUCCESS,%.2f%c", multiply(num1,num2), MESSAGE_DELIMITER);
    } else if (strcmp(operation, "divide") == 0) {
        if (num2 == 0) {
            snprintf(response, BUFFER_SIZE, "ERROR,Division by zero%c", MESSAGE_DELIMITER);
        } else {
            snprintf(response, BUFFER_SIZE, "SUCCESS,%.2f%c", divide(num1,num2), MESSAGE_DELIMITER);
        }
    } else {
        snprintf(response, BUFFER_SIZE, "ERROR,Unknown operation%c", MESSAGE_DELIMITER);
    }
    return 0;
}

// Signal handler for SIGCHLD to prevent zombie processes
void sigchld_handler(int s) {
    int saved_errno = errno;
    while(waitpid(-1, NULL, WNOHANG) > 0);
    errno = saved_errno;
}

int main() {
    int server_fd, client_socket; 
    struct sockaddr_in address;
    socklen_t addrlen = sizeof(address);
    pid_t pid; 

    // Set up SIGCHLD handler
    struct sigaction sa;
    sa.sa_handler = sigchld_handler; // Reap all dead processes
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART | SA_NOCLDWAIT; 
                                           
    if (sigaction(SIGCHLD, &sa, NULL) == -1) {
        perror("sigaction");
        exit(EXIT_FAILURE);
    }


    // Create server socket
    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
        perror("socket failed");
        exit(EXIT_FAILURE);
    }

    // Allow immediate reuse
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) == -1) {
        perror("bind failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    if (listen(server_fd, 10) == -1) {
        perror("listen failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    printf("Forking server listening on port %d...\n", PORT);

    while (1) {
        // Parent process accepts new connections
        client_socket = accept(server_fd, (struct sockaddr *)&address, &addrlen);
        if (client_socket == -1) {
            perror("accept failed");
            // If accept is interrupted by a signal, just continue
            if (errno == EINTR) continue;
            // For other errors, break and exit
            break;
        }

        printf("New connection accepted: socket %d\n", client_socket);

        pid = fork(); // Create a child process

        if (pid == -1) { // Fork failed
            perror("fork failed");
            close(client_socket); // Close the client socket in parent
            continue; // Try accepting next connection
        }

        if (pid == 0) { // Child process
            close(server_fd); // Child doesn't need the listening socket

            char client_buffer[BUFFER_SIZE];
            int current_len = 0;
            char response[BUFFER_SIZE];
            ssize_t bytes_read;
            char *message_end_ptr;
            int quit_requested = 0;

            // Loop to handle multiple requests from this client
            while (1) {
                // Read data into the buffer, appending to existing data
                bytes_read = recv(client_socket, client_buffer + current_len, BUFFER_SIZE - 1 - current_len, 0);

                if (bytes_read <= 0) {
                    // Client disconnected or error
                    if (bytes_read == 0) {
                        printf("Client %d disconnected gracefully.\n", client_socket);
                    } else {
                        perror("recv error");
                    }
                    break; // Exit loop, child will terminate
                }

                current_len += bytes_read;
                client_buffer[current_len] = '\0'; // Null-terminate received data

                // Attempt to process a single complete message
                message_end_ptr = find_and_terminate_message(client_buffer, current_len);

                if (message_end_ptr != NULL) {
                    // Complete message received
                    quit_requested = process_request(client_buffer, response);
                    send(client_socket, response, strlen(response), 0);

                    // Clear buffer after processing for simplicity in this model
                    // Any data after the first message is discarded.
                    current_len = 0;
                } else if (current_len >= BUFFER_SIZE - 1) {
                    // Buffer full without delimiter, likely a malformed or too long message
                    fprintf(stderr, "Client %d sent too large a message or missing delimiter. Closing connection.\n", client_socket);
                    snprintf(response, BUFFER_SIZE, "ERROR,Message too long or missing delimiter%c", MESSAGE_DELIMITER);
                    send(client_socket, response, strlen(response), 0);
                    quit_requested = 1; // Treat as a reason to quit
                }
                // If message_end_ptr is NULL and buffer is not full, it means
                // we've received a partial message, and we wait for more data.

                if (quit_requested) {
                    break; // Exit loop, child will terminate
                }
            } // End of client communication loop in child

            close(client_socket); // Close client socket in child
            exit(0); // Child process exits
        } else { // Parent process
            close(client_socket); // Parent doesn't need the client socket (child has its own copy)
        }
    } // End of main server accept loop

    close(server_fd); // Close listening socket on server shutdown
    return 0;
}