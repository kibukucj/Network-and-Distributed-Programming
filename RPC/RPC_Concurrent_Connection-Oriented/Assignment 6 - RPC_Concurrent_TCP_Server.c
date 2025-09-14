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


// --- Receive request from socket until ; ---
int get_request(int sock, char* buffer, size_t buffer_len) {
    size_t total = 0;
    ssize_t bytes;
    char ch;
    while (total < buffer_len - 1) {
        bytes = recv(sock, &ch, 1, 0);
        if (bytes <= 0) return -1;
        if (ch == ';') break;
        buffer[total++] = ch;
    }
    buffer[total] = '\0';
    return total;
}

// --- Send response to socket ---
int send_response(int sock, const char* response) {
    size_t len = strlen(response);
    return send(sock, response, len, 0);
}

int main() {
    printf("Starting RPC Server...\n");
    start_rpc_server();  // Defined in server_stub.c
    return 0;
}