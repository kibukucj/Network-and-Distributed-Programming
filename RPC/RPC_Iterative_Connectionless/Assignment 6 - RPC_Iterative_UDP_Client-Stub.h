#ifndef CLIENT_STUB_H
#define CLIENT_STUB_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 8080
#define BUFFER_SIZE 1024
#define SERVER_IP "127.0.0.1"

// Enum for status
typedef enum {
    RPC_SUCCESS,
    RPC_ERROR
} rpc_status;

// Structure to hold RPC call result
typedef struct {
    rpc_status status;
    union {
        double result;
        char error_message[BUFFER_SIZE];
    } data;
} rpc_response;

// Client-side "local" function prototypes for RPC calls
rpc_response add(double num1, double num2);
rpc_response subtract(double num1, double num2);
rpc_response multiply(double num1, double num2);
rpc_response divide(double num1, double num2);

#endif // CLIENT_STUB_H