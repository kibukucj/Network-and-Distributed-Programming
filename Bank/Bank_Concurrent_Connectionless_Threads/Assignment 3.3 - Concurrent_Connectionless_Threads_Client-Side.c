#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <stdbool.h>
#include <errno.h> // For error checking with timeouts
#include <sys/time.h> // For struct timeval

#include "banking.h" // Include our common message definitions

// Function to consume remaining characters in stdin buffer
void clear_input_buffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

// Function to send request and receive response with timeout
bool send_receive(int sockfd, const struct sockaddr_in *server_addr,
                  const ClientRequest *request, ServerResponse *response) {

    socklen_t server_len = sizeof(*server_addr);

    // Set a timeout for receiving the response
    struct timeval tv;
    tv.tv_sec = 5; // 5 seconds timeout
    tv.tv_usec = 0;
    if (setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, (const char*)&tv, sizeof tv) < 0) {
        perror("Client: Error setting socket timeout");
        return false;
    }

    // Send the request using sendto for UDP
    if (sendto(sockfd, request, sizeof(ClientRequest), 0, (const struct sockaddr *)server_addr, server_len) < 0) {
        perror("Client: sendto failed");
        return false;
    }

    // Receive the response using recvfrom for UDP
    ssize_t n = recvfrom(sockfd, response, sizeof(ServerResponse), 0, (struct sockaddr *)server_addr, &server_len);

    if (n < 0) {
        if (errno == EWOULDBLOCK || errno == EAGAIN) {
            printf("Client: Server response timeout. Please try again.\n");
        } else {
            perror("Client: recvfrom failed");
        }
        return false;
    }
    if (n == 0) {
        printf("Client: Server sent 0 bytes (might have exited unexpectedly). Please try again.\n");
        return false;
    }
    if (n < sizeof(ServerResponse)) {
        fprintf(stderr, "Client: Received malformed response from server (size: %zd bytes, expected: %zu bytes).\n", n, sizeof(ServerResponse));
        return false;
    }

    return true;
}

int main(int argc, char *argv[]) {
    int sockfd;
    struct sockaddr_in server_addr;
    ClientRequest request;
    ServerResponse response;
    char server_ip[INET_ADDRSTRLEN];
    int choice;

    if (argc < 2) {
        fprintf(stderr, "Usage: %s <Server IP Address>\n", argv[0]);
        exit(EXIT_FAILURE);
    }
    strncpy(server_ip, argv[1], INET_ADDRSTRLEN - 1);
    server_ip[INET_ADDRSTRLEN - 1] = '\0';

    // 1. Create UDP socket
    sockfd = socket(AF_INET, SOCK_DGRAM, 0); // SOCK_DGRAM for UDP
    if (sockfd < 0) {
        perror("Client: Socket creation failed");
        exit(EXIT_FAILURE);
    }

    // Set up server address structure
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(SERVER_PORT); // Using SERVER_PORT from banking.h
    if (inet_pton(AF_INET, server_ip, &server_addr.sin_addr) <= 0) {
        fprintf(stderr, "Client: Invalid server IP address: %s\n", server_ip);
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    printf("Client: Ready to send requests to server at %s:%d\n", server_ip, SERVER_PORT);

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
        if (scanf("%d", &choice) != 1) {
            printf("Invalid input. Please enter a number.\n");
            clear_input_buffer();
            continue;
        }
        clear_input_buffer(); // Consume the newline character

        memset(&request, 0, sizeof(ClientRequest)); // Clear request struct before populating

        // For UDP, we need to pass the main server_fd to the request struct
        // so the server's worker thread knows which socket to use for sending response.
        // This is a bit of a hack for UDP, as there's no "connected" socket for each request.
        // The server will use its main listening socket to send responses back.
        // The value here doesn't matter for the client, but it's part of the struct definition.
        request.client_socket_fd_placeholder = 0; // Placeholder, not used by client

        switch (choice) {
            case 1: // Open Account
                request.type = OPEN_ACCOUNT_REQ;
                printf("Enter Name: ");
                fgets(request.name, sizeof(request.name), stdin);
                request.name[strcspn(request.name, "\n")] = 0;

                printf("Enter National ID: ");
                fgets(request.national_id, sizeof(request.national_id), stdin);
                request.national_id[strcspn(request.national_id, "\n")] = 0;

                printf("Enter Account Type (savings/checking): ");
                fgets(request.account_type, sizeof(request.account_type), stdin);
                request.account_type[strcspn(request.account_type, "\n")] = 0;

                printf("Enter Initial Deposit (minimum 1000): ");
                if (scanf("%lf", &request.initial_deposit) != 1) {
                    printf("Invalid input for deposit.\n");
                    clear_input_buffer();
                    continue;
                }
                clear_input_buffer();

                if (send_receive(sockfd, &server_addr, &request, &response)) {
                    if (response.type == ACCOUNT_CREATED_RESP) {
                        printf("%s\n", response.message);
                        printf("Account Number: %s\n", response.account_number);
                        printf("PIN: %d\n", response.pin);
                    } else if (response.type == ERROR_RESP) {
                        printf("%s\n", response.message);
                    }
                }
                break;
            case 2: // Close Account
                request.type = CLOSE_ACCOUNT_REQ;
                printf("Enter Account Number to Close: ");
                fgets(request.account_number, sizeof(request.account_number), stdin);
                request.account_number[strcspn(request.account_number, "\n")] = 0;
                printf("Enter PIN: ");
                if (scanf("%d", &request.pin) != 1) {
                    printf("Invalid input for PIN.\n");
                    clear_input_buffer();
                    continue;
                }
                clear_input_buffer();

                if (send_receive(sockfd, &server_addr, &request, &response)) {
                    if (response.type == SUCCESS_RESP) {
                        printf("%s\n", response.message);
                    } else if (response.type == ERROR_RESP) {
                        printf("%s\n", response.message);
                    }
                }
                break;
            case 3: // Withdraw
                request.type = WITHDRAW_REQ;
                printf("Enter Account Number: ");
                fgets(request.account_number, sizeof(request.account_number), stdin);
                request.account_number[strcspn(request.account_number, "\n")] = 0;
                printf("Enter PIN: ");
                if (scanf("%d", &request.pin) != 1) {
                    printf("Invalid input for PIN.\n");
                    clear_input_buffer();
                    continue;
                }
                printf("Enter Withdrawal Amount (multiple of 500): ");
                if (scanf("%lf", &request.amount) != 1) {
                    printf("Invalid input for withdrawal amount.\n");
                    clear_input_buffer();
                    continue;
                }
                clear_input_buffer();

                if (send_receive(sockfd, &server_addr, &request, &response)) {
                    if (response.type == SUCCESS_RESP) {
                        printf("%s\n", response.message);
                    } else if (response.type == ERROR_RESP) {
                        printf("%s\n", response.message);
                    }
                }
                break;
            case 4: // Deposit
                request.type = DEPOSIT_REQ;
                printf("Enter Account Number: ");
                fgets(request.account_number, sizeof(request.account_number), stdin);
                request.account_number[strcspn(request.account_number, "\n")] = 0;
                printf("Enter PIN: ");
                if (scanf("%d", &request.pin) != 1) {
                    printf("Invalid input for PIN.\n");
                    clear_input_buffer();
                    continue;
                }
                printf("Enter Deposit Amount (minimum 500): ");
                if (scanf("%lf", &request.amount) != 1) {
                    printf("Invalid input for deposit amount.\n");
                    clear_input_buffer();
                    continue;
                }
                clear_input_buffer();

                if (send_receive(sockfd, &server_addr, &request, &response)) {
                    if (response.type == SUCCESS_RESP) {
                        printf("%s\n", response.message);
                    } else if (response.type == ERROR_RESP) {
                        printf("%s\n", response.message);
                    }
                }
                break;
            case 5: // Check Balance
                request.type = CHECK_BALANCE_REQ;
                printf("Enter Account Number: ");
                fgets(request.account_number, sizeof(request.account_number), stdin);
                request.account_number[strcspn(request.account_number, "\n")] = 0;
                printf("Enter PIN: ");
                if (scanf("%d", &request.pin) != 1) {
                    printf("Invalid input for PIN.\n");
                    clear_input_buffer();
                    continue;
                }
                clear_input_buffer();

                if (send_receive(sockfd, &server_addr, &request, &response)) {
                    if (response.type == BALANCE_INFO_RESP) {
                        printf("%s\n", response.message);
                    } else if (response.type == ERROR_RESP) {
                        printf("%s\n", response.message);
                    }
                }
                break;
            case 6: // View Statement
                request.type = VIEW_STATEMENT_REQ;
                printf("Enter Account Number: ");
                fgets(request.account_number, sizeof(request.account_number), stdin);
                request.account_number[strcspn(request.account_number, "\n")] = 0;
                printf("Enter PIN: ");
                if (scanf("%d", &request.pin) != 1) {
                    printf("Invalid input for PIN.\n");
                    clear_input_buffer();
                    continue;
                }
                clear_input_buffer();

                if (send_receive(sockfd, &server_addr, &request, &response)) {
                    if (response.type == STATEMENT_INFO_RESP) {
                        printf("%s\n", response.message);
                        if (response.transaction_count == 0) {
                            printf("No transactions found for this account.\n");
                        } else {
                            for (int i = 0; i < response.transaction_count; i++) {
                                printf("%s: %.2f\n", response.transactions[i].type, response.transactions[i].amount);
                            }
                        }
                    } else if (response.type == ERROR_RESP) {
                        printf("%s\n", response.message);
                    }
                }
                break;
            case 7: // Search Account by Number
                request.type = FIND_ACCOUNT_BY_NUMBER_REQ;
                printf("Enter Account Number to Search: ");
                fgets(request.search_string, sizeof(request.search_string), stdin);
                request.search_string[strcspn(request.search_string, "\n")] = 0;

                if (send_receive(sockfd, &server_addr, &request, &response)) {
                    if (response.type == ACCOUNT_LIST_INFO_RESP) {
                        printf("Account found:\n%s\n", response.found_accounts_details);
                    } else if (response.type == NO_ACCOUNTS_FOUND_RESP) {
                        printf("%s\n", response.message);
                    } else if (response.type == ERROR_RESP) {
                        printf("%s\n", response.message);
                    }
                }
                break;
            case 8: // Search Accounts by Name
                request.type = FIND_ACCOUNTS_BY_NAME_REQ;
                printf("Enter Name to Search: ");
                fgets(request.search_string, sizeof(request.search_string), stdin);
                request.search_string[strcspn(request.search_string, "\n")] = 0;

                if (send_receive(sockfd, &server_addr, &request, &response)) {
                    if (response.type == ACCOUNT_LIST_INFO_RESP) {
                        printf("%s\n", response.found_accounts_details);
                    } else if (response.type == NO_ACCOUNTS_FOUND_RESP) {
                        printf("%s\n", response.message);
                    } else if (response.type == ERROR_RESP) {
                        printf("%s\n", response.message);
                    }
                }
                break;
            case 9: // Exit
                request.type = EXIT_REQ;
                // Send an exit request to the server, though for UDP, the server
                // doesn't typically "close" a connection; it just processes the datagram.
                // This is more for informing the server of client's intent to exit.
                sendto(sockfd, &request, sizeof(ClientRequest), 0, (const struct sockaddr *)&server_addr, sizeof(server_addr));
                printf("Exiting application.\n");
                break;
            default:
                printf("Invalid choice. Please try again.\n");
                break;
        }
    } while (choice != 9);

    close(sockfd);
    return 0;
}