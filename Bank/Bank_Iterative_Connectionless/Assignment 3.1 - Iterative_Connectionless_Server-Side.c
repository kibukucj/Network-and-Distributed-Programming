#include <stdio.h>      // Include standard input/output library for functions like printf and fprintf
#include <stdlib.h>      // Include standard library for functions like malloc, exit, and atoi
#include <string.h>      // Include string library for functions like strcpy, strcmp, and strlen
#include <sys/socket.h>   // Include socket library for socket-related functions
#include <netinet/in.h>   // Include internet protocol library for IP address structures and functions
#include <unistd.h>        // Include POSIX operating system API for functions like close and read/write
#include <time.h>          // Include time library for time-related functions
#include <stdbool.h>       // Include boolean type support (C99)
#include <arpa/inet.h>    // Include for inet_addr and inet_ntoa functions (IP address conversion)

#define PORT 12345         // Define the port number the server will listen on
#define MAX_ACCOUNTS 100   // Define the maximum number of accounts the server can handle
#define BUFFER_SIZE 1024  // Define the size of the buffer used for communication
#define DATA_FILE "bank_data.txt" // Define the name of the file to store account data

// Structure to hold transaction information
typedef struct {
    char type[10];     // "deposit" or "withdraw" - type of transaction
    double amount;     // Amount of the transaction
    time_t timestamp;  // Timestamp of the transaction
} Transaction;

// Structure to hold account information
typedef struct {
    char name[50];         // Account holder's name
    char national_id[20]; // Account holder's national ID
    char account_type[10]; // "savings" or "checking" - type of account
    char account_number[20]; // Unique account number
    int pin;             // Personal Identification Number
    double balance;       // Account balance
    Transaction transactions[5]; // Array to store the last 5 transactions
    int transaction_count;   // Number of transactions for this account
} Account;

Account accounts[MAX_ACCOUNTS]; // Global array to store account information
int num_accounts = 0;         // Global variable to store the number of accounts

// Function prototypes - Declare functions used in the program
void handle_request(int sockfd, struct sockaddr_in client_addr, socklen_t client_len, char *buffer);
void open_account_server(char *response, char *data);
void close_account_server(char *response, char *data);
void deposit_server(char *response, char *data);
void withdraw_server(char *response, char *data);
void check_balance_server(char *response, char *data);
void get_statement_server(char *response, char *data);
int find_account(char *account_number);
void add_transaction(Account *account, char *type, double amount);
void generate_account_number(char *buffer);
void load_accounts();
void save_accounts();

int main() {
    int sockfd;                   // Socket file descriptor
    struct sockaddr_in server_addr, client_addr; // Structures to hold server and client address information
    socklen_t client_len = sizeof(client_addr);    // Length of the client address structure
    char buffer[BUFFER_SIZE];     // Buffer to hold incoming data from the client

    // Load accounts from file at the start of the program
    load_accounts();

    // Create UDP socket
    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        perror("socket creation failed"); // Print an error message to standard error
        exit(EXIT_FAILURE);             // Exit the program with a failure status
    }

    // Initialize server address structure
    memset(&server_addr, 0, sizeof(server_addr)); // Clear the structure
    memset(&client_addr, 0, sizeof(client_addr)); // Clear the structure

    server_addr.sin_family = AF_INET;         // Set address family to IPv4
    server_addr.sin_addr.s_addr = INADDR_ANY; // Set IP address to any available interface
    server_addr.sin_port = htons(PORT);         // Set the port number, converting to network byte order
 
    // Bind the socket to the server address
    if (bind(sockfd, (const struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind failed"); // Print an error message to standard error
        exit(EXIT_FAILURE);     // Exit the program with a failure status
    }

    printf("UDP Server running on port %d\n", PORT);   // Print a message indicating the server is running

    while (1) {
        int n = recvfrom(sockfd, buffer, BUFFER_SIZE, MSG_WAITALL,
                         (struct sockaddr *)&client_addr, &client_len);
         // Receive data from the client
        // sockfd: the socket to receive data from
        // buffer: the buffer to store the received data
        // BUFFER_SIZE: the maximum number of bytes to receive
        // MSG_WAITALL: flag to wait until the entire buffer is full (or an error occurs)
        // (struct sockaddr *)&client_addr: pointer to the client address structure to store client info
        // &client_len: pointer to the length of the client address structure  
         // Go back to the top of the loop for the next client              
        if (n < 0) {
            perror("recvfrom failed");
            continue;
        }  /*This prevents the server from crashing when an error happens while receiving a message.
Instead of stopping, it logs the issue and keeps running — a sign of good server resilience.*/
        buffer[n] = '\0';
        // Print the client's IP address, port, and the request
        printf("Received request from %s:%d: %s\n", inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port), buffer);

        // Convert the client's IP address to a readable string
        // Convert the client's port number from network to host byte order
        // Print the received data

        char response[BUFFER_SIZE] = {0};
        handle_request(sockfd, client_addr, client_len, buffer);   // Call the function to handle the client request
    }

    close(sockfd);
    return 0;
}

// Function to handle client requests based on the command
void handle_request(int sockfd, struct sockaddr_in client_addr, socklen_t client_len, char *buffer) {
    char command[20], data[BUFFER_SIZE];
    char response[BUFFER_SIZE] = {0};

    sscanf(buffer, "%s %[^\n]", command, data);

    if (strcmp(command, "OPEN") == 0) {
        open_account_server(response, data);
    } else if (strcmp(command, "CLOSE") == 0) {
        close_account_server(response, data);
    } else if (strcmp(command, "DEPOSIT") == 0) {
        deposit_server(response, data);
    } else if (strcmp(command, "WITHDRAW") == 0) {
        withdraw_server(response, data);
    } else if (strcmp(command, "BALANCE") == 0) {
        check_balance_server(response, data);
    } else if (strcmp(command, "STATEMENT") == 0) {
        get_statement_server(response, data);
    } else {
        strcpy(response, "ERROR: Invalid command");  // Set an error message for invalid commands
    }

    sendto(sockfd, response, strlen(response), 0,
           (const struct sockaddr *)&client_addr, client_len);
    printf("Sent response to %s:%d: %s\n", inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port), response);
}

// Function to generate a unique account number
void generate_account_number(char *buffer) {
    time_t t = time(NULL);            // Get the current time
    struct tm tm = *localtime(&t);    // Convert the current time to a local time structure
    sprintf(buffer, "%04d%02d%02d%04d",  // Format the account number as YYYYMMDDnnnn
            tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
            rand() % 10000);                 // Random 4-digit number
}

// Function to add a transaction to an account
void add_transaction(Account *account, char *type, double amount) {
    int index = account->transaction_count < 5 ? account->transaction_count : 4;

    if (account->transaction_count >= 5) {
        for (int i = 0; i < 4; i++) {
            account->transactions[i] = account->transactions[i + 1];
        }
    } else {
        account->transaction_count++;
    }

    strncpy(account->transactions[index].type, type, sizeof(account->transactions[index].type) - 1);
    account->transactions[index].type[sizeof(account->transactions[index].type) - 1] = '\0';
    account->transactions[index].amount = amount;  // Store the transaction amount
    account->transactions[index].timestamp = time(NULL);  // Store the transaction timestamp
}

// Function to handle the "OPEN" account request
void open_account_server(char *response, char *data) {
    char name[50], national_id[20], account_type[10];
    double initial_deposit;

    if (sscanf(data, "%49[^,],%19[^,],%9[^,],%lf", name, national_id, account_type, &initial_deposit) != 4) {
        strcpy(response, "ERROR: Invalid OPEN format. Use: OPEN name,national_id,account_type,initial_deposit");
        return;
    }

    if (initial_deposit < 1000) {
        sprintf(response, "ERROR: Minimum initial deposit is 1000");
        return;
    }

    if (num_accounts >= MAX_ACCOUNTS) {
        strcpy(response, "ERROR: Maximum number of accounts reached");
        return;
    }

    if (strcmp(account_type, "savings") != 0 && strcmp(account_type, "checking") != 0) {
        strcpy(response, "ERROR: Account type must be 'savings' or 'checking'");
        return;
    }

    // Generate account details
    char acc_num_buffer[20];
    generate_account_number(acc_num_buffer);
    strcpy(accounts[num_accounts].account_number, acc_num_buffer);
    int pin = 1000 + (rand() % 9000);

    // Set up account
    strcpy(accounts[num_accounts].name, name);
    strcpy(accounts[num_accounts].national_id, national_id);
    strcpy(accounts[num_accounts].account_type, account_type);
    accounts[num_accounts].pin = pin;
    accounts[num_accounts].balance = initial_deposit;
    accounts[num_accounts].transaction_count = 0;   // Initialize the transaction count

    // Record opening transaction
    add_transaction(&accounts[num_accounts], "deposit", initial_deposit);

    sprintf(response, "SUCCESS: Account created. Account Number: %s, PIN: %d",
            accounts[num_accounts].account_number, pin);
    num_accounts++;
    save_accounts(); // Save the new account
}

// Function to find an account by account number
int find_account(char *account_number) {
    for (int i = 0; i < num_accounts; i++) {
        if (strcmp(accounts[i].account_number, account_number) == 0) {
            return i;   // Return the index of the account if found
        }
    }
    return -1;   // Return -1 if the account is not found
}

// Function to handle the "CLOSE" account request
void close_account_server(char *response, char *data) {
    char account_number[20];
    int pin;

    if (sscanf(data, "%19[^,],%d", account_number, &pin) != 2) {
        strcpy(response, "ERROR: Invalid CLOSE format. Use: CLOSE account_number,pin");
        return;
    }

    int index = find_account(account_number);
    if (index == -1) {
        strcpy(response, "ERROR: Account not found");
        return;
    }

    if (accounts[index].pin != pin) {
        strcpy(response, "ERROR: Invalid PIN");
        return;
    }

    // Instead of truly closing, we can mark it as inactive or set balance to -1
    accounts[index].balance = -1; // Marking as closed
    strcpy(response, "SUCCESS: Account closed");
    save_accounts();
}

// Function to handle the "DEPOSIT" request
void deposit_server(char *response, char *data) {
    char account_number[20];
    int pin;
    double amount;

    if (sscanf(data, "%19[^,],%d,%lf", account_number, &pin, &amount) != 3) {
        strcpy(response, "ERROR: Invalid DEPOSIT format. Use: DEPOSIT account_number,pin,amount");
        return;
    }

    if (amount < 500) {
        sprintf(response, "ERROR: Minimum deposit amount is 500");
        return;
    }

    int index = find_account(account_number);
    if (index == -1) {
        strcpy(response, "ERROR: Account not found");
        return;
    }

    if (accounts[index].pin != pin) {
        strcpy(response, "ERROR: Invalid PIN");
        return;
    }

    if (accounts[index].balance == -1) {
        strcpy(response, "ERROR: Account is closed");
        return;
    }

    accounts[index].balance += amount;
    add_transaction(&accounts[index], "deposit", amount);

    sprintf(response, "SUCCESS: Deposited %.2f. New balance: %.2f",
            amount, accounts[index].balance);
    save_accounts();
}

// Function to handle the "WITHDRAW" request
void withdraw_server(char *response, char *data) {
    char account_number[20];
    int pin;
    double amount;

    if (sscanf(data, "%19[^,],%d,%lf", account_number, &pin, &amount) != 3) {
        strcpy(response, "ERROR: Invalid WITHDRAW format. Use: WITHDRAW account_number,pin,amount");
        return;
    }

    if ((int)amount % 500 != 0 || amount < 500) {
        strcpy(response, "ERROR: Withdrawal amount must be a multiple of 500 and at least 500");
        return;
    }

    int index = find_account(account_number);
    if (index == -1) {
        strcpy(response, "ERROR: Account not found");
        return;
    }

    if (accounts[index].pin != pin) {
        strcpy(response, "ERROR: Invalid PIN");
        return;
    }

    if (accounts[index].balance == -1) {
        strcpy(response, "ERROR: Account is closed");
        return;
    }

    if (accounts[index].balance - amount < 1000) {
        sprintf(response, "ERROR: Insufficient funds. Minimum balance of 1000 must be maintained");
        return;
    }

    accounts[index].balance -= amount;
    add_transaction(&accounts[index], "withdraw", amount);

    sprintf(response, "SUCCESS: Withdrawn %.2f. New balance: %.2f",
            amount, accounts[index].balance);
    save_accounts();
}

// Function to handle the "BALANCE" request
void check_balance_server(char *response, char *data) {
    char account_number[20];
    int pin;

    if (sscanf(data, "%19[^,],%d", account_number, &pin) != 2) {
        strcpy(response, "ERROR: Invalid BALANCE format. Use: BALANCE account_number,pin");
        return;
    }

    int index = find_account(account_number);
    if (index == -1) {
        strcpy(response, "ERROR: Account not found");
        return;
    }

    if (accounts[index].pin != pin) {
        strcpy(response, "ERROR: Invalid PIN");
        return;
    }

    if (accounts[index].balance == -1) {
        strcpy(response, "ERROR: Account is closed");
        return;
    }

    sprintf(response, "SUCCESS: Current balance is %.2f", accounts[index].balance);
}

// Function to handle the "STATEMENT" request
void get_statement_server(char *response, char *data) {
    char account_number[20];
    int pin;
// Parse the data string to extract account number and PIN
    if (sscanf(data, "%19[^,],%d", account_number, &pin) != 2) {
        strcpy(response, "ERROR: Invalid STATEMENT format. Use: STATEMENT account_number,pin");
        return;
    }

    int index = find_account(account_number);
    if (index == -1) {
        strcpy(response, "ERROR: Account not found");
        return;
    }

    if (accounts[index].pin != pin) {
        strcpy(response, "ERROR: Invalid PIN");
        return;
    }

    if (accounts[index].balance == -1) {
        strcpy(response, "ERROR: Account is closed");
        return;
    }

    strcpy(response, "SUCCESS: Recent transactions:\n");
    char line[256];
    for (int i = 0; i < accounts[index].transaction_count; i++) {
        struct tm *tm_info = localtime(&accounts[index].transactions[i].timestamp);
        char time_str[30];
        strftime(time_str, 30, "%Y-%m-%d %H:%M:%S", tm_info);
        snprintf(line, sizeof(line), "%s: %.2f on %s\n", 
                 accounts[index].transactions[i].type, 
                 accounts[index].transactions[i].amount,
                 time_str);
        strcat(response, line);
    }
}

// Function to load account data from a file
void load_accounts() {
    FILE *fp = fopen(DATA_FILE, "r");
    if (fp == NULL) {
        perror("Error opening bank data file for reading");
        return;      // Return if the file cannot be opened
    }

    if (fscanf(fp, "%d\n", &num_accounts) != 1) {
        num_accounts = 0;
        fclose(fp);
        return;
    }

    for (int i = 0; i < num_accounts; i++) {
        // Loop through each account and read its data
        if (fscanf(fp, "%49[^\n]\n", accounts[i].name) != 1 ||
            fscanf(fp, "%19[^\n]\n", accounts[i].national_id) != 1 ||
            fscanf(fp, "%9[^\n]\n", accounts[i].account_type) != 1 ||
            fscanf(fp, "%19[^\n]\n", accounts[i].account_number) != 1 ||
            fscanf(fp, "%d\n", &accounts[i].pin) != 1 ||
            fscanf(fp, "%lf\n", &accounts[i].balance) != 1 ||
            fscanf(fp, "%d\n", &accounts[i].transaction_count) != 1) {
            perror("Error reading account data");
            break;
        }
        for (int j = 0; j < accounts[i].transaction_count; j++) {
            // Loop through each transaction for the current account
            if (fscanf(fp, "%9[^\n]\n", accounts[i].transactions[j].type) != 1 ||
                fscanf(fp, "%lf\n", &accounts[i].transactions[j].amount) != 1 ||
                fscanf(fp, "%ld\n", &accounts[i].transactions[j].timestamp) != 1) { // Load timestamp
                perror("Error reading transaction");
                break;
            }
        }
    }
    fclose(fp);
    printf("Account data loaded.\n");
}

// Function to save account data to a file
void save_accounts() {
    FILE *fp = fopen(DATA_FILE, "w");
    if (fp == NULL) {
        perror("Error opening bank data file for writing");
        return;         // Return if the file cannot be opened
    }
// Write the number of accounts to the file
    fprintf(fp, "%d\n", num_accounts);

    for (int i = 0; i < num_accounts; i++) {
        fprintf(fp, "%s\n", accounts[i].name);
        fprintf(fp, "%s\n", accounts[i].national_id);
        fprintf(fp, "%s\n", accounts[i].account_type);
        fprintf(fp, "%s\n", accounts[i].account_number);
        fprintf(fp, "%d\n", accounts[i].pin);
        fprintf(fp, "%lf\n", accounts[i].balance);
        fprintf(fp, "%d\n", accounts[i].transaction_count);
        for (int j = 0; j < accounts[i].transaction_count; j++) {
            fprintf(fp, "%s\n", accounts[i].transactions[j].type);
            fprintf(fp, "%lf\n", accounts[i].transactions[j].amount);
            fprintf(fp, "%ld\n", accounts[i].transactions[j].timestamp); // Save timestamp
        }
    }

    fclose(fp);
    printf("Account data saved.\n");
}