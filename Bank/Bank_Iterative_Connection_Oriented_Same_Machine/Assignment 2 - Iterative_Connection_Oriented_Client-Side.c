#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>             // for close()
#include <arpa/inet.h>          // for inet_addr
#include <sys/socket.h>         // for socket functions
#include <netinet/in.h>         // for sockaddr_in
#include <errno.h>

#define SERVER_IP "127.0.0.1"
#define PORT 12345
#define BUFFER_SIZE 2048

// Function to send a message to the server and receive a response
int send_receive(int sock, const char *message, char *response, int response_size) {
    if (send(sock, message, strlen(message), 0) < 0) {
        perror("Send failed");
        return -1;
    }

    int bytes_received = recv(sock, response, response_size - 1, 0);
    if (bytes_received < 0) {
        perror("Receive failed");
        return -1;
    } else if (bytes_received == 0) {
        printf("Connection closed by server.\n");
        return -1;
    }

    response[bytes_received] = '\0';
    return 0;
}

int main() {
    int sock;
    struct sockaddr_in server_addr;
    char buffer[BUFFER_SIZE], response[BUFFER_SIZE];
    int choice;
    char name[50], national_id[20], account_type[10], account_number_input[15], search_name_input[50];
    int pin;
    double amount, initial_deposit;

    // Create socket
    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("Socket creation failed");
        return 1;
    }
    printf("Socket created.\n");

    // Setup server address
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = inet_addr(SERVER_IP);

    // Connect to server
    printf("Connecting to server...\n");
    if (connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("Connect failed");
        close(sock);
        return 1;
    }
    printf("Connected to server.\n");

    // Main menu loop
    do {
        printf("\nOnline Banking Application\n");
        printf("1. Open Account\n");
        printf("2. Close Account\n");
        printf("3. Withdraw\n");
        printf("4. Deposit\n");
        printf("5. Check Balance\n");
        printf("6. View Statement\n");
        printf("7. Search Account by Number\n");
        printf("8. Search Accounts by Name\n");
        printf("9. Exit\n");
        printf("Enter your choice: ");
        scanf("%d", &choice);
        while (getchar() != '\n');

        memset(buffer, 0, BUFFER_SIZE);
        memset(response, 0, BUFFER_SIZE);

        switch (choice) {
            case 1:
                printf("Enter Name: ");
                fgets(name, sizeof(name), stdin);
                name[strcspn(name, "\n")] = 0;

                printf("Enter National ID: ");
                fgets(national_id, sizeof(national_id), stdin);
                national_id[strcspn(national_id, "\n")] = 0;

                printf("Enter Account Type (savings/checking): ");
                fgets(account_type, sizeof(account_type), stdin);
                account_type[strcspn(account_type, "\n")] = 0;

                printf("Enter Initial Deposit (minimum 1000): ");
                if (scanf("%lf", &initial_deposit) == 1) {
                    while (getchar() != '\n');
                    snprintf(buffer, sizeof(buffer), "OPEN_ACCOUNT|%s|%s|%s|%.2f", name, national_id, account_type, initial_deposit);
                    if (send_receive(sock, buffer, response, BUFFER_SIZE) == 0) {
                        printf("Server response: %s\n", response);
                    }
                } else {
                    printf("Invalid input for deposit.\n");
                    while (getchar() != '\n');
                }
                break;

            case 2:
                printf("Enter Account Number to Close: ");
                fgets(account_number_input, sizeof(account_number_input), stdin);
                account_number_input[strcspn(account_number_input, "\n")] = 0;

                printf("Enter PIN: ");
                if (scanf("%d", &pin) == 1) {
                    while (getchar() != '\n');
                    snprintf(buffer, sizeof(buffer), "CLOSE_ACCOUNT|%s|%d", account_number_input, pin);
                    if (send_receive(sock, buffer, response, BUFFER_SIZE) == 0) {
                        printf("Server response: %s\n", response);
                    }
                } else {
                    printf("Invalid input for PIN.\n");
                    while (getchar() != '\n');
                }
                break;

            case 3:
                printf("Enter Account Number: ");
                fgets(account_number_input, sizeof(account_number_input), stdin);
                account_number_input[strcspn(account_number_input, "\n")] = 0;

                printf("Enter PIN: ");
                if (scanf("%d", &pin) == 1) {
                    printf("Enter Withdrawal Amount (multiple of 500): ");
                    if (scanf("%lf", &amount) == 1) {
                        while (getchar() != '\n');
                        snprintf(buffer, sizeof(buffer), "WITHDRAW|%s|%d|%.2f", account_number_input, pin, amount);
                        if (send_receive(sock, buffer, response, BUFFER_SIZE) == 0) {
                            printf("Server response: %s\n", response);
                        }
                    } else {
                        printf("Invalid input for withdrawal amount.\n");
                        while (getchar() != '\n');
                    }
                } else {
                    printf("Invalid input for PIN.\n");
                    while (getchar() != '\n');
                }
                break;

            case 4:
                printf("Enter Account Number: ");
                fgets(account_number_input, sizeof(account_number_input), stdin);
                account_number_input[strcspn(account_number_input, "\n")] = 0;

                printf("Enter PIN: ");
                if (scanf("%d", &pin) == 1) {
                    printf("Enter Deposit Amount (minimum 500): ");
                    if (scanf("%lf", &amount) == 1) {
                        while (getchar() != '\n');
                        snprintf(buffer, sizeof(buffer), "DEPOSIT|%s|%d|%.2f", account_number_input, pin, amount);
                        if (send_receive(sock, buffer, response, BUFFER_SIZE) == 0) {
                            printf("Server response: %s\n", response);
                        }
                    } else {
                        printf("Invalid input for deposit amount.\n");
                        while (getchar() != '\n');
                    }
                } else {
                    printf("Invalid input for PIN.\n");
                    while (getchar() != '\n');
                }
                break;

            case 5:
                printf("Enter Account Number: ");
                fgets(account_number_input, sizeof(account_number_input), stdin);
                account_number_input[strcspn(account_number_input, "\n")] = 0;

                printf("Enter PIN: ");
                if (scanf("%d", &pin) == 1) {
                    while (getchar() != '\n');
                    snprintf(buffer, sizeof(buffer), "CHECK_BALANCE|%s|%d", account_number_input, pin);
                    if (send_receive(sock, buffer, response, BUFFER_SIZE) == 0) {
                        printf("Server response: %s\n", response);
                    }
                } else {
                    printf("Invalid input for PIN.\n");
                    while (getchar() != '\n');
                }
                break;

            case 6:
                printf("Enter Account Number: ");
                fgets(account_number_input, sizeof(account_number_input), stdin);
                account_number_input[strcspn(account_number_input, "\n")] = 0;

                printf("Enter PIN: ");
                if (scanf("%d", &pin) == 1) {
                    while (getchar() != '\n');
                    snprintf(buffer, sizeof(buffer), "STATEMENT|%s|%d", account_number_input, pin);
                    if (send_receive(sock, buffer, response, BUFFER_SIZE) == 0) {
                        printf("Server response:\n%s\n", response);
                    }
                } else {
                    printf("Invalid input for PIN.\n");
                    while (getchar() != '\n');
                }
                break;

            case 7:
                printf("Enter Account Number to Search: ");
                fgets(account_number_input, sizeof(account_number_input), stdin);
                account_number_input[strcspn(account_number_input, "\n")] = 0;
                snprintf(buffer, sizeof(buffer), "SEARCH_ACCOUNT_NUMBER|%s", account_number_input);
                if (send_receive(sock, buffer, response, BUFFER_SIZE) == 0) {
                    printf("Server response: %s\n", response);
                }
                break;

            case 8:
                printf("Enter Name to Search: ");
                fgets(search_name_input, sizeof(search_name_input), stdin);
                search_name_input[strcspn(search_name_input, "\n")] = 0;
                snprintf(buffer, sizeof(buffer), "SEARCH_ACCOUNT_NAME|%s", search_name_input);
                if (send_receive(sock, buffer, response, BUFFER_SIZE) == 0) {
                    printf("Server response:\n%s\n", response);
                }
                break;

            case 9:
                printf("Exiting application.\n");
                break;

            default:
                printf("Invalid choice. Please try again.\n");
        }
    } while (choice != 9);

    // Close socket
    close(sock);
    return 0;
}
