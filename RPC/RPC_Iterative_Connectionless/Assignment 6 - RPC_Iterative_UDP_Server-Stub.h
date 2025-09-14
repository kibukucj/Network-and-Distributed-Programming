#ifndef SERVER_STUB_H
#define SERVER_STUB_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 8080
#define BUFFER_SIZE 1024

// Server procedure declarations (implemented in server.c)
double add_procedure(double num1, double num2);
double subtract_procedure(double num1, double num2);
double multiply_procedure(double num1, double num2);
double divide_procedure(double num1, double num2);

// Server stub function to start the RPC server
void start_rpc_server(void);

#endif // SERVER_STUB_H