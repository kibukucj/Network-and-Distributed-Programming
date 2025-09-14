#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <stdbool.h>

#define MAX_ACCOUNTS 100
#define DATA_FILE "bank_data.txt" // File to store account data

typedef struct {
    char name[50];
    char national_id[20];
    char account_type[10]; // "savings" or "checking"
    char* account_number;  // Dynamically allocated account number
    int pin;             // Unique PIN
    double balance;
    struct Transaction {
        char type[7]; // "deposit" or "withdraw"
        double amount;
    } transactions[5];
    int transaction_count; // Keep track of the number of transactions
} Account;

Account accounts[MAX_ACCOUNTS];
int num_accounts = 0;

char* generate_account_number() {
    time_t t;
    srand((unsigned) time(&t));
    long long random_num = time(NULL) + (rand() % 10000);
    char* acc_num = malloc(15);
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

char* open_account(char name[], char national_id[], char account_type[], double initial_deposit) {
    if (initial_deposit < 1000) {
        printf("Error: Minimum initial deposit is 1000.\n");
        return NULL;
    }

    if (num_accounts >= MAX_ACCOUNTS) {
        printf("Error: Maximum number of accounts reached.\n");
        return NULL;
    }

    Account* new_account = malloc(sizeof(Account));
    if (new_account == NULL) {
        perror("Failed to allocate memory for new account");
        exit(EXIT_FAILURE);
    }
    strcpy(new_account->name, name);
    strcpy(new_account->national_id, national_id);
    strcpy(new_account->account_type, account_type);
    new_account->account_number = generate_account_number();
    new_account->pin = generate_pin();
    new_account->balance = initial_deposit;
    new_account->transaction_count = 0;

    accounts[num_accounts++] = *new_account;
    free(new_account);

    printf("Account created successfully!\n");
    printf("Account Number: %s\n", accounts[num_accounts - 1].account_number);
    printf("PIN: %d\n", accounts[num_accounts - 1].pin);

    return accounts[num_accounts - 1].account_number;
}

int close_account(char account_number[], int pin) {
    for (int i = 0; i < num_accounts; i++) {
        if (accounts[i].account_number != NULL && strcmp(accounts[i].account_number, account_number) == 0 && accounts[i].pin == pin) {
            accounts[i].balance = -1; // Mark as closed
            printf("Account %s closed successfully.\n", account_number);
            return 0; // Success
        }
    }
    printf("Error: Account not found or incorrect PIN.\n");
    return 1; // Failure
}

int withdraw(char account_number[], int pin, double amount) {
    for (int i = 0; i < num_accounts; i++) {
        if (accounts[i].account_number != NULL && strcmp(accounts[i].account_number, account_number) == 0 && accounts[i].pin == pin && accounts[i].balance != -1) {
            if ((int)amount % 500 != 0) {
                printf("Error: Withdrawal amount must be a multiple of 500.\n");
                return 1; // Failure
            }
            if (accounts[i].balance - amount < 1000) {
                printf("Error: Insufficient funds. Minimum balance of 1000 must be maintained.\n");
                return 1; // Failure
            }
            accounts[i].balance -= amount;
            printf("Withdrawal of %.2f successful. New balance: %.2f\n", amount, accounts[i].balance);
            if (accounts[i].transaction_count < 5) {
                strncpy(accounts[i].transactions[accounts[i].transaction_count].type, "withdraw", sizeof(accounts[i].transactions[accounts[i].transaction_count].type) - 1);
                accounts[i].transactions[accounts[i].transaction_count].type[sizeof(accounts[i].transactions[accounts[i].transaction_count].type) - 1] = '\0';
                accounts[i].transactions[accounts[i].transaction_count].amount = amount;
                accounts[i].transaction_count++;
            } else {
                for (int j = 0; j < 4; j++) {
                    accounts[i].transactions[j] = accounts[i].transactions[j + 1];
                }
                strncpy(accounts[i].transactions[4].type, "withdraw", sizeof(accounts[i].transactions[4].type) - 1);
                accounts[i].transactions[4].type[sizeof(accounts[i].transactions[4].type) - 1] = '\0';
                accounts[i].transactions[4].amount = amount;
            }
            return 0; // Success
        } else if (accounts[i].account_number != NULL && strcmp(accounts[i].account_number, account_number) == 0 && accounts[i].pin == pin && accounts[i].balance == -1) {
            printf("Error: Account %s is closed.\n", account_number);
            return 1; // Failure
        }
    }
    printf("Error: Account not found or incorrect PIN.\n");
    return 1; // Failure
}

int deposit(char account_number[], int pin, double amount) {
    for (int i = 0; i < num_accounts; i++) {
        if (accounts[i].account_number != NULL && strcmp(accounts[i].account_number, account_number) == 0 && accounts[i].pin == pin && accounts[i].balance != -1) {
            if (amount < 500) {
                printf("Error: Minimum deposit amount is 500.\n");
                return 1; // Failure
            }
            accounts[i].balance += amount;
            printf("Deposit of %.2f successful. New balance: %.2f\n", amount, accounts[i].balance);
            if (accounts[i].transaction_count < 5) {
                strncpy(accounts[i].transactions[accounts[i].transaction_count].type, "deposit", sizeof(accounts[i].transactions[accounts[i].transaction_count].type) - 1);
                accounts[i].transactions[accounts[i].transaction_count].type[sizeof(accounts[i].transactions[accounts[i].transaction_count].type) - 1] = '\0';
                accounts[i].transactions[accounts[i].transaction_count].amount = amount;
                accounts[i].transaction_count++;
            } else {
                for (int j = 0; j < 4; j++) {
                    accounts[i].transactions[j] = accounts[i].transactions[j + 1];
                }
                strncpy(accounts[i].transactions[4].type, "deposit", sizeof(accounts[i].transactions[4].type) - 1);
                accounts[i].transactions[4].type[sizeof(accounts[i].transactions[4].type) - 1] = '\0';
            }
            return 0; // Success
        } else if (accounts[i].account_number != NULL && strcmp(accounts[i].account_number, account_number) == 0 && accounts[i].pin == pin && accounts[i].balance == -1) {
            printf("Error: Account %s is closed.\n", account_number);
            return 1; // Failure
        }
    }
    printf("Error: Account not found or incorrect PIN.\n");
    return 1; // Failure
}

int check_balance(char account_number[], int pin) {
    for (int i = 0; i < num_accounts; i++) {
        if (accounts[i].account_number != NULL && strcmp(accounts[i].account_number, account_number) == 0 && accounts[i].pin == pin && accounts[i].balance != -1) {
            printf("Current balance for account %s: %.2f\n", account_number, accounts[i].balance);
            return 0; // Success
        } else if (accounts[i].account_number != NULL && strcmp(accounts[i].account_number, account_number) == 0 && accounts[i].pin == pin && accounts[i].balance == -1) {
            printf("Error: Account %s is closed.\n", account_number);
            return 1; // Failure
        }
    }
    printf("Error: Account not found or incorrect PIN.\n");
    return 1; // Failure
}

int statement(char account_number[], int pin) {
    for (int i = 0; i < num_accounts; i++) {
        if (accounts[i].account_number != NULL && strcmp(accounts[i].account_number, account_number) == 0 && accounts[i].pin == pin && accounts[i].balance != -1) {
            printf("Transaction History for Account %s:\n", account_number);
            for (int j = 0; j < accounts[i].transaction_count; j++) {
                printf("%s: %.2f\n", accounts[i].transactions[j].type, accounts[i].transactions[j].amount);
            }
            return 0; // Success
        } else if (accounts[i].account_number != NULL && strcmp(accounts[i].account_number, account_number) == 0 && accounts[i].pin == pin && accounts[i].balance == -1) {
            printf("Error: Account %s is closed.\n", account_number);
            return 1; // Failure
        }
    }
    printf("Error: Account not found or incorrect PIN.\n");
    return 1; // Failure
}

// Function to find accounts by name
void find_accounts_by_name(char search_name[]) {
    bool found = false;
    printf("Accounts matching name '%s':\n", search_name);
    for (int i = 0; i < num_accounts; i++) {
        if (accounts[i].account_number != NULL && accounts[i].balance != -1 && strstr(accounts[i].name, search_name) != NULL) {
            printf("  Account Number: %s, Name: %s, Type: %s, Balance: %.2f\n",
                   accounts[i].account_number, accounts[i].name, accounts[i].account_type, accounts[i].balance);
            found = true;
        }
    }
    if (!found) {
        printf("No accounts found with the name '%s'.\n", search_name);
    }
}

// Function to find an account by account number
void find_account_by_number(char search_number[]) {
    for (int i = 0; i < num_accounts; i++) {
        if (accounts[i].account_number != NULL && strcmp(accounts[i].account_number, search_number) == 0 && accounts[i].balance != -1) {
            printf("Account found:\n");
            printf("  Account Number: %s, Name: %s, Type: %s, Balance: %.2f\n",
                   accounts[i].account_number, accounts[i].name, accounts[i].account_type, accounts[i].balance);
            return;
        }
    }
    printf("Account with number '%s' not found.\n", search_number);
}

// Function to save account data to a text file
void save_accounts() {
    FILE* fp = fopen(DATA_FILE, "w");
    if (fp == NULL) {
        perror("Error opening file for writing");
        return;
    }

    // Write the number of accounts
    fprintf(fp, "%d\n", num_accounts);

    // Write each account
    for (int i = 0; i < num_accounts; i++) {
        fprintf(fp, "%s\n", accounts[i].name);
        fprintf(fp, "%s\n", accounts[i].national_id);
        fprintf(fp, "%s\n", accounts[i].account_type);
        fprintf(fp, "%s\n", accounts[i].account_number);
        fprintf(fp, "%d\n", accounts[i].pin);
        fprintf(fp, "%lf\n", accounts[i].balance);
        fprintf(fp, "%d\n", accounts[i].transaction_count);
        for(int j = 0; j < accounts[i].transaction_count; j++){
             fprintf(fp, "%s\n", accounts[i].transactions[j].type);
             fprintf(fp, "%lf\n", accounts[i].transactions[j].amount);
        }
    }

    fclose(fp);
    printf("Account data saved successfully.\n");
}

// Function to load account data from a text file
void load_accounts() {
    FILE* fp = fopen(DATA_FILE, "r");
    if (fp == NULL) {
        perror("Error opening file for reading.  Starting with no accounts.\n");
        return; // No file, start with empty data
    }

    // Read the number of accounts
    if (fscanf(fp, "%d\n", &num_accounts) != 1) {
        perror("Error reading number of accounts");
        num_accounts = 0; // Ensure num_accounts is 0 on error
        fclose(fp);
        return;
    }

    // Read each account
    for (int i = 0; i < num_accounts; i++) {
        // Allocate memory for account number.  We read the string later.
        accounts[i].account_number = malloc(15);
        if (accounts[i].account_number == NULL) {
            perror("Failed to allocate memory for account number");
            exit(EXIT_FAILURE);
        }

        if (fscanf(fp, "%49[^\n]\n", accounts[i].name) != 1) {
            perror("Error reading account name");
            break; // Exit loop, handle error
        }
        if (fscanf(fp, "%19[^\n]\n", accounts[i].national_id) != 1) {
            perror("Error reading national ID");
            break;
        }
        if (fscanf(fp, "%9[^\n]\n", accounts[i].account_type) != 1) {
            perror("Error reading account type");
            break;
        }
        if (fscanf(fp, "%14[^\n]\n", accounts[i].account_number) != 1) {
            perror("Error reading account number");
            break;
        }
        if (fscanf(fp, "%d\n", &accounts[i].pin) != 1) {
            perror("Error reading PIN");
            break;
        }
        if (fscanf(fp, "%lf\n", &accounts[i].balance) != 1) {
            perror("Error reading balance");
            break;
        }
        if (fscanf(fp, "%d\n", &accounts[i].transaction_count) != 1) {
            perror("Error reading transaction count");
            break;
        }
        for(int j = 0; j < accounts[i].transaction_count; j++){
            if (fscanf(fp, "%6[^\n]\n", accounts[i].transactions[j].type) != 1)
            {
                perror("Error reading transaction type");
                break;
            }
            if (fscanf(fp, "%lf\n", &accounts[i].transactions[j].amount) != 1)
            {
                 perror("Error reading transaction amount");
                 break;
            }
        }
    }

    fclose(fp);
    printf("Account data loaded successfully.\n");
}

int main() {
    int choice;
    char name[50], national_id[20], account_type[10], account_number_input[15], search_name_input[50];
    int pin;
    double amount, initial_deposit;

    // Load account data from file at the start
    load_accounts();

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
        scanf("%d", &choice);
        while (getchar() != '\n');

        switch (choice) {
            case 1:
                printf("Enter Name: ");
                fgets(name, sizeof(name), stdin);
                name[strcspn(name, "\n")] = 0; // Remove trailing newline

                printf("Enter National ID: ");
                fgets(national_id, sizeof(national_id), stdin);
                national_id[strcspn(national_id, "\n")] = 0;

                printf("Enter Account Type (savings/checking): ");
                fgets(account_type, sizeof(account_type), stdin);
                account_type[strcspn(account_type, "\n")] = 0;

                printf("Enter Initial Deposit (minimum 1000): ");
                if (scanf("%lf", &initial_deposit) == 1) {
                    while (getchar() != '\n'); // Consume trailing newline
                    open_account(name, national_id, account_type, initial_deposit);
                } else {
                    printf("Invalid input for deposit.\n");
                    while (getchar() != '\n'); // Clear input buffer
                }
                break;
            case 2:
                printf("Enter Account Number to Close: ");
                fgets(account_number_input, sizeof(account_number_input), stdin);
                account_number_input[strcspn(account_number_input, "\n")] = 0;
                printf("Enter PIN: ");
                if (scanf("%d", &pin) == 1) {
                    while (getchar() != '\n');
                    close_account(account_number_input, pin);
                } else {
                    printf("Invalid input for PIN.\n");
                    while (getchar() != '\n');
                }
                break;
            case 3:
                printf("Enter Account Number: ");
                fgets(account_number_input, sizeof(account_number_input), stdin);
                account_number_input[strcspn(account_number_input, "\n")] = 0;
                printf("Enter PIN: ");
                if (scanf("%d", &pin) == 1) {
                    printf("Enter Withdrawal Amount (multiple of 500): ");
                    if (scanf("%lf", &amount) == 1) {
                        while (getchar() != '\n');
                        withdraw(account_number_input, pin, amount);
                    } else {
                        printf("Invalid input for withdrawal amount.\n");
                        while (getchar() != '\n');
                    }
                } else {
                    printf("Invalid input for PIN.\n");
                    while (getchar() != '\n');
                }
                break;
            case 4:
                printf("Enter Account Number: ");
                fgets(account_number_input, sizeof(account_number_input), stdin);
                account_number_input[strcspn(account_number_input, "\n")] = 0;
                printf("Enter PIN: ");
                if (scanf("%d", &pin) == 1) {
                    printf("Enter Deposit Amount (minimum 500): ");
                    if (scanf("%lf", &amount) == 1) {
                        while (getchar() != '\n');
                        deposit(account_number_input, pin, amount);
                    } else {
                        printf("Invalid input for deposit amount.\n");
                        while (getchar() != '\n');
                    }
                } else {
                    printf("Invalid input for PIN.\n");
                    while (getchar() != '\n');
                }
                break;
            case 5:
                printf("Enter Account Number: ");
                fgets(account_number_input, sizeof(account_number_input), stdin);
                account_number_input[strcspn(account_number_input, "\n")] = 0;
                printf("Enter PIN: ");
                if (scanf("%d", &pin) == 1) {
                    while (getchar() != '\n');
                    check_balance(account_number_input, pin);
                } else {
                    printf("Invalid input for PIN.\n");
                    while (getchar() != '\n');
                }
                break;
            case 6:
                printf("Enter Account Number: ");
                fgets(account_number_input, sizeof(account_number_input), stdin);
                account_number_input[strcspn(account_number_input, "\n")] = 0;
                printf("Enter PIN: ");
                if (scanf("%d", &pin) == 1) {
                    while (getchar() != '\n');
                    statement(account_number_input, pin);
                } else {
                    printf("Invalid input for PIN.\n");
                    while (getchar() != '\n');
                }
                break;
            case 7:
                printf("Enter Account Number to Search: ");
                fgets(account_number_input, sizeof(account_number_input), stdin);
                account_number_input[strcspn(account_number_input, "\n")] = 0;
                find_account_by_number(account_number_input);
                break;
            case 8:
                printf("Enter Name to Search: ");
                fgets(search_name_input, sizeof(search_name_input), stdin);
                search_name_input[strcspn(search_name_input, "\n")] = 0;
                find_accounts_by_name(search_name_input);
                break;
            case 9:
                // Save account data to file before exiting
                save_accounts();
                // Free dynamically allocated account numbers before exiting
                for (int i = 0; i < num_accounts; i++) {
                    if (accounts[i].account_number != NULL) {
                        free(accounts[i].account_number);
                        accounts[i].account_number = NULL;
                    }
                }
                printf("Exiting application.\n");
                break;
            default:
                printf("Invalid choice. Please try again.\n");
        }
    } while (choice != 9);

    return 0;
}
