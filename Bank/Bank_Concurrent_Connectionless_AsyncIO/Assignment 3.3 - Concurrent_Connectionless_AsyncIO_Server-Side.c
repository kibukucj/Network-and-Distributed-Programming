#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <ctype.h>
#include <time.h>
#include <sys/select.h>
#include <fcntl.h>
#include "bank.h"

#define PORT 8080
#define BUFFER_SIZE 1024
#define RESPONSE_SIZE 1024
#define DATA_FILE "accounts.dat"
#define MAX_ARGS 10

void handle_command(const char *cmd, char *response) {
    // Same as your original handle_command
    char cmd_copy[BUFFER_SIZE];
    strncpy(cmd_copy, cmd, sizeof(cmd_copy));
    cmd_copy[sizeof(cmd_copy) - 1] = '\0';

    char *args[MAX_ARGS];
    int argc = 0;

    char *token = strtok(cmd_copy, ";");
    while (token != NULL && argc < MAX_ARGS) {
        while (isspace((unsigned char)*token)) token++;  // left trim
        char *end = token + strlen(token) - 1;
        while (end > token && isspace((unsigned char)*end)) *end-- = '\0'; // right trim

        args[argc++] = token;
        token = strtok(NULL, ";");
    }

    if (argc == 0) {
        snprintf(response, RESPONSE_SIZE, "ERROR: Empty command;\n");
        return;
    }

    for (char *p = args[0]; *p; p++) *p = tolower(*p);

    if (strcmp(args[0], "open_account") == 0) {
        if (argc != 6) {
            snprintf(response, RESPONSE_SIZE, "ERROR: Invalid parameters for open_account;\n");
            return;
        }
        if (!open_account(args[1], args[2], args[3], atof(args[4]), args[5], response)) return;
        save_accounts_to_file(DATA_FILE);
    }
    else if (strcmp(args[0], "close_account") == 0) {
        if (argc != 3) {
            snprintf(response, RESPONSE_SIZE, "ERROR: Invalid parameters for close_account;\n");
            return;
        }
        if (!close_account(args[1], args[2], response)) return;
        save_accounts_to_file(DATA_FILE);
    }
    else if (strcmp(args[0], "deposit") == 0) {
        if (argc != 3) {
            snprintf(response, RESPONSE_SIZE, "ERROR: Invalid parameters for deposit;\n");
            return;
        }
        if (!deposit(args[1], atof(args[2]), response)) return;
        save_accounts_to_file(DATA_FILE);
    }
    else if (strcmp(args[0], "withdraw") == 0) {
        if (argc != 4) {
            snprintf(response, RESPONSE_SIZE, "ERROR: Invalid parameters for withdraw;\n");
            return;
        }
        if (!withdraw(args[1], args[2], atof(args[3]), response)) return;
        save_accounts_to_file(DATA_FILE);
    }
    else if (strcmp(args[0], "check_balance") == 0) {
        if (argc != 3) {
            snprintf(response, RESPONSE_SIZE, "ERROR: Invalid parameters for check_balance;\n");
            return;
        }
        if (!check_balance(args[1], args[2], response)) return;
    }
    else if (strcmp(args[0], "get_statement") == 0) {
        if (argc != 3) {
            snprintf(response, RESPONSE_SIZE, "ERROR: Invalid parameters for get_statement;\n");
            return;
        }
        if (!get_statement(args[1], args[2], response, RESPONSE_SIZE)) return;
    }
    else if (strcmp(args[0], "quit") == 0) {
        snprintf(response, RESPONSE_SIZE, "OK,Goodbye;\n");
        return;
    }
    else {
        snprintf(response, RESPONSE_SIZE, "ERROR: Unknown command;\n");
    }
}

int main() {
    int sockfd;
    char buffer[BUFFER_SIZE];
    char response[RESPONSE_SIZE];
    struct sockaddr_in server_addr, client_addr;
    socklen_t addr_len = sizeof(client_addr);

    load_accounts_from_file(DATA_FILE);

    // Create UDP socket
    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    // Set socket to non-blocking mode
    int flags = fcntl(sockfd, F_GETFL, 0);
    fcntl(sockfd, F_SETFL, flags | O_NONBLOCK);

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if (bind(sockfd, (const struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("Bind failed");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    printf("UDP server (non-blocking, using select) listening on port %d...\n", PORT);

    while (1) {
        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(sockfd, &readfds);
        int maxfd = sockfd;

        // Timeout for select (optional, here set to 1 second)
        struct timeval tv;
        tv.tv_sec = 1;
        tv.tv_usec = 0;

        int activity = select(maxfd + 1, &readfds, NULL, NULL, &tv);

        if (activity < 0) {
            perror("select error");
            break;
        }
        else if (activity == 0) {
            // Timeout: no data, can do other tasks here if needed
            continue;
        }

        if (FD_ISSET(sockfd, &readfds)) {
            ssize_t len = recvfrom(sockfd, buffer, BUFFER_SIZE - 1, 0,
                                   (struct sockaddr *)&client_addr, &addr_len);
            if (len < 0) {
                perror("recvfrom");
                continue;
            }

            buffer[len] = '\0';
            printf("Received from %s:%d -> %s\n",
                   inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port), buffer); 

            handle_command(buffer, response);

            sendto(sockfd, response, strlen(response), 0,
                   (const struct sockaddr *)&client_addr, addr_len);
        }
    }

    save_accounts_to_file(DATA_FILE);
    close(sockfd);
    return 0;
}
