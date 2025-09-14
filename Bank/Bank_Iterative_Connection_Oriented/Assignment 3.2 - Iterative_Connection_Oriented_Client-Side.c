// Client - Conceptual Algorithm :

// Ask the user to input the server’s IP address
// Create a TCP socket to initiate connection
// Set up the server’s address details (IP and port)
// Connect to the server using the socket
// Loop to interact with the server continuously
// → Show a menu of options to the user
// → Get the user’s choice and required input
// → Format the input into a request message
// → Send the request to the server
// → Wait for and receive the response
// → Display the response to the user
// → Repeat the process until user chooses to exit
// Close the socket connection after exiting

// linux_tcp_client.c

#include <stdio.h>      // Standard input/output library
#include <stdlib.h>     // Standard library for general utilities
#include <string.h>     // String manipulation functions
#include <unistd.h>     // POSIX operating system API (for close function)
#include <sys/socket.h> // Socket-related functions and structures
#include <netinet/in.h> // Internet protocol family addresses
#include <arpa/inet.h>    // Functions for manipulating IP addresses

#define PORT 12345            // Define the port number for communication
#define BUFFER_SIZE 1024     // Define the size of the buffer for data

// Function to clear the input buffer (to handle leftover characters from scanf)
void clear_input_buffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}

int main() {
    int client_sockfd;  // Socket descriptor for the client (int on Linux)
    struct sockaddr_in server_addr;   // Structure to hold server address information
    char buffer[BUFFER_SIZE];    // Buffer to store data
    char server_ip[20];    // Buffer to store the server IP address

    // Get server IP from the user
    printf("Enter the server IP address: ");
    fgets(server_ip, sizeof(server_ip), stdin);
    server_ip[strcspn(server_ip, "\n")] = '\0'; // Remove trailing newline

    // Create TCP socket (SOCK_STREAM for TCP)
    // On Linux, socket creation returns -1 on error
    if ((client_sockfd = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
        perror("Socket creation failed"); // Use perror for system errors
        return 1;
    }

    // Configure server address structure
    memset(&server_addr, 0, sizeof(server_addr));  // Initialize to zero
    server_addr.sin_family = AF_INET;   // Set address family to IPv4
    server_addr.sin_port = htons(PORT);   // Set the port (htons converts host byte order to network byte order)

    // Convert IP address from string to binary form
    // Using inet_pton for better compatibility and IPv6 support
    if (inet_pton(AF_INET, server_ip, &server_addr.sin_addr) <= 0) {
        perror("Invalid address/ Address not supported"); // Use perror for system errors
        close(client_sockfd); // Use close on Linux
        return 1;
    }

    // Connect to the server
    // On Linux, connect returns -1 on error
    if (connect(client_sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1) {
        perror("Connection failed"); // Use perror for system errors
        close(client_sockfd); // Use close on Linux
        return 1;
    }

    printf("Connected to server at %s:%d\n", server_ip, PORT);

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
                close(client_sockfd); // Use close on Linux
                return 0;

            default:
                printf("Invalid choice.\n");
                continue;
        }

        // Send request to the server
        // On Linux, send returns -1 on error
        if (send(client_sockfd, request, strlen(request), 0) == -1) {
            perror("Send failed");
            close(client_sockfd);
            return 1;
        }

        // Receive response from the server
        // On Linux, recv returns -1 on error, 0 if connection closed
        int n = recv(client_sockfd, response, BUFFER_SIZE - 1, 0);
        if (n < 0) {
            perror("Receive failed");
            close(client_sockfd);
            return 1;
        } else if (n == 0) {
            printf("Server closed connection.\n");
            close(client_sockfd);
            return 1;
        } else {
            response[n] = '\0';   // Null-terminate the response
            printf("Server: %s\n", response);
        }
    }

    close(client_sockfd); // Close the client socket
    return 0;
}
