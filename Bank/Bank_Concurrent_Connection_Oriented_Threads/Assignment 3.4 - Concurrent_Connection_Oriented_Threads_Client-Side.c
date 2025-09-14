#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>

#define PORT 12345
#define BUFFER_SIZE 1024

void clear_input_buffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}

int main() {
    int sockfd;
    struct sockaddr_in server_addr;
    char buffer[BUFFER_SIZE];
    char server_ip[20] = "127.0.0.1";

    // Create socket
    if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("Socket creation failed");
        return 1;
    }

    // Set up server address
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = inet_addr(server_ip);

    // Connect to server
    if (connect(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("Connection failed");
        close(sockfd);
        return 1;
    }

    printf("Connected to the server on port %d.\n", PORT);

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
        if (scanf("%d", &choice) != 1) {
            printf("Invalid input\n");
            clear_input_buffer();
            continue;
        }
        clear_input_buffer();

        char request[BUFFER_SIZE] = {0};
        char response[BUFFER_SIZE] = {0};

        switch (choice) {
            case 1: {
                char name[50], national_id[20], account_type[10];
                double initial_deposit;

                printf("Enter Name: ");
                fgets(name, sizeof(name), stdin);
                name[strcspn(name, "\n")] = '\0';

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
            case 2: {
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
            case 3: {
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
            case 4: {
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
            case 5: {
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
            case 6: {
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
            case 7:
                printf("Exiting client...\n");
                close(sockfd);
                return 0;
            default:
                printf("Invalid choice.\n");
                continue;
        }

        send(sockfd, request, strlen(request), 0);

        int n = recv(sockfd, response, BUFFER_SIZE, 0);
        if (n < 0) {
            perror("recv failed");
        } else {
            response[n] = '\0';
            printf("Server: %s\n", response);
        }
    }

    close(sockfd);
    return 0;
}
