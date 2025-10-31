#ifndef DATA_ACCESS_H
#define DATA_ACCESS_H

#include "models.h" // Provides User, Account, Transaction, etc.

// NOTE: Directory constants (USER_DATA_DIR, ACCOUNT_DATA_DIR, etc.) are 
// defined in config.h and should not be redefined here.

// --- System Setup Functions ---
int create_data_directories();
// Declaration is 'int', implementation in data_access.c must match.
int setup_initial_admin(); 

// --- User Access Functions ---
int authenticate_user(const char *username, const char *password, User *user_out);
int update_user_status(int userID, UserStatus status);
int create_user_and_account(UserRole role, const char *username, const char *password, const char *name);

// --- Account Access Functions ---
int read_account_record(int accountID, Account *account_out);

// --- Transaction Access Functions ---
// FIX: Added 'const' to match the implementation in data_access.c
int create_transaction_record(const Transaction *txn);
int get_customer_transactions(int accID, Transaction *txns, int max_txns);

// --- Loan Access Functions ---
int read_loan_record(int loanID, Loan *loan);
int write_loan_record(Loan *loan);
int assign_loan_to_employee(int loanID, int employeeID);
int process_loan_application(int loanID, LoanStatus status);

// --- Feedback Access Functions ---
int create_feedback_record(Feedback *feedback);

// --- Locking Functions ---
int lock_record(int fd);
int unlock_record(int fd);

#endif // DATA_ACCESS_H

