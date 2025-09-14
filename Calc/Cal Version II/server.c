#include <stdio.h>
#include <winsock2.h>
#pragma comment(lib,"ws2_32.lib")

int main() {
    WSADATA wsa;
    SOCKET server_socket, client_socket;
    struct sockaddr_in server, client;
    char buffer[1024], result[256];
    int client_len = sizeof(client);

    printf("Initializing Winsock...\n");
    WSAStartup(MAKEWORD(2,2), &wsa);

    server_socket = socket(AF_INET, SOCK_STREAM, 0);
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(8888);

    bind(server_socket, (struct sockaddr*)&server, sizeof(server));
    listen(server_socket, 3);

    printf("Server listening on port 8888...\n");

    while ((client_socket = accept(server_socket, (struct sockaddr*)&client, &client_len)) != INVALID_SOCKET) {
        printf("Client connected.\n");

        while (1) {
            memset(buffer, 0, sizeof(buffer));
            int recv_size = recv(client_socket, buffer, sizeof(buffer), 0);
            if (recv_size <= 0) break;

            printf("\nReceived request: %s\n", buffer);

            double num1, num2, res;
            char op;
            if (sscanf(buffer, "%lf %c %lf", &num1, &op, &num2) != 3) {
                sprintf(result, "Error: Invalid format. Use e.g., 5 + 3\n");
            } else {
                printf("Parsed: num1 = %.2lf, operator = '%c', num2 = %.2lf\n", num1, op, num2);
                switch(op) {
                    case '+': res = num1 + num2; break;
                    case '-': res = num1 - num2; break;
                    case '*': res = num1 * num2; break;
                    case '/':
                        if (num2 == 0) {
                            sprintf(result, "Error: Division by zero.");
                            send(client_socket, result, strlen(result), 0);
                            continue;
                        }
                        res = num1 / num2; break;
                    default:
                        sprintf(result, "Error: Unsupported operator '%c'", op);
                        send(client_socket, result, strlen(result), 0);
                        continue;
                }
                sprintf(result, "Result: %.2lf", res);
            }

            printf("Sending back: %s\n", result);
            send(client_socket, result, strlen(result), 0);
        }

        printf("Client disconnected.\n");
        closesocket(client_socket);
    }

    closesocket(server_socket);
    WSACleanup();
    return 0;
}
