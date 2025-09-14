/*
This code implements a connection-oriented iterative server using TCP sockets.

Conceptually, the server algorithm is:

1. Create a socket.
2. Bind the socket to a local address and port.
3. Listen for incoming client connection requests.
4. Enter an infinite loop to:
   a. Accept a new client connection (blocking call).
   b. For the accepted client socket, enter another loop to:
      i. Receive data (requests) from the client.
      ii. Process the received request and prepare a response.
      iii. Send the response back to the client.
      iv. Repeat until the client disconnects or closes the connection.
   c. Close the client socket.
5. Continue to accept the next client connection.

This server handles one client at a time (iterative), and the communication is connection-oriented 
(using TCP). It processes requests sequentially for each connected client before accepting a new connection.

The key socket functions used here:
- socket() to create the server socket
- bind() to assign a port and address
- listen() to mark the socket as passive and ready to accept connections
- accept() to accept an incoming client connection, returning a new socket descriptor for client communication
- recv() and send() to receive and send data over the client socket
- close() to close the client connection socket

The server processes each client’s commands using process_command(), and responds accordingly before 
waiting for the next request from the same client.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>          // for close()
#include <sys/socket.h>      // for socket APIs
#include <netinet/in.h>      // for sockaddr_in
#include <arpa/inet.h>       // for htons(), htonl()
#include <time.h>            // for time functions
#include <stdbool.h>
#include <signal.h>          // for signal()

#define PORT 12345
#define BUFFER_SIZE 2048
#define MAX_ACCOUNTS 100
#define DATA_FILE "bankData.txt"

// ------------------ Function Prototypes ------------------
char* open_account(char name[], char national_id[], char account_type[], double initial_deposit);
char* close_account(char account_number[], int pin);
char* withdraw(char account_number[], int pin, double amount);
char* deposit(char account_number[], int pin, double amount);
char* check_balance(char account_number[], int pin);
char* statement(char account_number[], int pin);
char* find_account_by_number(char search_number[]);
char* find_accounts_by_name(char search_name[]);
void save_accounts();
void load_accounts();
// ------------------ Data Structures ------------------

typedef struct {
    char type[7];
    double amount;
} Transaction;

typedef struct {
    char name[50];
    char national_id[20];
    char account_type[10];
    char* account_number;
    int pin;
    double balance;
    Transaction transactions[5];
    int transaction_count;
} Account;

Account accounts[MAX_ACCOUNTS];
int num_accounts = 0;

// ------------------ Helper Functions ------------------

char* generate_account_number() {
    time_t t;
    srand((unsigned) time(&t));
    long long random_num = time(NULL) + (rand() % 10000);
    char* acc_num = malloc(15);
    if (!acc_num) {
        perror("Memory allocation failed");
        exit(EXIT_FAILURE);
    }
    sprintf(acc_num, "%lld", random_num);
    return acc_num;
}

int generate_pin() {
    return 1000 + (rand() % 9000);
}

// ------------------ Account Operations ------------------

char* open_account(char name[], char national_id[], char account_type[], double initial_deposit) {
    if (initial_deposit < 1000) return strdup("Error: Minimum initial deposit is 1000.");
    if (num_accounts >= MAX_ACCOUNTS) return strdup("Error: Maximum number of accounts reached.");

    Account new_account;
    strcpy(new_account.name, name);
    strcpy(new_account.national_id, national_id);
    strcpy(new_account.account_type, account_type);
    new_account.account_number = generate_account_number();
    new_account.pin = generate_pin();
    new_account.balance = initial_deposit;
    new_account.transaction_count = 0;
    accounts[num_accounts++] = new_account;

    save_accounts();
    char response[100];
    sprintf(response, "Account created successfully! Account Number: %s, PIN: %d", new_account.account_number, new_account.pin);
    return strdup(response);
}

char* close_account(char account_number[], int pin) {
    for (int i = 0; i < num_accounts; i++) {
        if (accounts[i].account_number && strcmp(accounts[i].account_number, account_number) == 0 && accounts[i].pin == pin && accounts[i].balance != -1) {
            accounts[i].balance = -1;
            save_accounts();
            return strdup("Account closed successfully.");
        }
    }
    return strdup("Error: Account not found or incorrect PIN.");
}

char* withdraw(char account_number[], int pin, double amount) {
    for (int i = 0; i < num_accounts; i++) {
        if (accounts[i].account_number && strcmp(accounts[i].account_number, account_number) == 0 && accounts[i].pin == pin && accounts[i].balance != -1) {
            if ((int)amount % 500 != 0) return strdup("Error: Withdrawal amount must be a multiple of 500.");
            if (accounts[i].balance - amount < 1000) return strdup("Error: Insufficient funds. Minimum balance of 1000 must be maintained.");
            accounts[i].balance -= amount;

            Transaction* tx = &accounts[i].transactions[accounts[i].transaction_count < 5 ? accounts[i].transaction_count++ : 4];
            strcpy(tx->type, "withdraw");
            tx->amount = amount;

            if (accounts[i].transaction_count > 5) {
                for (int j = 0; j < 4; j++) {
                    accounts[i].transactions[j] = accounts[i].transactions[j + 1];
                }
            }

            save_accounts();
            char response[100];
            sprintf(response, "Withdrawal of %.2f successful. New balance: %.2f", amount, accounts[i].balance);
            return strdup(response);
        }
    }
    return strdup("Error: Account not found or incorrect PIN.");
}

char* deposit(char account_number[], int pin, double amount) {
    for (int i = 0; i < num_accounts; i++) {
        if (accounts[i].account_number && strcmp(accounts[i].account_number, account_number) == 0 && accounts[i].pin == pin && accounts[i].balance != -1) {
            if (amount < 500) return strdup("Error: Minimum deposit amount is 500.");
            accounts[i].balance += amount;

            Transaction* tx = &accounts[i].transactions[accounts[i].transaction_count < 5 ? accounts[i].transaction_count++ : 4];
            strcpy(tx->type, "deposit");
            tx->amount = amount;

            if (accounts[i].transaction_count > 5) {
                for (int j = 0; j < 4; j++) {
                    accounts[i].transactions[j] = accounts[i].transactions[j + 1];
                }
            }

            save_accounts();
            char response[100];
            sprintf(response, "Deposit of %.2f successful. New balance: %.2f", amount, accounts[i].balance);
            return strdup(response);
        }
    }
    return strdup("Error: Account not found or incorrect PIN.");
}

char* check_balance(char account_number[], int pin) {
    for (int i = 0; i < num_accounts; i++) {
        if (accounts[i].account_number && strcmp(accounts[i].account_number, account_number) == 0 && accounts[i].pin == pin && accounts[i].balance != -1) {
            char response[100];
            sprintf(response, "Current balance: %.2f", accounts[i].balance);
            return strdup(response);
        }
    }
    return strdup("Error: Account not found or incorrect PIN.");
}

char* statement(char account_number[], int pin) {
    for (int i = 0; i < num_accounts; i++) {
        if (accounts[i].account_number && strcmp(accounts[i].account_number, account_number) == 0 && accounts[i].pin == pin && accounts[i].balance != -1) {
            char* response = malloc(500);
            strcpy(response, "Transaction History:\n");
            for (int j = 0; j < accounts[i].transaction_count; j++) {
                char line[50];
                sprintf(line, "%s: %.2f\n", accounts[i].transactions[j].type, accounts[i].transactions[j].amount);
                strcat(response, line);
            }
            return response;
        }
    }
    return strdup("Error: Account not found or incorrect PIN.");
}

char* find_account_by_number(char search_number[]) {
    for (int i = 0; i < num_accounts; i++) {
        if (accounts[i].account_number && strcmp(accounts[i].account_number, search_number) == 0 && accounts[i].balance != -1) {
            char response[200];
            sprintf(response, "Account found - Number: %s, Name: %s, Type: %s, Balance: %.2f",
                accounts[i].account_number, accounts[i].name, accounts[i].account_type, accounts[i].balance);
            return strdup(response);
        }
    }
    return strdup("Account not found.");
}

char* find_accounts_by_name(char search_name[]) {
    char* response = malloc(500);
    strcpy(response, "Accounts found:\n");
    bool found = false;
    for (int i = 0; i < num_accounts; i++) {
        if (accounts[i].account_number && accounts[i].balance != -1 && strstr(accounts[i].name, search_name)) {
            char line[200];
            sprintf(line, "Number: %s, Name: %s, Type: %s, Balance: %.2f\n",
                accounts[i].account_number, accounts[i].name, accounts[i].account_type, accounts[i].balance);
            strcat(response, line);
            found = true;
        }
    }
    if (!found) strcpy(response, "No accounts found with that name.");
    return response;
}

// ------------------ Data Persistence ------------------

void save_accounts() {
    FILE* fp = fopen(DATA_FILE, "w");
    if (!fp) {
        perror("Failed to open data file for writing");
        return;
    }

    fprintf(fp, "%d\n", num_accounts);
    for (int i = 0; i < num_accounts; i++) {
        fprintf(fp, "%s\n%s\n%s\n%s\n%d\n%.2f\n%d\n",
            accounts[i].name, accounts[i].national_id, accounts[i].account_type,
            accounts[i].account_number, accounts[i].pin, accounts[i].balance,
            accounts[i].transaction_count);

        for (int j = 0; j < accounts[i].transaction_count; j++) {
            fprintf(fp, "%s\n%.2f\n", accounts[i].transactions[j].type, accounts[i].transactions[j].amount);
        }
    }
    fclose(fp);
}

void load_accounts() {
    FILE* fp = fopen(DATA_FILE, "r");
    if (!fp) return;

    fscanf(fp, "%d\n", &num_accounts);
    for (int i = 0; i < num_accounts; i++) {
        accounts[i].account_number = malloc(15);
        fscanf(fp, "%49[^\n]\n%19[^\n]\n%9[^\n]\n%14[^\n]\n%d\n%lf\n%d\n",
            accounts[i].name, accounts[i].national_id, accounts[i].account_type,
            accounts[i].account_number, &accounts[i].pin, &accounts[i].balance,
            &accounts[i].transaction_count);

        for (int j = 0; j < accounts[i].transaction_count; j++) {
            fscanf(fp, "%6[^\n]\n%lf\n", accounts[i].transactions[j].type, &accounts[i].transactions[j].amount);
        }
    }
    fclose(fp);
}

// ------------------ Command Handling ------------------

// Function to process client commands
void process_command(const char* buffer, char* response) {
    char command[50];
    char* token;
    char temp_buffer[BUFFER_SIZE];
    strcpy(temp_buffer, buffer);

    token = strtok(temp_buffer, "|");
    if (token != NULL) {
        strcpy(command, token);

        if (strcmp(command, "OPEN_ACCOUNT") == 0) {
            char name[50], national_id[20], account_type[10];
            double initial_deposit;
            token = strtok(NULL, "|"); if (token) strcpy(name, token);
            token = strtok(NULL, "|"); if (token) strcpy(national_id, token);
            token = strtok(NULL, "|"); if (token) strcpy(account_type, token);
            token = strtok(NULL, "|"); if (token) initial_deposit = atof(token);
            char* result = open_account(name, national_id, account_type, initial_deposit);
            strcpy(response, result);
            free(result);
        } else if (strcmp(command, "CLOSE_ACCOUNT") == 0) {
            char account_number[15];
            int pin;
            token = strtok(NULL, "|"); if (token) strcpy(account_number, token);
            token = strtok(NULL, "|"); if (token) pin = atoi(token);
            char* result = close_account(account_number, pin);
            strcpy(response, result);
            free(result);
        } else if (strcmp(command, "WITHDRAW") == 0) {
            char account_number[15];
            int pin;
            double amount;
            token = strtok(NULL, "|"); if (token) strcpy(account_number, token);
            token = strtok(NULL, "|"); if (token) pin = atoi(token);
            token = strtok(NULL, "|"); if (token) amount = atof(token);
            char* result = withdraw(account_number, pin, amount);
            strcpy(response, result);
            free(result);
        } else if (strcmp(command, "DEPOSIT") == 0) {
            char account_number[15];
            int pin;
            double amount;
            token = strtok(NULL, "|"); if (token) strcpy(account_number, token);
            token = strtok(NULL, "|"); if (token) pin = atoi(token);
            token = strtok(NULL, "|"); if (token) amount = atof(token);
            char* result = deposit(account_number, pin, amount);
            strcpy(response, result);
            free(result);
        } else if (strcmp(command, "CHECK_BALANCE") == 0) {
            char account_number[15];
            int pin;
            token = strtok(NULL, "|"); if (token) strcpy(account_number, token);
            token = strtok(NULL, "|"); if (token) pin = atoi(token);
            char* result = check_balance(account_number, pin);
            strcpy(response, result);
            free(result);
        } else if (strcmp(command, "STATEMENT") == 0) {
            char account_number[15];
            int pin;
            token = strtok(NULL, "|"); if (token) strcpy(account_number, token);
            token = strtok(NULL, "|"); if (token) pin = atoi(token);
            char* result = statement(account_number, pin);
            strcpy(response, result);
            free(result);
        } else if (strcmp(command, "SEARCH_ACCOUNT_NUMBER") == 0) {
            char account_number[15];
            token = strtok(NULL, "|"); if (token) strcpy(account_number, token);
            char* result = find_account_by_number(account_number);
            strcpy(response, result);
            free(result);
        } else if (strcmp(command, "SEARCH_ACCOUNT_NAME") == 0) {
            char search_name[50];
            token = strtok(NULL, "|"); if (token) strcpy(search_name, token);
            char* result = find_accounts_by_name(search_name);
            strcpy(response, result);
            free(result);
        } else {
            strcpy(response, "Error: Invalid command.");
        }
    } else {
        strcpy(response, "Error: Empty command received.");
    }
}


// ------------------ Main Server Loop ------------------

int main() {
    signal(SIGPIPE, SIG_IGN);
    load_accounts();

    int server_fd, client_fd;
    struct sockaddr_in address;
    socklen_t addrlen = sizeof(address);
    char buffer[BUFFER_SIZE], response[BUFFER_SIZE];

    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
        perror("socket failed");
        exit(EXIT_FAILURE);
    }

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) < 0) {
        perror("bind failed");
        exit(EXIT_FAILURE);
    }

    if (listen(server_fd, 3) < 0) {
        perror("listen failed");
        exit(EXIT_FAILURE);
    }

    printf("Server listening on port %d...\n", PORT);

    while (1) {
    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);
    if ((client_fd = accept(server_fd, (struct sockaddr*)&client_addr, &client_len)) < 0) {
        perror("accept");
        continue;
    }

    char client_ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &client_addr.sin_addr, client_ip, INET_ADDRSTRLEN);
    int client_port = ntohs(client_addr.sin_port);

    printf("Connection accepted from %s:%d\n", client_ip, client_port);

    while (1) {
        memset(buffer, 0, BUFFER_SIZE);
        int recv_size = recv(client_fd, buffer, BUFFER_SIZE - 1, 0);
        if (recv_size <= 0) {
            printf("Connection closed by client %s:%d\n", client_ip, client_port);
            break;
        }

        buffer[recv_size] = '\0';
        printf("Received from %s:%d: %s\n", client_ip, client_port, buffer);

        process_command(buffer, response);

        printf("Sending to %s:%d: %s\n", client_ip, client_port, response);

        send(client_fd, response, strlen(response), 0);
    }

    close(client_fd);
}

    return 0;
}