#include <stdio.h>
#include <winsock2.h>
#pragma comment(lib,"ws2_32.lib")

int main() {
    WSADATA wsa;
    SOCKET sock;
    struct sockaddr_in server;
    char message[1024], reply[1024];

    printf("Initializing Winsock...\n");
    WSAStartup(MAKEWORD(2,2), &wsa);

    sock = socket(AF_INET, SOCK_STREAM, 0);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");
    server.sin_family = AF_INET;
    server.sin_port = htons(8888);

    connect(sock, (struct sockaddr*)&server, sizeof(server));
    printf("Connected to server.\n");

    while (1) {
        printf("\nEnter operation (e.g., 10 * 3 or 'exit' to quit): ");
        fgets(message, sizeof(message), stdin);

        if (strncmp(message, "exit", 4) == 0) break;

        printf("Sending: %s", message);
        send(sock, message, strlen(message), 0);

        memset(reply, 0, sizeof(reply));
        recv(sock, reply, sizeof(reply), 0);
        printf("Received: %s\n", reply);
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}
