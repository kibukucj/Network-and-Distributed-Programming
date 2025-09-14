#ifndef BANKING_H
#define BANKING_H

#include <stdio.h>
#include <string.h>
#include <stdbool.h>

// Define a common port for the banking service
#define SERVER_PORT 12345
#define MAX_BUFFER_SIZE 1024 // Max size for network messages

// Request Types from Client to Server
typedef enum {
    OPEN_ACCOUNT_REQ,
    CLOSE_ACCOUNT_REQ,
    WITHDRAW_REQ,
    DEPOSIT_REQ,
    CHECK_BALANCE_REQ,
    VIEW_STATEMENT_REQ,
    FIND_ACCOUNT_BY_NUMBER_REQ,
    FIND_ACCOUNTS_BY_NAME_REQ,
    EXIT_REQ // Client telling server it's done (optional, for graceful shutdown)
} RequestType;

// Response Types from Server to Client
typedef enum {
    SUCCESS_RESP,
    ERROR_RESP,
    ACCOUNT_CREATED_RESP,
    BALANCE_INFO_RESP,
    STATEMENT_INFO_RESP,
    ACCOUNT_LIST_INFO_RESP,
    NO_ACCOUNTS_FOUND_RESP // Specific for account search by name
} ResponseType;

// Transaction structure (for statements) - extracted from banking1.c's Account struct
typedef struct {
    char type[9]; // "deposit" or "withdraw" (max 8 chars + null terminator)
    double amount;
} Transaction;

// Client Request structure
typedef struct {
    RequestType type;
    char account_number[15]; // For operations needing account number (e.g., withdraw, deposit)
    int pin;                 // For operations needing PIN
    double amount;           // For deposit/withdraw
    char name[50];           // For open_account, find_accounts_by_name
    char national_id[20];    // For open_account
    char account_type[10];   // For open_account ("savings" or "checking")
    double initial_deposit;  // For open_account
    char search_string[50];  // For search by name/number
    int client_socket_fd_placeholder; // Added for UDP server to pass the main server_fd to threads
} ClientRequest;

// Server Response structure
typedef struct {
    ResponseType type;
    char message[256]; // General message (e.g., error details, success confirmation)
    double balance;    // For balance check
    char account_number[15]; // For account created
    int pin;                 // For account created
    Transaction transactions[5]; // For statement history
    int transaction_count;
    // For account search results - for simplicity, we'll return a formatted string.
    // A more robust solution for many results might involve sending multiple responses or a more complex struct for lists.
    char found_accounts_details[MAX_BUFFER_SIZE - sizeof(ResponseType) - sizeof(char*)]; // For search results
} ServerResponse;

#endif // BANKING_H