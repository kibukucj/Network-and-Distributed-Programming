#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <ctype.h>

#define SERVER_PORT 8080
#define BUFFER_SIZE 1024
#define SERVER_IP "192.168.0.109" // Server IP address

void trim_newline(char *str) {
    size_t len = strlen(str);
    if (len == 0) return;
    if (str[len - 1] == '\n') str[len - 1] = '\0';
}

void to_lowercase(char *str) {
    for (int i = 0; str[i]; i++) {
        str[i] = tolower((unsigned char)str[i]);
    }
}

int main() {
    int sockfd;
    struct sockaddr_in server_addr;
    char buffer[BUFFER_SIZE], response[BUFFER_SIZE];
    socklen_t addr_len = sizeof(server_addr);

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("[-] Socket creation failed");
        exit(EXIT_FAILURE);
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(SERVER_PORT);

    if (inet_pton(AF_INET, SERVER_IP, &server_addr.sin_addr) <= 0) {
        perror("[-] Invalid server address");
        exit(EXIT_FAILURE);
    }

    printf("UDP Banking Client started.\n");
    printf(
    "Enter commands using the format: COMMAND;param1;param2;...;\n"
    "Each command and its parameters must be separated by semicolons ';' and end with a semicolon.\n"
    "Bank Operation Protocol Format:\n"
    "  OPEN_ACCOUNT;name;id;account_type;initial_deposit;pin;\n"
    "  DEPOSIT;account_no;amount;\n"
    "  WITHDRAW;account_no;pin;amount;\n"
    "  CHECK_BALANCE;account_no;pin;\n"
    "  CLOSE_ACCOUNT;account_no;pin;\n"
    "Type 'quit;' to exit.\n"
);


    while (1) {
        printf(">> ");
        fflush(stdout);
        if (!fgets(buffer, sizeof(buffer), stdin)) break;

        trim_newline(buffer);

        if (strlen(buffer) == 0 || buffer[strlen(buffer) - 1] != ';') {
            printf("[-] Command must end with a semicolon (;)\n");
            continue;
        }

        // Remove the semicolon for transmission
        buffer[strlen(buffer) - 1] = '\0';

        char lower_buffer[BUFFER_SIZE];
        strncpy(lower_buffer, buffer, BUFFER_SIZE);
        to_lowercase(lower_buffer);

        if (strcmp(lower_buffer, "quit") == 0) break;

        sendto(sockfd, buffer, strlen(buffer), 0, (struct sockaddr *)&server_addr, addr_len);

        int bytes_received = recvfrom(sockfd, response, sizeof(response) - 1, 0,
                                      (struct sockaddr *)&server_addr, &addr_len);
        if (bytes_received < 0) {
            perror("[-] Failed to receive response");
            continue;
        }

        response[bytes_received] = '\0';
        printf("[Server] %s\n", response);
    }

    close(sockfd);
    printf("Client exited.\n");
    return 0;
}
