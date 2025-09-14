// Server - Conceptual Algorithm :

// Load existing account data from storage
// Create a TCP socket for network communication
// Define server’s IP and port settings
// Bind the socket to the server’s network address
// Start listening for incoming client connections
// Loop forever to handle incoming clients one at a time
// → Wait for a new client to connect
// → When a client connects, start a session with them
// → Loop to handle multiple requests from that client
// → Receive a request from the client
// → Process the request (e.g., open account, deposit, etc.)
// → Send a response back to the client
// → Repeat until client disconnects
// → Close the client connection
// Go back and wait for the next client


#include <stdio.h>      // Include standard input/output library for functions like printf and fprintf
#include <stdlib.h>      // Include standard library for functions like malloc, exit, and atoi
#include <string.h>      // Include string library for functions like strcpy, strcmp, and strlen
#include <sys/socket.h>   // Include socket library for socket-related functions
#include <netinet/in.h>   // Include internet protocol library for IP address structures and functions
#include <arpa/inet.h>    // Include for inet_addr and inet_ntoa functions (IP address conversion)
#include <unistd.h>        // Include POSIX operating system API for functions like close and read/write
#include <time.h>          // Include time library for time-related functions
#include <stdbool.h>       // Include boolean type support (C99)

#define PORT 12345         // Define the port number the server will listen on
#define MAX_ACCOUNTS 100   // Define the maximum number of accounts the server can handle
#define BUFFER_SIZE 1024  // Define the size of the buffer used for communication
#define DATA_FILE "bank_data.txt" // Define the name of the file to store account data
#define BACKLOG 5          // Number of pending connections queue will hold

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
void handle_request(int client_sockfd, char *buffer); // Modified to take client_sockfd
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
    int listen_sockfd, client_sockfd; // Socket file descriptors: one for listening, one for connected client
    struct sockaddr_in server_addr, client_addr; // Structures to hold server and client address information
    socklen_t client_len = sizeof(client_addr);    // Length of the client address structure
    char buffer[BUFFER_SIZE];     // Buffer to hold incoming data from the client

    // Load accounts from file at the start of the program
    load_accounts();

    // Create TCP socket (SOCK_STREAM for TCP)
    if ((listen_sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("socket creation failed"); // Print an error message to standard error
        exit(EXIT_FAILURE);             // Exit the program with a failure status
    }

    // Initialize server address structure
    memset(&server_addr, 0, sizeof(server_addr)); // Clear the structure

    // Set Server Address Parameters
    server_addr.sin_family = AF_INET;         // Set address family to IPv4
    server_addr.sin_addr.s_addr = INADDR_ANY; // Set IP address to any available interface
    server_addr.sin_port = htons(PORT);         // Set the port number, converting to network byte order

    // Bind the socket to the server address
    if (bind(listen_sockfd, (const struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind failed"); // Print an error message to standard error
        exit(EXIT_FAILURE);     // Exit the program with a failure status
    }

    // Listen for incoming connections
    if (listen(listen_sockfd, BACKLOG) < 0) {
        perror("listen failed");
        exit(EXIT_FAILURE);
    }

    printf("TCP Server running on port %d, waiting for connections...\n", PORT);

    while (1) {
        printf("\n[Server] Waiting for a new client connection...\n");
    sleep(10);  // Optional: simulate time between connection attempts
        // Accept a new client connection
        client_sockfd = accept(listen_sockfd, (struct sockaddr *)&client_addr, &client_len);
        if (client_sockfd < 0) {
            perror("accept failed");
            continue; // Continue listening for other connections
        }

        printf("Client connected from %s:%d\n", inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));

        // Handle communication with the connected client
        // This loop handles multiple requests from the same client until they disconnect
        while (1) {
            memset(buffer, 0, BUFFER_SIZE); // Clear buffer before receiving
            int n = recv(client_sockfd, buffer, BUFFER_SIZE - 1, 0); // Receive data from the client
            if (n <= 0) { // Connection closed or error
                if (n == 0) {
                    printf("Client %s:%d disconnected.\n", inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));
                } else {
                    perror("recv failed");
                }
                close(client_sockfd); // Close the client's connected socket
                break; // Break from inner loop to accept next client
            }
            buffer[n] = '\0'; // Null-terminate the received data

            printf("Received request from %s:%d: %s\n", inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port), buffer);

            handle_request(client_sockfd, buffer); // Call the function to handle the client request
        }
    }

    close(listen_sockfd); // Close the listening socket (though unreachable in infinite loop)
    return 0;
}

// Function to handle client requests based on the command
void handle_request(int client_sockfd, char *buffer) {
    char command[20], data[BUFFER_SIZE];
    char response[BUFFER_SIZE] = {0};

    // Use sscanf to parse the command and data from the buffer
    // %s reads a string until whitespace
    // %[^\n] reads the rest of the line until a newline character
    if (sscanf(buffer, "%s %[^\n]", command, data) < 1) {
        strcpy(response, "ERROR: Invalid request format.");
    } else if (strcmp(command, "OPEN") == 0) {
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

    // Send the response back to the client over the connected socket
    send(client_sockfd, response, strlen(response), 0);
    printf("Sent response: %s\n", response);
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
        // Shift existing transactions to make space for the new one
        for (int i = 0; i < 4; i++) {
            account->transactions[i] = account->transactions[i + 1];
        }
    } else {
        account->transaction_count++;
    }

    // Copy transaction details
    strncpy(account->transactions[index].type, type, sizeof(account->transactions[index].type) - 1);
    account->transactions[index].type[sizeof(account->transactions[index].type) - 1] = '\0';
    account->transactions[index].amount = amount;  // Store the transaction amount
    account->transactions[index].timestamp = time(NULL);  // Store the transaction timestamp
}

// Function to handle the "OPEN" account request
void open_account_server(char *response, char *data) {
    char name[50], national_id[20], account_type[10];
    double initial_deposit;

    // Parse the data string to extract account details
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
    int pin = 1000 + (rand() % 9000); // Generate a 4-digit PIN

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

    // Parse the data string to extract account number and PIN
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

    // In a real system, you might remove the account or mark it for archival.
    // Here, we'll set the balance to a special value (-1) to indicate it's closed.
    accounts[index].balance = -1; // Marking as closed
    strcpy(response, "SUCCESS: Account closed");
    save_accounts(); // Save the updated account status
}

// Function to handle the "DEPOSIT" request
void deposit_server(char *response, char *data) {
    char account_number[20];
    int pin;
    double amount;

    // Parse the data string to extract account number, PIN, and amount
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

    accounts[index].balance += amount; // Add the deposit amount to the balance
    add_transaction(&accounts[index], "deposit", amount); // Record the transaction

    sprintf(response, "SUCCESS: Deposited %.2f. New balance: %.2f",
            amount, accounts[index].balance);
    save_accounts(); // Save the updated account balance
}

// Function to handle the "WITHDRAW" request
void withdraw_server(char *response, char *data) {
    char account_number[20];
    int pin;
    double amount;

    // Parse the data string to extract account number, PIN, and amount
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

    accounts[index].balance -= amount; // Subtract the withdrawal amount from the balance
    add_transaction(&accounts[index], "withdraw", amount); // Record the transaction

    sprintf(response, "SUCCESS: Withdrawn %.2f. New balance: %.2f",
            amount, accounts[index].balance);
    save_accounts(); // Save the updated account balance
}

// Function to handle the "BALANCE" request
void check_balance_server(char *response, char *data) {
    char account_number[20];
    int pin;

    // Parse the data string to extract account number and PIN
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
    // Iterate through the transactions and format them into the response string
    for (int i = 0; i < accounts[index].transaction_count; i++) {
        struct tm *tm_info = localtime(&accounts[index].transactions[i].timestamp);
        char time_str[30];
        strftime(time_str, 30, "%Y-%m-%d %H:%M:%S", tm_info); // Format timestamp
        snprintf(line, sizeof(line), "%s: %.2f on %s\n",
                 accounts[index].transactions[i].type,
                 accounts[index].transactions[i].amount,
                 time_str);
        strcat(response, line); // Append the transaction line to the overall response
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
