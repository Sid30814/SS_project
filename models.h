#ifndef MODELS_H
#define MODELS_H

// --- ENUMS ---

typedef enum {
    ROLE_CUSTOMER,
    ROLE_EMPLOYEE,
    ROLE_MANAGER,
    ROLE_ADMINISTRATOR
} UserRole;

typedef enum {
    ACTIVE,
    DEACTIVATED // Defined DEACTIVATED status
} UserStatus;

typedef enum {
    TXN_DEPOSIT,
    TXN_WITHDRAWAL,
    TXN_TRANSFER
} TransactionType;

typedef enum {
    LOAN_PENDING,
    LOAN_APPROVED,
    LOAN_REJECTED
} LoanStatus;

// --- STRUCTS ---

typedef struct {
    int userID;
    char username[MAX_USERNAME];
    char password_hash[MAX_PASSWORD_HASH]; // FIX: Added password_hash
    char name[MAX_NAME];
    int accountID;
    UserRole role;
    UserStatus status; // FIX: Added status
} User;

typedef struct {
    int accountID;
    double balance;
    // Note: account number will be the same as accountID for simplicity
} Account;

typedef struct {
    int transactionID;
    long timestamp; // epoch time
    int sourceAccountID;
    int targetAccountID; // 0 for Deposit/Withdrawal
    TransactionType type;
    double amount;
} Transaction;

typedef struct {
    int loanID;
    int customerID;
    double amount;
    LoanStatus status;
    int assignedEmployeeID; // Employee responsible for processing
    // More details like term, interest, etc.
} Loan;

typedef struct {
    int feedbackID;
    int customerID;
    long timestamp;
    char message[500];
    // More details like rating, category, etc.
} Feedback;

#endif // MODELS_H

