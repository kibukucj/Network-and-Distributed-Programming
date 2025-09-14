#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>
#include <errno.h>

#define PORT 8081
#define BUFFER_SIZE 1024

void sigchld_handler(int s) {
    int saved_errno = errno;
    while (waitpid(-1, NULL, WNOHANG) > 0);
    errno = saved_errno;
}

void handle_request(char *request, struct sockaddr_in client_addr, int sockfd) {
    char response[BUFFER_SIZE];

    // Remove trailing newline
    char *newline = strchr(request, '\n');
    if (newline) *newline = '\0';

    char *operation = strtok(request, ",");
    char *num1_str = strtok(NULL, ",");
    char *num2_str = strtok(NULL, ",");

    if (!operation || !num1_str || !num2_str) {
        snprintf(response, sizeof(response), "ERROR,Invalid request format\n");
    } else {
        char *end1, *end2;
        double num1 = strtod(num1_str, &end1);
        double num2 = strtod(num2_str, &end2);

        if (*end1 != '\0' || *end2 != '\0') {
            snprintf(response, sizeof(response), "ERROR,Invalid number format\n");
        } else {
            double result;
            if (strcmp(operation, "add") == 0) {
                result = num1 + num2;
                snprintf(response, sizeof(response), "SUCCESS,%.2f\n", result);
            } else if (strcmp(operation, "subtract") == 0) {
                result = num1 - num2;
                snprintf(response, sizeof(response), "SUCCESS,%.2f\n", result);
            } else if (strcmp(operation, "multiply") == 0) {
                result = num1 * num2;
                snprintf(response, sizeof(response), "SUCCESS,%.2f\n", result);
            } else if (strcmp(operation, "divide") == 0) {
                if (num2 == 0) {
                    snprintf(response, sizeof(response), "ERROR,Division by zero\n");
                } else {
                    result = num1 / num2;
                    snprintf(response, sizeof(response), "SUCCESS,%.2f\n", result);
                }
            } else {
                snprintf(response, sizeof(response), "ERROR,Unknown operation\n");
            }
        }
    }

    sendto(sockfd, response, strlen(response), 0, (struct sockaddr *)&client_addr, sizeof(client_addr));
    exit(EXIT_SUCCESS);
}

int main() {
    int sockfd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t addr_len = sizeof(client_addr);
    char buffer[BUFFER_SIZE];

    struct sigaction sa;
    sa.sa_handler = sigchld_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    sigaction(SIGCHLD, &sa, NULL);

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("socket failed");
        exit(EXIT_FAILURE);
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if (bind(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind failed");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    printf("UDP Server (using processes) running on port %d\n", PORT);

    while (1) {
        ssize_t n = recvfrom(sockfd, buffer, BUFFER_SIZE - 1, 0,
                             (struct sockaddr *)&client_addr, &addr_len);
        if (n < 0) {
            perror("recvfrom failed");
            continue;
        }
        buffer[n] = '\0';

        pid_t pid = fork();
        if (pid == 0) {
            // In child process
            handle_request(buffer, client_addr, sockfd);
        }
    }

    close(sockfd);
    return 0;
}
