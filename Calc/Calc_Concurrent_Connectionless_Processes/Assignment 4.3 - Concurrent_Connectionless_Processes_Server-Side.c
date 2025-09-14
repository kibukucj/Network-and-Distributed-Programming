#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>
#include <errno.h> // For errno

#define PORT 12345
#define BUFFER_SIZE 1024

// Signal handler for reaping zombie child processes
void sigchld_handler(int s) {
    int saved_errno = errno; // Save errno to restore it later
    while (waitpid(-1, NULL, WNOHANG) > 0); // Reap all exited children
    errno = saved_errno; // Restore errno
}

// Function to handle each client request in a child process
void handle_request(char *buffer, struct sockaddr_in client_addr, int sockfd) {
    char op[20]; // Increased size for operation string
    double num1, num2; // Changed to double for floating-point numbers
    double result;
    char response[BUFFER_SIZE];

    printf("[CHILD %d] Processing request: '%s' from %s:%d\n",
           getpid(), buffer, inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));

    sleep(15);
    // --- PARSING THE NEW CLIENT INPUT FORMAT ---
    // Expected format: "operation,num1,num2\n"
    char *token;
    char *rest = buffer; // Create a pointer to the rest of the string

    // Get operation
    token = strsep(&rest, ",");
    if (token == NULL) {
        snprintf(response, sizeof(response), "ERROR,Invalid input format\n");
        goto send_response; // Jump to send response and exit
    }
    strncpy(op, token, sizeof(op) - 1);
    op[sizeof(op) - 1] = '\0'; // Ensure null-termination

    // Get first number
    token = strsep(&rest, ",");
    if (token == NULL || sscanf(token, "%lf", &num1) != 1) {
        snprintf(response, sizeof(response), "ERROR,Invalid first number\n");
        goto send_response;
    }

    // Get second number
    token = strsep(&rest, "\n"); // Use '\n' as delimiter for the last part
    if (token == NULL || sscanf(token, "%lf", &num2) != 1) {
        snprintf(response, sizeof(response), "ERROR,Invalid second number\n");
        goto send_response;
    }

    // Perform the operation
    if (strcmp(op, "add") == 0) {
        result = num1 + num2;
        snprintf(response, sizeof(response), "SUCCESS,%.2f\n", result);
    } else if (strcmp(op, "subtract") == 0) {
        result = num1 - num2;
        snprintf(response, sizeof(response), "SUCCESS,%.2f\n", result);
    } else if (strcmp(op, "multiply") == 0) {
        result = num1 * num2;
        snprintf(response, sizeof(response), "SUCCESS,%.2f\n", result);
    } else if (strcmp(op, "divide") == 0) {
        if (num2 == 0) {
            snprintf(response, sizeof(response), "ERROR,Division by zero\n");
        } else {
            result = num1 / num2;
            snprintf(response, sizeof(response), "SUCCESS,%.2f\n", result);
        }
    } else {
        snprintf(response, sizeof(response), "ERROR,Unknown operation\n");
    }

send_response:
    // Send the constructed response back to the client
    sendto(sockfd, response, strlen(response), 0,
           (struct sockaddr *)&client_addr, sizeof(client_addr));

    printf("[CHILD %d] Sent response: '%s'\n", getpid(), response);
    printf("[CHILD %d] Child process finished and exiting.\n", getpid());
    exit(0); // Child process exits after sending the response
}


int main() {
    int sockfd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t addr_len = sizeof(client_addr);
    char buffer[BUFFER_SIZE];

    // Configure signal handler for SIGCHLD
    struct sigaction sa;
    sa.sa_handler = sigchld_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART; // Restart functions interrupted by handler
    sigaction(SIGCHLD, &sa, NULL);

    // Create UDP socket
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("socket failed");
        exit(EXIT_FAILURE);
    }

    // Set SO_REUSEADDR to allow immediate reuse of the port
    int yes = 1;
    if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)) == -1) {
        perror("setsockopt SO_REUSEADDR");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    // Configure server address
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY; // Listen on all available network interfaces
    server_addr.sin_port = htons(PORT); // Set the port number

    // Bind the socket to the server address
    if (bind(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind failed");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    printf("UDP Server listening on port %d...\n", PORT);
    printf("Parent process ID: %d\n", getpid());

    // Main server loop
    while (1) {
        printf("[PARENT %d] Waiting for request...\n", getpid());
        ssize_t n = recvfrom(sockfd, buffer, BUFFER_SIZE - 1, 0,
                             (struct sockaddr *)&client_addr, &addr_len);
        if (n < 0) {
            // Check if recvfrom was interrupted by a signal (e.g., SIGCHLD)
            if (errno == EINTR) {
                printf("[PARENT %d] recvfrom interrupted, retrying...\n", getpid());
                continue; // Retry receiving
            }
            perror("recvfrom failed");
            continue; // Continue waiting for next request
        }
        buffer[n] = '\0'; // Null-terminate the received data

        printf("[PARENT %d] Request received from %s:%d. Spawning child...\n",
               getpid(), inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));

        // Fork a new child process to handle the request
        pid_t pid = fork();
        if (pid == -1) {
            perror("fork failed");
            // If fork fails, inform the client and continue
            char error_response[] = "ERROR,Server busy, please try again.\n";
            sendto(sockfd, error_response, strlen(error_response), 0,
                   (struct sockaddr *)&client_addr, sizeof(client_addr));
            continue;
        } else if (pid == 0) { // Child process
            handle_request(buffer, client_addr, sockfd);
            // handle_request will exit, so no code here will be reached in child
        } else { // Parent process
            // Parent continues the loop to wait for the next request immediately
        }
    }

    // This part is unreachable in an infinite loop server
    close(sockfd);
    return 0;
}