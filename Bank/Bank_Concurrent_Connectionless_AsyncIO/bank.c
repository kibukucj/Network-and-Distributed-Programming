#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#include "bank.h"

#define MAX_ACCOUNTS 1000
Account accounts[MAX_ACCOUNTS];
int account_count = 0;

static void log_transaction(Account *acc, const char *type, double amount) {
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    char buf[64];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", t);

    snprintf(acc->statement + strlen(acc->statement),
             sizeof(acc->statement) - strlen(acc->statement),
             "%s - %s: %.2f\n", buf, type, amount);
}

static const char *generate_account_number() {
    static char number[16];
    snprintf(number, sizeof(number), "ACC%04d", account_count + 1);
    return number;
}

int open_account(const char *name, const char *id, const char *type,
                 double initial_deposit, const char *pin, char *response) {
    if (account_count >= MAX_ACCOUNTS) {
        snprintf(response, RESPONSE_SIZE, "ERR,Account limit reached;\n");
        return 0;
    }

    Account acc;
    strncpy(acc.name, name, sizeof(acc.name));
    strncpy(acc.id, id, sizeof(acc.id));
    strncpy(acc.type, type, sizeof(acc.type));
    strncpy(acc.account_number, generate_account_number(), sizeof(acc.account_number));
    acc.balance = initial_deposit;
    strncpy(acc.pin, pin, sizeof(acc.pin));
    acc.statement[0] = '\0';
    log_transaction(&acc, "Initial Deposit", initial_deposit);

    accounts[account_count++] = acc;

    snprintf(response, RESPONSE_SIZE, "OK,Account Number:%s,PIN:%s;\n", acc.account_number, acc.pin);
    return 1;
}

int close_account(const char *acc_no, const char *pin, char *response) {
    for (int i = 0; i < account_count; i++) {
        if (strcmp(accounts[i].account_number, acc_no) == 0 && strcmp(accounts[i].pin, pin) == 0) {
            for (int j = i; j < account_count - 1; j++) {
                accounts[j] = accounts[j + 1];
            }
            account_count--;
            snprintf(response, RESPONSE_SIZE, "OK,Account Closed;\n");
            return 1;
        }
    }
    snprintf(response, RESPONSE_SIZE, "ERR,Invalid Account or PIN;\n");
    return 0;
}

int deposit(const char *acc_no, double amount, char *response) {
    for (int i = 0; i < account_count; i++) {
        if (strcmp(accounts[i].account_number, acc_no) == 0) {
            accounts[i].balance += amount;
            log_transaction(&accounts[i], "Deposit", amount);
            snprintf(response, RESPONSE_SIZE, "OK,Deposited:%.2f,New Balance:%.2f;\n", amount, accounts[i].balance);
            return 1;
        }
    }
    snprintf(response, RESPONSE_SIZE, "ERR,Account not found;\n");
    return 0;
}

int withdraw(const char *acc_no, const char *pin, double amount, char *response) {
    for (int i = 0; i < account_count; i++) {
        if (strcmp(accounts[i].account_number, acc_no) == 0 && strcmp(accounts[i].pin, pin) == 0) {
            if (accounts[i].balance >= amount) {
                accounts[i].balance -= amount;
                log_transaction(&accounts[i], "Withdrawal", amount);
                snprintf(response, RESPONSE_SIZE, "OK,Withdrawn:%.2f,Remaining Balance:%.2f;\n", amount, accounts[i].balance);
                return 1;
            } else {
                snprintf(response, RESPONSE_SIZE, "ERR,Insufficient funds;\n");
                return 0;
            }
        }
    }
    snprintf(response, RESPONSE_SIZE, "ERR,Invalid Account or PIN;\n");
    return 0;
}

int check_balance(const char *acc_no, const char *pin, char *response) {
    for (int i = 0; i < account_count; i++) {
        if (strcmp(accounts[i].account_number, acc_no) == 0 && strcmp(accounts[i].pin, pin) == 0) {
            snprintf(response, RESPONSE_SIZE, "OK,Balance:%.2f;\n", accounts[i].balance);
            return 1;
        }
    }
    snprintf(response, RESPONSE_SIZE, "ERR,Invalid Account or PIN;\n");
    return 0;
}

int get_statement(const char *acc_no, const char *pin, char *response, int max_len) {
    for (int i = 0; i < account_count; i++) {
        if (strcmp(accounts[i].account_number, acc_no) == 0 && strcmp(accounts[i].pin, pin) == 0) {
            snprintf(response, max_len, "OK,Statement:\n%s;\n", accounts[i].statement);
            return 1;
        }
    }
    snprintf(response, max_len, "ERR,Invalid Account or PIN;\n");
    return 0;
}

void save_accounts_to_file(const char *filename) {
    FILE *fp = fopen(filename, "wb");
    if (fp == NULL) return;
    fwrite(&account_count, sizeof(int), 1, fp);
    fwrite(accounts, sizeof(Account), account_count, fp);
    fclose(fp);
}

void load_accounts_from_file(const char *filename) {
    FILE *fp = fopen(filename, "rb");
    if (fp == NULL) return;
    fread(&account_count, sizeof(int), 1, fp);
    fread(accounts, sizeof(Account), account_count, fp);
    fclose(fp);
}
