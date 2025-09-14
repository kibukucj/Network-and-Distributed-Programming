// windows_udp_client.c

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")     // Links the Winsock library

#define PORT 12345            // Define the port number for communication
#define BUFFER_SIZE 1024     // Define the size of the buffer for data


// Function to clear the input buffer (to handle leftover characters from scanf)
void clear_input_buffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}

int main() {
    WSADATA wsa;   // Structure to hold Winsock startup information
    SOCKET sockfd;  // Socket descriptor
    struct sockaddr_in server_addr;   // Structure to hold server address information  
    char buffer[BUFFER_SIZE];    // Buffer to store data 
    char server_ip[20];    // Buffer to store the server IP address

    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        printf("Failed to initialize Winsock. Error Code: %d\n", WSAGetLastError());
        return 1;
    }

    // Get server IP from the user
    printf("Enter the server IP address: ");
    fgets(server_ip, sizeof(server_ip), stdin);
    server_ip[strcspn(server_ip, "\n")] = '\0';

    // Create UDP socket (SOCK_DGRAM for UDP)
    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) == INVALID_SOCKET) {
        printf("Socket creation failed. Error: %d\n", WSAGetLastError());
        WSACleanup();
        return 1;
    }

    // Configure server address structure
    memset(&server_addr, 0, sizeof(server_addr));  // Initialize to zero
    server_addr.sin_family = AF_INET;   // Set address family to IPv4
    server_addr.sin_port = htons(PORT);   // Set the port (htons converts host byte order to network byte order)
    server_addr.sin_addr.s_addr = inet_addr(server_ip); // Set the server IP address (inet_addr is deprecated, see below)

    // Main loop to interact with the user
    while (1) {
        printf("\nOnline Banking Client\n");
        printf("1. Open Account\n");
        printf("2. Close Account\n");
        printf("3. Deposit\n");
        printf("4. Withdraw\n");
        printf("5. Check Balance\n");
        printf("6. Get Statement\n");
        printf("7. Exit\n");
        printf("Enter your choice: ");

        int choice;
        if (scanf("%d", &choice) != 1) { // Read user choice, validate input
            printf("Invalid input\n");
            clear_input_buffer();    // Clear the buffer to prevent infinite loop
            continue;    // Go back to the beginning of the loop
        }
        clear_input_buffer();   // Clear the buffer after scanf

        char request[BUFFER_SIZE] = {0};  // Buffer to hold the request to send to the server
        char response[BUFFER_SIZE] = {0};  // Buffer to hold the server's response
        int server_len = sizeof(server_addr);  // Length of the server address structure

        switch (choice) {
            case 1: {  // Open Account
                char name[50], national_id[20], account_type[10];
                double initial_deposit;

                printf("Enter Name: ");
                fgets(name, sizeof(name), stdin);
                name[strcspn(name, "\n")] = '\0';   // Remove trailing newline

                printf("Enter National ID: ");
                fgets(national_id, sizeof(national_id), stdin);
                national_id[strcspn(national_id, "\n")] = '\0';

                printf("Enter Account Type (savings/checking): ");
                fgets(account_type, sizeof(account_type), stdin);
                account_type[strcspn(account_type, "\n")] = '\0';

                printf("Enter Initial Deposit (minimum 1000): ");
                if (scanf("%lf", &initial_deposit) != 1) {
                    printf("Invalid amount\n");
                    clear_input_buffer();
                    continue;
                }
                clear_input_buffer();

                sprintf(request, "OPEN %s,%s,%s,%.2lf", name, national_id, account_type, initial_deposit);
                break;
            }

            case 2: { // Close Account
                char account_number[20];
                int pin;

                printf("Enter Account Number: ");
                fgets(account_number, sizeof(account_number), stdin);
                account_number[strcspn(account_number, "\n")] = '\0';

                printf("Enter PIN: ");
                if (scanf("%d", &pin) != 1) {
                    printf("Invalid PIN\n");
                    clear_input_buffer();
                    continue;
                }
                clear_input_buffer();

                sprintf(request, "CLOSE %s,%d", account_number, pin);
                break;
            }

            case 3: {  // Deposit
                char account_number[20];
                int pin;
                double amount;

                printf("Enter Account Number: ");
                fgets(account_number, sizeof(account_number), stdin);
                account_number[strcspn(account_number, "\n")] = '\0';

                printf("Enter PIN: ");
                if (scanf("%d", &pin) != 1) {
                    printf("Invalid PIN\n");
                    clear_input_buffer();
                    continue;
                }
                clear_input_buffer();

                printf("Enter Deposit Amount (minimum 500): ");
                if (scanf("%lf", &amount) != 1) {
                    printf("Invalid amount\n");
                    clear_input_buffer();
                    continue;
                }
                clear_input_buffer();

                sprintf(request, "DEPOSIT %s,%d,%.2lf", account_number, pin, amount);
                break;
            }

            case 4: {  // Withdraw
                char account_number[20];
                int pin;
                double amount;

                printf("Enter Account Number: ");
                fgets(account_number, sizeof(account_number), stdin);
                account_number[strcspn(account_number, "\n")] = '\0';

                printf("Enter PIN: ");
                if (scanf("%d", &pin) != 1) {
                    printf("Invalid PIN\n");
                    clear_input_buffer();
                    continue;
                }
                clear_input_buffer();

                printf("Enter Withdrawal Amount (minimum 500, multiples of 500): ");
                if (scanf("%lf", &amount) != 1) {
                    printf("Invalid amount\n");
                    clear_input_buffer();
                    continue;
                }
                clear_input_buffer();

                sprintf(request, "WITHDRAW %s,%d,%.2lf", account_number, pin, amount);
                break;
            }

            case 5: {   // Check Balance

                char account_number[20];
                int pin;

                printf("Enter Account Number: ");
                fgets(account_number, sizeof(account_number), stdin);
                account_number[strcspn(account_number, "\n")] = '\0';

                printf("Enter PIN: ");
                if (scanf("%d", &pin) != 1) {
                    printf("Invalid PIN\n");
                    clear_input_buffer();
                    continue;
                }
                clear_input_buffer();

                sprintf(request, "BALANCE %s,%d", account_number, pin);
                break;
            }

            case 6: {  // Get Statement
                char account_number[20];
                int pin;

                printf("Enter Account Number: ");
                fgets(account_number, sizeof(account_number), stdin);
                account_number[strcspn(account_number, "\n")] = '\0';

                printf("Enter PIN: ");
                if (scanf("%d", &pin) != 1) {
                    printf("Invalid PIN\n");
                    clear_input_buffer();
                    continue;
                }
                clear_input_buffer();

                sprintf(request, "STATEMENT %s,%d", account_number, pin);
                break;
            }

            case 7: // Exit
                printf("Exiting client...\n");
                closesocket(sockfd);
                WSACleanup();
                return 0;

            default:
                printf("Invalid choice.\n");
                continue;
        }

         // Send request to the server
        sendto(sockfd, request, strlen(request), 0, (struct sockaddr *)&server_addr, server_len);

         // Receive response from the server
        int n = recvfrom(sockfd, response, BUFFER_SIZE, 0, (struct sockaddr *)&server_addr, &server_len);
        if (n == SOCKET_ERROR) {
            printf("Failed to receive response. Error: %d\n", WSAGetLastError());
        } else {
            response[n] = '\0';   // Null-terminate the response
            printf("Server: %s\n", response);
        }
    }

    closesocket(sockfd);
    WSACleanup();
    return 0;
}