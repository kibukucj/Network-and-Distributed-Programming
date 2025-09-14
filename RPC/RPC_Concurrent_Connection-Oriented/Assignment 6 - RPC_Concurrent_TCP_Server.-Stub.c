// server_stub.c
#include "server_stub.h"
#include <string.h>
#include <errno.h>
#include <stdio.h>      // for snprintf, printf
#include <stdlib.h>     // for exit
#include <unistd.h>     // for close, fork
#include <arpa/inet.h>  // for sockaddr_in, inet_ntoa
#include <sys/socket.h> // for socket, bind, listen, accept, recv, send
#include <sys/wait.h>   // for waitpid
#include <signal.h>     // for sigaction

#define PORT 8080
#define BUFFER_SIZE 1024

// --- Handle a parsed request string ---
int handle_request(const char* request, char* response_out, size_t response_size) {
    if (strcmp(request, "QUIT") == 0) {
        snprintf(response_out, response_size, "GOODBYE;");
        return 1;
    }

    char temp[BUFFER_SIZE];
    strncpy(temp, request, BUFFER_SIZE - 1);
    temp[BUFFER_SIZE - 1] = '\0';

    char* op = strtok(temp, ",");
    char* n1 = strtok(NULL, ",");
    char* n2 = strtok(NULL, ",");

    if (!op || !n1 || !n2) {
        snprintf(response_out, response_size, "ERROR,Invalid request format;");
        return 0;
    }

    char *end1, *end2;
    double num1 = strtod(n1, &end1);
    double num2 = strtod(n2, &end2);
    if (*end1 != '\0' || *end2 != '\0') {
        snprintf(response_out, response_size, "ERROR,Invalid number format;");
        return 0;
    }

    double result;
    if (strcmp(op, "add") == 0) {
        result = num1 + num2;
    } else if (strcmp(op, "subtract") == 0) {
        result = num1 - num2;
    } else if (strcmp(op, "multiply") == 0) {
        result = num1 * num2;
    } else if (strcmp(op, "divide") == 0) {
        if (num2 == 0) {
            snprintf(response_out, response_size, "ERROR,Division by zero;");
            return 0;
        }
        result = num1 / num2;
    } else {
        snprintf(response_out, response_size, "ERROR,Unknown operation;");
        return 0;
    }

    sleep(3);
    snprintf(response_out, response_size, "SUCCESS,%.2f;", result);
    return 0;
}

// --- Loop per connected client ---
void handle_client_loop(int client_sock) {
    char request[BUFFER_SIZE];
    char response[BUFFER_SIZE];
    int quit = 0;

    while (!quit) {
        int bytes = get_request(client_sock, request, BUFFER_SIZE);
        if (bytes <= 0) break;

        printf("[CHILD]: Handling request\n");
        quit = handle_request(request, response, BUFFER_SIZE);

        if (send_response(client_sock, response) <= 0) break;
    }

    close(client_sock);
    exit(0);
}


// --- Start TCP server and fork per connection ---
void start_rpc_server() {
    int server_fd, client_sock;
    struct sockaddr_in server_addr, client_addr;
    socklen_t addr_len = sizeof(client_addr);

    struct sigaction sa;
    sa.sa_handler = SIG_IGN; // Let main process handle SIGCHLD
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    sigaction(SIGCHLD, &sa, NULL);

    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("socket failed");
        exit(EXIT_FAILURE);
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    if (listen(server_fd, 10) < 0) {
        perror("listen failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    printf("[Server] Listening on port %d...\n", PORT);

    while (1) {
        printf("[PARENT]: Waiting for connection...\n");
        client_sock = accept(server_fd, (struct sockaddr*)&client_addr, &addr_len);
        printf("[PARENT]: Connection accepted!\n");
        if (client_sock < 0) {
            perror("accept failed");
            continue;
        }

        printf("[PARENT]: Creating Child Process...\n");
        sleep(3);
        if (fork() == 0) {
            close(server_fd);
            handle_client_loop(client_sock);
        }
        close(client_sock);
    }

    close(server_fd);
}
