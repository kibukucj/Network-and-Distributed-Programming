#ifndef BANK_H
#define BANK_H

#define MAX_ACCOUNTS 1000
#define RESPONSE_SIZE 1024

typedef struct {
    char name[100];
    char id[20]; 
    char type[20];
    char account_number[16];
    double balance;
    char pin[10];
    char statement[2048];  // added statement buffer for transaction logs
} Account;

// Returns 1 on success, 0 on failure
int open_account(const char *name, const char *id, const char *type,
                 double initial_deposit, const char *pin, char *response);

int close_account(const char *acc_no, const char *pin, char *response);

int deposit(const char *acc_no, double amount, char *response);

int withdraw(const char *acc_no, const char *pin, double amount, char *response);

int check_balance(const char *acc_no, const char *pin, char *response);

int get_statement(const char *acc_no, const char *pin, char *output, int size);

void save_accounts_to_file(const char *filename);

void load_accounts_from_file(const char *filename);

#endif
