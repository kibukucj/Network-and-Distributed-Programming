#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <time.h>
#include <stdbool.h>

#include "banking.h" // Include our common message definitions

// --- Banking Data and Logic (Adapted from banking1.c) ---

#define MAX_ACCOUNTS 100
#define DATA_FILE "bank_data.txt" // File to store account data

// Account structure (moved from banking1.c)
typedef struct {
    char name[50];
    char national_id[20];
    char account_type[10]; // "savings" or "checking"
    char* account_number;  // Dynamically allocated account number
    int pin;             // Unique PIN
    double balance;
    Transaction transactions[5]; // Using the common Transaction struct from banking.h
    int transaction_count; // Keep track of the number of transactions
} Account;

// Global array of accounts and count
Account accounts[MAX_ACCOUNTS];
int num_accounts = 0;

// Mutex for protecting access to the global accounts array (crucial for multi-threading)
pthread_mutex_t accounts_mutex;

// --- Helper Functions (from banking1.c, with minor adaptations) ---

char* generate_account_number() {
    time_t t;
    srand((unsigned) time(&t));
    long long random_num = time(NULL) + (rand() % 10000);
    char* acc_num = malloc(15); // Max 14 digits + null terminator
    if (acc_num == NULL) {
        perror("Failed to allocate memory for account number");
        exit(EXIT_FAILURE);
    }
    sprintf(acc_num, "%lld", random_num);
    return acc_num;
}

int generate_pin() {
    return 1000 + (rand() % 9000);
}

// --- Banking Logic Functions (adapted to return status/messages for server response) ---
// These functions will be called by worker threads after acquiring the accounts_mutex.

int open_account_logic(char name[], char national_id[], char account_type[], double initial_deposit, char acc_num_out[], int *pin_out) {
    if (initial_deposit < 1000) {
        return 1; // Error: Minimum initial deposit
    }
    if (num_accounts >= MAX_ACCOUNTS) {
        return 2; // Error: Maximum accounts reached
    }

    // Allocate memory for new_account here directly in the global array slot
    Account* new_account = &accounts[num_accounts];
    
    strcpy(new_account->name, name);
    strcpy(new_account->national_id, national_id);
    strcpy(new_account->account_type, account_type);
    new_account->account_number = generate_account_number(); // This allocates memory
    new_account->pin = generate_pin();
    new_account->balance = initial_deposit;
    new_account->transaction_count = 0;

    strcpy(acc_num_out, new_account->account_number); // Copy generated account number to output buffer
    *pin_out = new_account->pin; // Copy generated PIN to output variable

    num_accounts++;
    return 0; // Success
}

int close_account_logic(char account_number[], int pin) {
    for (int i = 0; i < num_accounts; i++) {
        if (accounts[i].account_number != NULL && strcmp(accounts[i].account_number, account_number) == 0 && accounts[i].pin == pin) {
            if (accounts[i].balance == -1) { // Account is already closed (marked with -1 balance)
                return 3; // Error: Account already closed
            }
            // Free the dynamically allocated account number before marking as closed
            if (accounts[i].account_number != NULL) {
                free(accounts[i].account_number);
                accounts[i].account_number = NULL; // Prevent double free
            }
            accounts[i].balance = -1; // Mark as closed
            return 0; // Success
        }
    }
    return 1; // Error: Account not found or incorrect PIN
}

int withdraw_logic(char account_number[], int pin, double amount, double *new_balance) {
    for (int i = 0; i < num_accounts; i++) {
        if (accounts[i].account_number != NULL && strcmp(accounts[i].account_number, account_number) == 0 && accounts[i].pin == pin) {
            if (accounts[i].balance == -1) {
                return 4; // Account closed
            }
            if ((int)amount % 500 != 0) {
                return 1; // Not multiple of 500
            }
            if (accounts[i].balance - amount < 1000) {
                return 2; // Insufficient funds
            }
            accounts[i].balance -= amount;
            *new_balance = accounts[i].balance;

            // Add transaction
            if (accounts[i].transaction_count < 5) {
                strncpy(accounts[i].transactions[accounts[i].transaction_count].type, "withdraw", sizeof(accounts[i].transactions[accounts[i].transaction_count].type) - 1);
                accounts[i].transactions[accounts[i].transaction_count].type[sizeof(accounts[i].transactions[accounts[i].transaction_count].type) - 1] = '\0';
                accounts[i].transactions[accounts[i].transaction_count].amount = amount;
                accounts[i].transaction_count++;
            } else { // Shift transactions if 5 are already present
                for (int j = 0; j < 4; j++) {
                    accounts[i].transactions[j] = accounts[i].transactions[j + 1];
                }
                strncpy(accounts[i].transactions[4].type, "withdraw", sizeof(accounts[i].transactions[4].type) - 1);
                accounts[i].transactions[4].type[sizeof(accounts[i].transactions[4].type) - 1] = '\0';
                accounts[i].transactions[4].amount = amount;
            }
            return 0; // Success
        }
    }
    return 3; // Not found or incorrect PIN
}

int deposit_logic(char account_number[], int pin, double amount, double *new_balance) {
    for (int i = 0; i < num_accounts; i++) {
        if (accounts[i].account_number != NULL && strcmp(accounts[i].account_number, account_number) == 0 && accounts[i].pin == pin) {
            if (accounts[i].balance == -1) {
                return 4; // Account closed
            }
            if (amount < 500) {
                return 1; // Minimum deposit amount
            }
            accounts[i].balance += amount;
            *new_balance = accounts[i].balance;

            // Add transaction
            if (accounts[i].transaction_count < 5) {
                strncpy(accounts[i].transactions[accounts[i].transaction_count].type, "deposit", sizeof(accounts[i].transactions[accounts[i].transaction_count].type) - 1);
                accounts[i].transactions[accounts[i].transaction_count].type[sizeof(accounts[i].transactions[accounts[i].transaction_count].type) - 1] = '\0';
                accounts[i].transactions[accounts[i].transaction_count].amount = amount;
                accounts[i].transaction_count++;
            } else { // Shift transactions if 5 are already present
                for (int j = 0; j < 4; j++) {
                    accounts[i].transactions[j] = accounts[i].transactions[j + 1];
                }
                strncpy(accounts[i].transactions[4].type, "deposit", sizeof(accounts[i].transactions[4].type) - 1);
                accounts[i].transactions[4].type[sizeof(accounts[i].transactions[4].type) - 1] = '\0';
                accounts[i].transactions[4].amount = amount;
            }
            return 0; // Success
        }
    }
    return 2; // Not found or incorrect PIN
}

int check_balance_logic(char account_number[], int pin, double *balance_out) {
    for (int i = 0; i < num_accounts; i++) {
        if (accounts[i].account_number != NULL && strcmp(accounts[i].account_number, account_number) == 0 && accounts[i].pin == pin) {
             if (accounts[i].balance == -1) {
                return 2; // Account closed
            }
            *balance_out = accounts[i].balance;
            return 0; // Success
        }
    }
    return 1; // Not found or incorrect PIN
}

int statement_logic(char account_number[], int pin, Transaction transactions_out[], int *transaction_count_out) {
    for (int i = 0; i < num_accounts; i++) {
        if (accounts[i].account_number != NULL && strcmp(accounts[i].account_number, account_number) == 0 && accounts[i].pin == pin) {
            if (accounts[i].balance == -1) {
                return 2; // Account closed
            }
            *transaction_count_out = accounts[i].transaction_count;
            for (int j = 0; j < accounts[i].transaction_count; j++) {
                transactions_out[j] = accounts[i].transactions[j];
            }
            return 0; // Success
        }
    }
    return 1; // Not found or incorrect PIN
}

// Function to find an account by account number
int find_account_by_number_logic(char search_number[], char details_out[]) {
    for (int i = 0; i < num_accounts; i++) {
        if (accounts[i].account_number != NULL && strcmp(accounts[i].account_number, search_number) == 0 && accounts[i].balance != -1) {
            snprintf(details_out, MAX_BUFFER_SIZE, // Use MAX_BUFFER_SIZE for the output string
                     "Account Number: %s, Name: %s, Type: %s, Balance: %.2f",
                     accounts[i].account_number, accounts[i].name, accounts[i].account_type, accounts[i].balance);
            return 0; // Success, account found
        }
    }
    return 1; // Account not found
}

// Function to find accounts by name
int find_accounts_by_name_logic(char search_name[], char details_out[]) {
    bool found = false;
    // Start with a header for the results
    snprintf(details_out, MAX_BUFFER_SIZE, "Accounts matching name '%s':\n", search_name);
    char *current_pos = details_out + strlen(details_out); // Pointer to where next info should be written

    for (int i = 0; i < num_accounts; i++) {
        if (accounts[i].account_number != NULL && accounts[i].balance != -1 && strstr(accounts[i].name, search_name) != NULL) {
            char account_info[256]; // Buffer for single account's info
            snprintf(account_info, sizeof(account_info),
                     "  Account Number: %s, Name: %s, Type: %s, Balance: %.2f\n",
                     accounts[i].account_number, accounts[i].name, accounts[i].account_type, accounts[i].balance);

            // Check if appending this info would exceed the buffer size
            if (current_pos + strlen(account_info) < details_out + MAX_BUFFER_SIZE) {
                strcpy(current_pos, account_info);
                current_pos += strlen(account_info);
            } else {
                // If buffer is almost full, indicate truncated results and stop
                if (current_pos + strlen("  (More results not shown due to buffer limit)") < details_out + MAX_BUFFER_SIZE) {
                     strcpy(current_pos, "  (More results not shown due to buffer limit)");
                }
                break; // Stop adding more accounts
            }
            found = true;
        }
    }
    if (!found) {
        // If no accounts found, overwrite the initial header with a "not found" message
        snprintf(details_out, MAX_BUFFER_SIZE, "No accounts found with the name '%s'.", search_name);
        return 1; // No accounts found
    }
    return 0; // Accounts found
}


// --- Data Persistence Functions ---

void save_accounts() {
    FILE* fp = fopen(DATA_FILE, "w");
    if (fp == NULL) {
        perror("Error opening file for writing");
        return;
    }

    fprintf(fp, "%d\n", num_accounts);

    for (int i = 0; i < num_accounts; i++) {
        // Only save active or marked-closed accounts, not freed slots
        if (accounts[i].account_number != NULL || accounts[i].balance == -1) {
            fprintf(fp, "%s\n", accounts[i].name);
            fprintf(fp, "%s\n", accounts[i].national_id);
            fprintf(fp, "%s\n", accounts[i].account_type);
            fprintf(fp, "%s\n", accounts[i].account_number ? accounts[i].account_number : "CLOSED"); // Save "CLOSED" if pointer is NULL
            fprintf(fp, "%d\n", accounts[i].pin);
            fprintf(fp, "%lf\n", accounts[i].balance);
            fprintf(fp, "%d\n", accounts[i].transaction_count);
            for(int j = 0; j < accounts[i].transaction_count; j++){
                 fprintf(fp, "%s\n", accounts[i].transactions[j].type);
                 fprintf(fp, "%lf\n", accounts[i].transactions[j].amount);
            }
        }
    }

    fclose(fp);
    printf("Server: Account data saved successfully.\n");
}

void load_accounts() {
    FILE* fp = fopen(DATA_FILE, "r");
    if (fp == NULL) {
        perror("Server: Error opening file for reading. Starting with no accounts.\n");
        return;
    }

    if (fscanf(fp, "%d\n", &num_accounts) != 1) {
        perror("Server: Error reading number of accounts");
        num_accounts = 0; // Reset count on error
        fclose(fp);
        return;
    }

    // Ensure num_accounts doesn't exceed MAX_ACCOUNTS
    if (num_accounts > MAX_ACCOUNTS) {
        fprintf(stderr, "Server: Warning: Loaded account count (%d) exceeds MAX_ACCOUNTS (%d). Truncating.\n", num_accounts, MAX_ACCOUNTS);
        num_accounts = MAX_ACCOUNTS;
    }

    for (int i = 0; i < num_accounts; i++) {
        accounts[i].account_number = malloc(15);
        if (accounts[i].account_number == NULL) {
            perror("Server: Failed to allocate memory for account number during load");
            exit(EXIT_FAILURE);
        }

        // Use temporary buffers for safe reading with fgets
        char temp_name[50], temp_id[20], temp_type[10], temp_acc_num[15], temp_trans_type[9];

        if (fgets(temp_name, sizeof(temp_name), fp) == NULL) { perror("Error reading name"); break; }
        temp_name[strcspn(temp_name, "\n")] = 0; // Remove newline
        strcpy(accounts[i].name, temp_name);

        if (fgets(temp_id, sizeof(temp_id), fp) == NULL) { perror("Error reading national ID"); break; }
        temp_id[strcspn(temp_id, "\n")] = 0;
        strcpy(accounts[i].national_id, temp_id);

        if (fgets(temp_type, sizeof(temp_type), fp) == NULL) { perror("Error reading account type"); break; }
        temp_type[strcspn(temp_type, "\n")] = 0;
        strcpy(accounts[i].account_type, temp_type);

        if (fgets(temp_acc_num, sizeof(temp_acc_num), fp) == NULL) { perror("Error reading account number"); break; }
        temp_acc_num[strcspn(temp_acc_num, "\n")] = 0;
        if (strcmp(temp_acc_num, "CLOSED") == 0) { // Check for "CLOSED" marker
            free(accounts[i].account_number); // Free the allocated memory if it was closed
            accounts[i].account_number = NULL;
        } else {
            strcpy(accounts[i].account_number, temp_acc_num);
        }

        if (fscanf(fp, "%d\n", &accounts[i].pin) != 1) { perror("Error reading PIN"); break; }
        if (fscanf(fp, "%lf\n", &accounts[i].balance) != 1) { perror("Error reading balance"); break; }
        if (fscanf(fp, "%d\n", &accounts[i].transaction_count) != 1) { perror("Error reading transaction count"); break; }
        
        for(int j = 0; j < accounts[i].transaction_count; j++){
            if (fgets(temp_trans_type, sizeof(temp_trans_type), fp) == NULL) { perror("Error reading trans type"); break; }
            temp_trans_type[strcspn(temp_trans_type, "\n")] = 0;
            strcpy(accounts[i].transactions[j].type, temp_trans_type);

            if (fscanf(fp, "%lf\n", &accounts[i].transactions[j].amount) != 1) { perror("Error reading trans amount"); break; }
        }
    }

    fclose(fp);
    printf("Server: Account data loaded successfully. Total accounts: %d\n", num_accounts);
}


// --- Thread Pool Defines (from server1.c) ---
#define THREAD_POOL_SIZE 4   // Number of worker threads in the pool
#define TASK_QUEUE_SIZE 100  // Maximum number of pending client requests in the queue

// --- Thread Pool Structures ---

// Structure for a task (client request data + address)
typedef struct {
    ClientRequest request;
    struct sockaddr_in client_addr;
    socklen_t client_addr_len;
} task_t;

// Structure for the thread pool
typedef struct {
    pthread_mutex_t lock;    // Mutex to protect access to the task queue
    pthread_cond_t notify;   // Condition variable for workers to wait for tasks
    pthread_t *threads;      // Array of worker thread IDs
    task_t *queue;           // Circular queue for client socket tasks
    int head;                // Index of the first task in the queue
    int tail;                // Index of the next available slot in the queue
    int count;               // Current number of tasks in the queue
    int shutdown;            // Flag to signal threads to shut down
    int started;             // Number of threads successfully started
    int max_threads;         // Maximum number of worker threads
    int max_queue;           // Maximum size of the task queue
} threadpool_t;

// --- Function Prototypes for Thread Pool ---
void *threadpool_worker(void *arg);
threadpool_t *threadpool_create(int num_threads, int max_queue_size);
void threadpool_destroy(threadpool_t *pool, int graceful_shutdown);
int threadpool_add_task(threadpool_t *pool, ClientRequest *req, struct sockaddr_in *addr, socklen_t addr_len);

// --- Thread Handler Function (adapted from server1.c's handle_client) ---
// This is the actual task executed by worker threads
void *handle_client_request(void *arg) {
    // We pass a dynamically allocated task_t to ensure thread safety
    task_t *current_task = (task_t *)arg;
    ClientRequest request = current_task->request;
    struct sockaddr_in client_addr = current_task->client_addr;
    socklen_t client_addr_len = current_task->client_addr_len;
    
    // Free the dynamically allocated task_t
    free(current_task); 

    ServerResponse response;
    
    pthread_t thread_id = pthread_self();
    printf("[THREAD %p] Handler assigned to client %s:%d.\n", (void *)thread_id, inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));

    // Clear response struct to avoid stale data
    memset(&response, 0, sizeof(ServerResponse));

    // Acquire mutex before accessing shared banking data
    pthread_mutex_lock(&accounts_mutex);

    switch (request.type) {
        case OPEN_ACCOUNT_REQ: {
            char acc_num_out[15];
            int pin_out;
            int result = open_account_logic(request.name, request.national_id, request.account_type, request.initial_deposit, acc_num_out, &pin_out);
            if (result == 0) {
                response.type = ACCOUNT_CREATED_RESP;
                strcpy(response.message, "Account created successfully!");
                strcpy(response.account_number, acc_num_out);
                response.pin = pin_out;
                printf("[THREAD %p] Opened account: %s, PIN: %d for %s\n", (void*)thread_id, acc_num_out, pin_out, request.name);
            } else {
                response.type = ERROR_RESP;
                if (result == 1) strcpy(response.message, "Error: Minimum initial deposit is 1000.");
                else if (result == 2) strcpy(response.message, "Error: Maximum number of accounts reached.");
                else strcpy(response.message, "Unknown error during account opening.");
            }
            break;
        }
        case CLOSE_ACCOUNT_REQ: {
            int result = close_account_logic(request.account_number, request.pin);
            if (result == 0) {
                response.type = SUCCESS_RESP;
                strcpy(response.message, "Account closed successfully.");
                printf("[THREAD %p] Closed account: %s\n", (void*)thread_id, request.account_number);
            } else {
                response.type = ERROR_RESP;
                if (result == 1) strcpy(response.message, "Error: Account not found or incorrect PIN.");
                else if (result == 3) strcpy(response.message, "Error: Account is already closed.");
                else strcpy(response.message, "Unknown error during account closing.");
            }
            break;
        }
        case WITHDRAW_REQ: {
            double new_bal;
            int result = withdraw_logic(request.account_number, request.pin, request.amount, &new_bal);
            if (result == 0) {
                response.type = SUCCESS_RESP;
                snprintf(response.message, sizeof(response.message), "Withdrawal of %.2f successful. New balance: %.2f", request.amount, new_bal);
                response.balance = new_bal;
                printf("[THREAD %p] Withdrew %.2f from %s. New balance: %.2f\n", (void*)thread_id, request.amount, request.account_number, new_bal);
            } else {
                response.type = ERROR_RESP;
                if (result == 1) strcpy(response.message, "Error: Withdrawal amount must be a multiple of 500.");
                else if (result == 2) strcpy(response.message, "Error: Insufficient funds. Minimum balance of 1000 must be maintained.");
                else if (result == 3) strcpy(response.message, "Error: Account not found or incorrect PIN.");
                else if (result == 4) strcpy(response.message, "Error: Account is closed.");
                else strcpy(response.message, "Unknown error during withdrawal.");
            }
            break;
        }
        case DEPOSIT_REQ: {
            double new_bal;
            int result = deposit_logic(request.account_number, request.pin, request.amount, &new_bal);
            if (result == 0) {
                response.type = SUCCESS_RESP;
                snprintf(response.message, sizeof(response.message), "Deposit of %.2f successful. New balance: %.2f", request.amount, new_bal);
                response.balance = new_bal;
                printf("[THREAD %p] Deposited %.2f to %s. New balance: %.2f\n", (void*)thread_id, request.amount, request.account_number, new_bal);
            } else {
                response.type = ERROR_RESP;
                if (result == 1) strcpy(response.message, "Error: Minimum deposit amount is 500.");
                else if (result == 2) strcpy(response.message, "Error: Account not found or incorrect PIN.");
                else if (result == 4) strcpy(response.message, "Error: Account is closed.");
                else strcpy(response.message, "Unknown error during deposit.");
            }
            break;
        }
        case CHECK_BALANCE_REQ: {
            double balance_out;
            int result = check_balance_logic(request.account_number, request.pin, &balance_out);
            if (result == 0) {
                response.type = BALANCE_INFO_RESP;
                snprintf(response.message, sizeof(response.message), "Current balance: %.2f", balance_out);
                response.balance = balance_out;
                printf("[THREAD %p] Checked balance for %s: %.2f\n", (void*)thread_id, request.account_number, balance_out);
            } else {
                response.type = ERROR_RESP;
                if (result == 1) strcpy(response.message, "Error: Account not found or incorrect PIN.");
                else if (result == 2) strcpy(response.message, "Error: Account is closed.");
                else strcpy(response.message, "Unknown error during balance check.");
            }
            break;
        }
        case VIEW_STATEMENT_REQ: {
            Transaction temp_transactions[5]; // Temporary array to hold transactions
            int temp_count;
            int result = statement_logic(request.account_number, request.pin, temp_transactions, &temp_count);
            if (result == 0) {
                response.type = STATEMENT_INFO_RESP;
                response.transaction_count = temp_count;
                for (int i = 0; i < temp_count; i++) {
                    response.transactions[i] = temp_transactions[i];
                }
                strcpy(response.message, "Transaction History:");
                printf("[THREAD %p] Viewed statement for %s. Transactions: %d\n", (void*)thread_id, request.account_number, temp_count);
            } else {
                response.type = ERROR_RESP;
                if (result == 1) strcpy(response.message, "Error: Account not found or incorrect PIN.");
                else if (result == 2) strcpy(response.message, "Error: Account is closed.");
                else strcpy(response.message, "Unknown error during statement view.");
            }
            break;
        }
        case FIND_ACCOUNT_BY_NUMBER_REQ: {
            char details_buffer[MAX_BUFFER_SIZE];
            int result = find_account_by_number_logic(request.search_string, details_buffer);
            if (result == 0) {
                response.type = ACCOUNT_LIST_INFO_RESP;
                strcpy(response.found_accounts_details, details_buffer);
                printf("[THREAD %p] Found account by number: %s\n", (void*)thread_id, request.search_string);
            } else {
                response.type = NO_ACCOUNTS_FOUND_RESP;
                snprintf(response.message, sizeof(response.message), "Account with number '%s' not found.", request.search_string);
            }
            break;
        }
        case FIND_ACCOUNTS_BY_NAME_REQ: {
            char details_buffer[MAX_BUFFER_SIZE];
            int result = find_accounts_by_name_logic(request.search_string, details_buffer);
            if (result == 0) {
                response.type = ACCOUNT_LIST_INFO_RESP;
                strcpy(response.found_accounts_details, details_buffer);
                printf("[THREAD %p] Found accounts by name: %s\n", (void*)thread_id, request.search_string);
            } else {
                response.type = NO_ACCOUNTS_FOUND_RESP;
                snprintf(response.message, sizeof(response.message), "No accounts found with the name '%s'.", request.search_string);
            }
            break;
        }
        case EXIT_REQ:
            response.type = SUCCESS_RESP;
            strcpy(response.message, "Exit request received (server remains active).");
            printf("[THREAD %p] Client %s:%d sent EXIT_REQ.\n", (void*)thread_id, inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));
            break;
        default:
            response.type = ERROR_RESP;
            strcpy(response.message, "Unknown request type.");
            fprintf(stderr, "[THREAD %p] Unknown request type %d from client %s:%d.\n", (void*)thread_id, request.type, inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));
            break;
    }

    // Release mutex after accessing shared banking data
    pthread_mutex_unlock(&accounts_mutex);

    // Send the response back to the client using sendto for UDP
    if (sendto(current_task->request.client_socket_fd_placeholder, &response, sizeof(ServerResponse), 0, (struct sockaddr *)&client_addr, client_addr_len) < 0) {
        perror("[THREAD] Sendto response error");
    }

    // UDP server doesn't close client sockets per request, as it's connectionless.
    // The main socket remains open.
    return NULL; // Task completed, worker thread will return to pool and await next task
}

// --- Thread Pool Implementations (from server1.c, adapted for UDP) ---

// Worker thread function: continuously fetches tasks from the queue and executes them
void *threadpool_worker(void *arg) {
    threadpool_t *pool = (threadpool_t *)arg;
    
    pthread_t self_id = pthread_self();

    while (1) {
        pthread_mutex_lock(&(pool->lock));

        while (pool->count == 0 && !pool->shutdown) {
            pthread_cond_wait(&(pool->notify), &(pool->lock));
        }

        if (pool->shutdown && pool->count == 0) {
            pthread_mutex_unlock(&(pool->lock));
            printf("[THREAD %p] Shutting down.\n", (void *)self_id);
            pthread_exit(NULL);
        }
        
        // Retrieve the task (ClientRequest + client_addr)
        task_t *task_ptr = &pool->queue[pool->head]; // Get pointer to task in queue
        
        // Dynamically allocate a new task_t to pass to handle_client_request
        // This ensures the data is stable even if the queue position changes
        task_t *new_task = malloc(sizeof(task_t));
        if (new_task == NULL) {
            perror("Failed to allocate memory for task in worker");
            // Log error, and potentially try again or handle gracefully
            pthread_mutex_unlock(&(pool->lock));
            continue; 
        }
        memcpy(new_task, task_ptr, sizeof(task_t)); // Copy the task data

        pool->head = (pool->head + 1) % pool->max_queue;
        pool->count--;

        pthread_mutex_unlock(&(pool->lock));

        // Call the specific banking request handler
        handle_client_request((void*)new_task); // handle_client_request will free new_task
    }
    return NULL;
}

// Creates and initializes the thread pool
threadpool_t *threadpool_create(int num_threads, int max_queue_size) {
    threadpool_t *pool;
    int i;

    if (num_threads <= 0 || max_queue_size <= 0) {
        fprintf(stderr, "Invalid thread pool parameters: num_threads=%d, max_queue_size=%d. Must be positive.\n", num_threads, max_queue_size);
        return NULL;
    }

    pool = (threadpool_t *)malloc(sizeof(threadpool_t));
    if (pool == NULL) {
        perror("Failed to allocate threadpool_t structure");
        return NULL;
    }

    pool->max_threads = num_threads;
    pool->max_queue = max_queue_size;
    pool->head = 0;
    pool->tail = 0;
    pool->count = 0;
    pool->shutdown = 0;
    pool->started = 0;

    pool->threads = (pthread_t *)malloc(sizeof(pthread_t) * num_threads);
    pool->queue = (task_t *)malloc(sizeof(task_t) * max_queue_size);

    if ((pool->threads == NULL) || (pool->queue == NULL)) {
        perror("Failed to allocate memory for threads or queue");
        free(pool->threads);
        free(pool->queue);
        free(pool);
        return NULL;
    }

    if (pthread_mutex_init(&(pool->lock), NULL) != 0 ||
        pthread_cond_init(&(pool->notify), NULL) != 0) {
        perror("Failed to initialize mutex or condition variable");
        free(pool->threads);
        free(pool->queue);
        free(pool);
        return NULL;
    }

    for (i = 0; i < num_threads; i++) {
        if (pthread_create(&(pool->threads[i]), NULL, threadpool_worker, (void *)pool) != 0) {
            perror("Failed to create worker thread");
            threadpool_destroy(pool, 0);
            return NULL;
        }
        pool->started++;
    }

    return pool;
}

// Destroys the thread pool, joining all worker threads and cleaning up resources
void threadpool_destroy(threadpool_t *pool, int graceful_shutdown) {
    int i;

    if (pool == NULL) {
        return;
    }

    pthread_mutex_lock(&(pool->lock));
    pool->shutdown = 1;
    pthread_mutex_unlock(&(pool->lock));

    pthread_cond_broadcast(&(pool->notify)); // Wake up all waiting threads

    for (i = 0; i < pool->started; i++) {
        pthread_join(pool->threads[i], NULL);
    }

    pthread_mutex_destroy(&(pool->lock));
    pthread_cond_destroy(&(pool->notify));

    free(pool->threads);
    free(pool->queue);
    free(pool);
    printf("Thread pool destroyed.\n");
}

// Adds a new task (client request and address) to the thread pool queue
int threadpool_add_task(threadpool_t *pool, ClientRequest *req, struct sockaddr_in *addr, socklen_t addr_len) {
    pthread_mutex_lock(&(pool->lock));

    if (pool->shutdown) {
        pthread_mutex_unlock(&(pool->lock));
        fprintf(stderr, "Cannot add task, thread pool is shutting down.\n");
        return -1;
    }

    if (pool->count == pool->max_queue) {
        pthread_mutex_unlock(&(pool->lock));
        fprintf(stderr, "Task queue is full. Dropping request from %s:%d.\n", inet_ntoa(addr->sin_addr), ntohs(addr->sin_port));
        return -2;
    }
    
    // Store the client request and address directly in the queue
    memcpy(&pool->queue[pool->tail].request, req, sizeof(ClientRequest));
    memcpy(&pool->queue[pool->tail].client_addr, addr, addr_len);
    pool->queue[pool->tail].client_addr_len = addr_len;

    pool->tail = (pool->tail + 1) % pool->max_queue;
    pool->count++;

    pthread_cond_signal(&(pool->notify));

    pthread_mutex_unlock(&(pool->lock));
    return 0;
}

// --- Main Server Function ---

int main() {
    int server_fd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_addr_len = sizeof(client_addr);
    threadpool_t *pool = NULL;
    ClientRequest request;

    // Initialize mutex for banking accounts
    if (pthread_mutex_init(&accounts_mutex, NULL) != 0) {
        perror("Server: Mutex initialization failed for banking accounts");
        exit(EXIT_FAILURE);
    }

    // Load account data at startup
    load_accounts();

    // Create UDP socket
    server_fd = socket(AF_INET, SOCK_DGRAM, 0); // SOCK_DGRAM for UDP
    if (server_fd == 0) {
        perror("Socket failed");
        exit(EXIT_FAILURE);
    }

    int opt = 1;
    // SO_REUSEADDR is good practice even for UDP bind
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt))) {
        perror("setsockopt failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(SERVER_PORT); // Using SERVER_PORT from banking.h

    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("Bind failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    printf("UDP Server listening on port %d...\n", SERVER_PORT);

    pool = threadpool_create(THREAD_POOL_SIZE, TASK_QUEUE_SIZE);
    if (pool == NULL) {
        fprintf(stderr, "Failed to create thread pool. Exiting server.\n");
        close(server_fd);
        exit(EXIT_FAILURE);
    }
    printf("Thread pool created with %d threads and queue size %d.\n", THREAD_POOL_SIZE, TASK_QUEUE_SIZE);

    // Main UDP server loop: receive datagrams and add to thread pool
    while (1) {
        ssize_t bytes_received = recvfrom(server_fd, &request, sizeof(ClientRequest), 0, (struct sockaddr *)&client_addr, &client_addr_len);
        
        if (bytes_received < 0) {
            perror("Recvfrom failed");
            continue;
        }
        if (bytes_received < sizeof(ClientRequest)) {
            fprintf(stderr, "Received malformed request (size: %zd, expected: %zu) from %s:%d. Dropping.\n", 
                    bytes_received, sizeof(ClientRequest), inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));
            continue;
        }

        printf("Received request from client! IP: %s, Port: %d. Size: %zd bytes.\n", 
               inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port), bytes_received);

        // Store the main server_fd in the request structure as a placeholder.
        // The handle_client_request function will use this to send back responses.
        // This is a hacky way to pass the socket to the worker, as UDP is connectionless.
        request.client_socket_fd_placeholder = server_fd; 
        
        if (threadpool_add_task(pool, &request, &client_addr, client_addr_len) != 0) {
            fprintf(stderr, "Failed to add client request from %s:%d to thread pool. Request dropped.\n", inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));
        }
    }

    // Cleanup (This part is often handled by signal handlers in real-world servers)
    threadpool_destroy(pool, 1); // Clean up the thread pool gracefully

    // Save data before exiting main loop (e.g., if a signal handler triggers exit)
    save_accounts();
    // Free dynamically allocated account numbers
    for (int i = 0; i < num_accounts; i++) {
        if (accounts[i].account_number != NULL) {
            free(accounts[i].account_number);
            accounts[i].account_number = NULL;
        }
    }
    pthread_mutex_destroy(&accounts_mutex);
    close(server_fd);

    return 0;
}