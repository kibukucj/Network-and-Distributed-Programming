// ------------------- HEADERS AND DEFINITIONS -------------------

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include "client_stub.h"

#define SERVER_IP "127.0.0.1"
#define SERVER_PORT 8080
#define BUFFER_SIZE 1024
#define DELIMITER ";"

// global variable for > socket file descriptor
static int rpc_sock = -1;

// ------------------- MAIN FUNCTIONS -------------------

// FUNC: if not already created
//       create new socket
//       connect      
int get_rpc_socket() {
    if (rpc_sock != -1) return rpc_sock;

    rpc_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (rpc_sock < 0) {
        perror("Socket creation failed");
        return -1;
    }

    struct sockaddr_in serv_addr;
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(SERVER_PORT);
    if (inet_pton(AF_INET, SERVER_IP, &serv_addr.sin_addr) <= 0) {
        perror("Invalid server IP");
        close(rpc_sock);
        rpc_sock = -1;
        return -1;
    }

    if (connect(rpc_sock, (struct sockaddr*)&serv_addr, sizeof(serv_addr)) < 0) {
        perror("Connection to server failed");
        close(rpc_sock);
        rpc_sock = -1;
        return -1;
    }
    else {
        printf("Connected!");
    }

    return rpc_sock;
}

// FUNC: using socket
//       construct request using inputs (operation, num1, num2)
//       send request
//       receive response

// something

int perform_operation(const char* operation, double a, double b, double* result_out) {
    // get socket
    int sock = get_rpc_socket();
    if (sock == -1) return -1;

    // store request variable
    char request[BUFFER_SIZE];
    snprintf(request, sizeof(request), "%s,%.2f,%.2f%s", operation, a, b, DELIMITER);

    // send request to server
    if (send(sock, request, strlen(request), 0) == -1) {
        perror("send failed");
        return -1;
    } else {
        printf("Request sent!");
    }

    // receive response
    char response[BUFFER_SIZE] = {0};
    int total_bytes_read = 0;
    ssize_t bytes_received;
    char* delimiter_pos = NULL;

    while (total_bytes_read < BUFFER_SIZE - 1) {
        bytes_received = read(sock, response + total_bytes_read, BUFFER_SIZE - 1 - total_bytes_read);
        if (bytes_received <= 0) {
            perror("read failed or connection closed");
            return -1;
        }
        total_bytes_read += bytes_received;
        response[total_bytes_read] = '\0';

        delimiter_pos = strchr(response, DELIMITER[0]);
        if (delimiter_pos) {
            *delimiter_pos = '\0';
            break;
        }
    }

    char* status = strtok(response, ",");
    char* message = strtok(NULL, ",");

    if (status && strcmp(status, "SUCCESS") == 0 && message) {
        *result_out = atof(message);
        return 0;
    } else {
        fprintf(stderr, "RPC Error: %s\n", message ? message : "Unknown");
        return -1;
    }
}

// ------------------- BASIC MATH FUNCTIONS -------------------
int add(double a, double b, double* result_out) {
    return perform_operation("add", a, b, result_out);
}

int subtract(double a, double b, double* result_out) {
    return perform_operation("subtract", a, b, result_out);
}

int multiply(double a, double b, double* result_out) {
    return perform_operation("multiply", a, b, result_out);
}

int divide(double a, double b, double* result_out) {
    return perform_operation("divide", a, b, result_out);
}


// ------------------- CLOSING CONNECTION -------------------

int quit() {
    int sock = get_rpc_socket();
    if (sock == -1) return -1;

    char request[BUFFER_SIZE];
    snprintf(request, sizeof(request), "QUIT%s", DELIMITER);

    if (send(sock, request, strlen(request), 0) == -1) {
        perror("send failed");
        return -1;
    }

    char response[BUFFER_SIZE] = {0};
    int total_bytes_read = 0;
    ssize_t bytes_received;
    char* delimiter_pos = NULL;

    while (total_bytes_read < BUFFER_SIZE - 1) {
        bytes_received = read(sock, response + total_bytes_read, BUFFER_SIZE - 1 - total_bytes_read);
        if (bytes_received <= 0) {
            perror("read failed or connection closed");
            return -1;
        }
        total_bytes_read += bytes_received;
        response[total_bytes_read] = '\0';

        delimiter_pos = strchr(response, DELIMITER[0]);
        if (delimiter_pos) {
            *delimiter_pos = '\0';
            break;
        }
    }

    char* status = strtok(response, ",");
    char* message = strtok(NULL, ",");

    if (status && strcmp(status, "GOODBYE") == 0) {
        printf("Server said: %s\n", message ? message : "Goodbye\n");
    } else {
        fprintf(stderr, "Unexpected response to QUIT: %s\n", response);
    }

    close_rpc_socket();  // Always close connection after quitting
    return 0;
}


// FUNC: close socket
void close_rpc_socket() {
    if (rpc_sock != -1) {
        close(rpc_sock);
        rpc_sock = -1;
    }
}