#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <pthread.h>
#include <time.h>
#include <stdbool.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>

#define PORT 12345
#define MAX_ACCOUNTS 100
#define BUFFER_SIZE 1024
#define DATA_FILE "bank_data.txt"

// ... [Account and Transaction structs remain unchanged]

// [Declare account-related functions, load/save, and request handlers...]

void *handle_client(void *client_sockfd_ptr);
void handle_request(int client_sockfd, char *buffer);

int main() {
    int server_sockfd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);

    load_accounts();

    server_sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_sockfd < 0) {
        perror("socket creation failed");
        exit(EXIT_FAILURE);
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if (bind(server_sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind failed");
        close(server_sockfd);
        exit(EXIT_FAILURE);
    }

    listen(server_sockfd, 5);
    printf("TCP Server running on port %d\n", PORT);

    while (1) {
        int *client_sockfd = malloc(sizeof(int));
        if (!client_sockfd) {
            perror("malloc failed");
            continue;
        }

        *client_sockfd = accept(server_sockfd, (struct sockaddr *)&client_addr, &client_len);
        if (*client_sockfd < 0) {
            perror("accept failed");
            free(client_sockfd);
            continue;
        }

        pthread_t tid;
        if (pthread_create(&tid, NULL, handle_client, client_sockfd) != 0) {
            perror("pthread_create failed");
            close(*client_sockfd);
            free(client_sockfd);
            continue;
        }
        pthread_detach(tid);
    }

    close(server_sockfd);
    return 0;
}

void *handle_client(void *client_sockfd_ptr) {
    int client_sockfd = *((int *)client_sockfd_ptr);
    free(client_sockfd_ptr);

    char buffer[BUFFER_SIZE];
    while (1) {
        int n = recv(client_sockfd, buffer, BUFFER_SIZE, 0);
        if (n < 0) {
            perror("recv failed");
            continue;
        }
        if (n == 0) {
            printf("Client disconnected.\n");
            break;
        }

        buffer[n] = '\0';
        handle_request(client_sockfd, buffer);
    }

    close(client_sockfd);
    return NULL;
}

void handle_request(int client_sockfd, char *buffer) {
    printf("Handling request for socket %d\n", client_sockfd);
    char confirmation[] = "Your request is being handled...\n";
    send(client_sockfd, confirmation, strlen(confirmation), 0);

    char command[20], data[BUFFER_SIZE];
    char response[BUFFER_SIZE] = {0};

    sscanf(buffer, "%s %[^"]", command, data);

    if (strcmp(command, "OPEN") == 0) {
        open_account_server(response, data);
    } else if (strcmp(command, "CLOSE") == 0) {
        close_account_server(response, data);
    } else if (strcmp(command, "DEPOSIT") == 0) {
        deposit_server(response, data);
    } else if (strcmp(command, "WITHDRAW") == 0) {
        withdraw_server(response, data);
    } else if (strcmp(command, "BALANCE") == 0) {
        check_balance_server(response, data);
    } else if (strcmp(command, "STATEMENT") == 0) {
        get_statement_server(response, data);
    } else {
        strcpy(response, "ERROR: Invalid command");
    }

    sleep(15); // simulate delay
    send(client_sockfd, response, strlen(response), 0);
    printf("Sent response: %s\n", response);
}
