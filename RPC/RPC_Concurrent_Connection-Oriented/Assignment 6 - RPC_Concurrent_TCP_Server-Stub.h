#ifndef SERVER_STUB_H
#define SERVER_STUB_H

#include <stddef.h>  // for size_t

// Starts the RPC server (defined in server_stub.c)
void start_rpc_server(void);

// Reads a complete request from a client socket (until ';')
int get_request(int sock, char* buffer, size_t buffer_len);

// Sends a response string to a client socket
int send_response(int sock, const char* response);

// Client loop is defined in server.c
void handle_client_loop(int client_sock);

int handle_request(const char* request, char* response_out, size_t response_size);

#endif // SERVER_STUB_H
