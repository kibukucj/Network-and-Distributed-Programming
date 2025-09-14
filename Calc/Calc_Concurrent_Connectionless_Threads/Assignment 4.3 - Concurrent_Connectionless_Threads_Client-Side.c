#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080
#define MAXLINE 1024

int main() {
    int sockfd;
    struct sockaddr_in servaddr;
    char buffer[MAXLINE];

    // Create UDP socket
    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(PORT);
    servaddr.sin_addr.s_addr = INADDR_ANY; // Use inet_pton() if targeting remote server

    socklen_t len = sizeof(servaddr);

    printf("Client 1 started. Type calculations (e.g. 5 + 3) or 'exit' to quit.\n");

    while (1) {
        printf("\nEnter calculation: "); 
        fgets(buffer, MAXLINE, stdin);
        buffer[strcspn(buffer, "\n")] = '\0';  // Remove newline

        // Send input to server
        sendto(sockfd, buffer, strlen(buffer), 0, (const struct sockaddr *)&servaddr, sizeof(servaddr));

        if (strcmp(buffer, "exit") == 0) {
            printf("Exiting client.\n");
            break;
        }

        // Receive result from server
        int n = recvfrom(sockfd, buffer, MAXLINE, 0, (struct sockaddr *)&servaddr, &len);
        buffer[n] = '\0';

        printf("Server response: %s\n", buffer);
    }

    close(sockfd);
    return 0;
}
