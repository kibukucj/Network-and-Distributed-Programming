/*
1. Create a socket and configure it.
2. Bind the socket to an address and port.
3. Put the socket in passive listening mode.
4. Initialize a pollfd array:
    4.1. Add the server socket to the array.
    4.2. Mark all other entries as available (-1).
5. Loop indefinitely:
    5.1. Call poll() to wait for events on the sockets. This call will block until at least one socket is ready.
    5.2. Check the listening socket:
        5.2.1. If the server socket is ready, accept a new connection.
        5.2.2. Add the new client socket to the pollfd array setting its events to POLLIN.
    5.3. Check each client socket:
        5.3.1. If a client socket is ready for reading (POLLIN):
            5.3.1.1. Read data into its buffer.
            5.3.1.2. Decode the request.
            5.3.1.3. Process the request by calling process_request().
            5.3.1.4. Formulate and send the response back to the client.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <poll.h>
#include <errno.h>

#define PORT 8080
#define BUFFER_SIZE 1024
#define MAX_CLIENTS 100
#define MESSAGE_DELIMITER ';' 

// Helper function to find and null-terminate at the message delimiter
char* find_and_terminate_message(char *buffer, int current_len) {
    for (int i = 0; i < current_len; i++) {
        if (buffer[i] == MESSAGE_DELIMITER) {
            buffer[i] = '\0'; 
            return &buffer[i + 1]; 
        }
    }
    return NULL; 
}

// Handle a complete client request and generate response (read, decode, process, formulate response)
int process_request(char *request, char *response) {
    // Make a copy of the request because strtok modifies the string
    char request_copy[BUFFER_SIZE];
    strncpy(request_copy, request, BUFFER_SIZE - 1);
    request_copy[BUFFER_SIZE - 1] = '\0'; 

    // Check for "QUIT;" command
    if (strcmp(request_copy, "QUIT") == 0) {
        snprintf(response, BUFFER_SIZE, "OK, connection terminated%c", MESSAGE_DELIMITER);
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

int main() {
    int server_fd, new_socket;
    struct sockaddr_in address;
    socklen_t addrlen = sizeof(address);

    struct pollfd fds[MAX_CLIENTS];
    char client_buffers[MAX_CLIENTS][BUFFER_SIZE];
    int client_buffer_lens[MAX_CLIENTS]; // To keep track of current data length in buffer

    int nfds = 1; // Start with server socket only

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

    printf("Async server using poll() listening on port %d...\n", PORT);

    // Set up pollfd for the server socket
    fds[0].fd = server_fd;
    fds[0].events = POLLIN;
    int i; 
    for (i = 1; i < MAX_CLIENTS; i++) {
        fds[i].fd = -1; // Mark as available
        client_buffers[i][0] = '\0'; // Clear buffer
        client_buffer_lens[i] = 0;   
    }

    while (1) {
        int poll_count = poll(fds, nfds, -1);
        if (poll_count < 0) {
            perror("poll error");
            break;
        }

        // Check for new connections
        if (fds[0].revents & POLLIN) {
            new_socket = accept(server_fd, (struct sockaddr *)&address, &addrlen);
            if (new_socket == -1) {
                perror("accept failed");
                continue;
            }

            // Add to pollfd array
            int added = 0;
            for (i = 1; i < MAX_CLIENTS; i++) {
                if (fds[i].fd == -1) {
                    fds[i].fd = new_socket;
                    fds[i].events = POLLIN;
                    client_buffers[i][0] = '\0'; // Clear buffer for new client
                    client_buffer_lens[i] = 0;   // Reset length
                    if (i >= nfds) nfds = i + 1;
                    added = 1;
                    printf("New connection: socket %d\n", new_socket);
                    break;
                }
            }
            if (!added) {
                fprintf(stderr, "Too many clients\n");
                close(new_socket);
            }
        }

        // Check existing client sockets
        for (i = 1; i < nfds; i++) {
            if (fds[i].fd != -1 && (fds[i].revents & POLLIN)) {
                int client_fd = fds[i].fd;
                char *current_buffer = client_buffers[i];
                int *current_len = &client_buffer_lens[i];

                // Read data into the buffer, appending to existing data
                ssize_t bytes_read = read(client_fd, current_buffer + *current_len, BUFFER_SIZE - 1 - *current_len);

                if (bytes_read <= 0) {
                    // Client disconnected or error
                    if (bytes_read == 0) {
                        printf("Client %d disconnected gracefully.\n", client_fd);
                    } else {
                        perror("read error");
                    }
                    close(client_fd);
                    fds[i].fd = -1;
                    *current_len = 0; // Reset buffer length
                } else {
                    *current_len += bytes_read;
                    current_buffer[*current_len] = '\0'; // Null-terminate received data

                    char *message_end_ptr;
                    int quit_requested = 0;

                    message_end_ptr = find_and_terminate_message(current_buffer, *current_len);

                    if (message_end_ptr != NULL) {
                        // Complete message received
                        char response[BUFFER_SIZE];
                        quit_requested = process_request(current_buffer, response);
                        send(client_fd, response, strlen(response), 0);
                        *current_len = 0; // Clear buffer after processing
                    } else if (*current_len >= BUFFER_SIZE - 1) {
                        // Buffer full without delimiter, malformed or too long message
                        fprintf(stderr, "Client %d sent too large a message or missing delimiter. Closing connection.\n", client_fd);
                        char err_response[BUFFER_SIZE];
                        snprintf(err_response, BUFFER_SIZE, "ERROR,Message too long or missing delimiter%c", MESSAGE_DELIMITER);
                        send(client_fd, err_response, strlen(err_response), 0);
                        close(client_fd);
                        fds[i].fd = -1;
                        *current_len = 0;
                    }

                    if (quit_requested) {
                        close(client_fd);
                        fds[i].fd = -1;
                        *current_len = 0; // Reset buffer length
                    }
                }
            }
        }
    }

    close(server_fd);
    return 0;
}