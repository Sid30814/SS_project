#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/file.h>
#include <errno.h>
#include <sys/stat.h> // For mkdir/S_IRWXU

#include "config.h"
#include "models.h"
#include "data_access.h"

// --- Helper Functions ---

// Placeholder for generating a hash (in a real app, this would use bcrypt or similar)
static void hash_password(const char *password, char *hashed_password) {
    // Very basic placeholder hash: just copy the password (INSECURE for production)
    strncpy(hashed_password, password, MAX_PASSWORD_HASH - 1);
    hashed_password[MAX_PASSWORD_HASH - 1] = '\0';
}

// --- File Locking Implementation ---

// Acquire an exclusive lock on the file descriptor
int lock_record(int fd) {
    struct flock fl;
    fl.l_type   = F_WRLCK;
    fl.l_whence = SEEK_SET;
    fl.l_start  = 0;
    fl.l_len    = 0; // Lock the entire file
    return fcntl(fd, F_SETLKW, &fl);
}

// Release the lock on the file descriptor
int unlock_record(int fd) {
    struct flock fl;
    fl.l_type   = F_UNLCK;
    fl.l_whence = SEEK_SET;
    fl.l_start  = 0;
    fl.l_len    = 0;
    return fcntl(fd, F_SETLKW, &fl);
}

// --- System Setup ---

// Creates the necessary data directories
int create_data_directories() {
    int result = 0;
    
    // Create 'data' directory if it doesn't exist
    if (mkdir("data", S_IRWXU) == -1 && errno != EEXIST) {
        perror("mkdir data");
        result = -1;
    }

    // Create subdirectories
    if (mkdir(USER_DATA_DIR, S_IRWXU) == -1 && errno != EEXIST) {
        perror("mkdir user_data_dir");
        result = -1;
    }
    if (mkdir(ACCOUNT_DATA_DIR, S_IRWXU) == -1 && errno != EEXIST) {
        perror("mkdir account_data_dir");
        result = -1;
    }
    if (mkdir(TRANSACTION_DATA_DIR, S_IRWXU) == -1 && errno != EEXIST) {
        perror("mkdir transaction_data_dir");
        result = -1;
    }
    if (mkdir(LOAN_DATA_DIR, S_IRWXU) == -1 && errno != EEXIST) {
        perror("mkdir loan_data_dir");
        result = -1;
    }
    if (mkdir(FEEDBACK_DATA_DIR, S_IRWXU) == -1 && errno != EEXIST) {
        perror("mkdir feedback_data_dir");
        result = -1;
    }

    return result;
}

// Creates the initial hardcoded administrator user if needed
// FIX: Changed return type from void to int to match the declaration in data_access.h
int setup_initial_admin() {
    // In a production system, this would check if the admin file exists
    // For simplicity, we assume success for testing
    printf("[data_access.c] INFO: Initial admin setup checked (Not fully implemented, using hardcoded auth).\n");
    return 0; // Return success code
}


// --- User/Account/Transaction CRUD Placeholders ---

// Simulates user authentication by checking hardcoded admin credentials
int authenticate_user(const char *username, const char *password, User *user_out) {
    // Hardcoded check for the admin user (ID 1, Account 1001) for initial testing
    if (strcmp(username, "admin") == 0 && strcmp(password, "adminpass") == 0) {
        user_out->userID = 1;
        user_out->accountID = 1001;
        user_out->role = ROLE_ADMINISTRATOR;
        user_out->status = ACTIVE; // FIX: User struct now has 'status'
        strcpy(user_out->name, "Super Admin");
        strcpy(user_out->username, "admin");
        return 0; // Success
    }
    // In a real system, you would read the user record file here
    return -1;
}

// Reads an account record from disk
int read_account_record(int accountID, Account *account_out) {
    // Hardcoded check for admin account for testing
    if (accountID == 1001) { 
        account_out->accountID = 1001;
        account_out->balance = 999999.99;
        return 0;
    }

    char acc_path[MAX_FILE_PATH]; // FIX: MAX_FILE_PATH is now defined
    sprintf(acc_path, "%s%d.dat", ACCOUNT_DATA_DIR, accountID); // FIX: ACCOUNT_DATA_DIR is now defined

    int fd = open(acc_path, O_RDONLY);
    if (fd == -1) return -1;

    ssize_t read_bytes = read(fd, account_out, sizeof(Account));
    close(fd);

    if (read_bytes == sizeof(Account) && account_out->accountID == accountID) {
        return 0; // Success
    }
    return -1; // Failure
}

// Placeholder for creating a new user and account
int create_user_and_account(UserRole role, const char *username, const char *password, const char *name) {
    // Placeholder logic for ID generation
    static int nextUserID = 1000; 
    static int nextAccountID = 2000;
    
    char hashed_pass[MAX_PASSWORD_HASH];
    hash_password(password, hashed_pass);

    User newUser = {
        .userID = nextUserID++,
        .accountID = nextAccountID++,
        .role = role,
        .status = ACTIVE // FIX: User struct now has 'status'
    };
    strncpy(newUser.username, username, MAX_USERNAME - 1);
    strncpy(newUser.password_hash, hashed_pass, MAX_PASSWORD_HASH - 1); // FIX: User struct now has 'password_hash'
    strncpy(newUser.name, name, MAX_NAME - 1);
    
    // In a real application, you would save newUser and an initial Account record here.
    
    printf("[data_access.c] INFO: Created new %s: %s (User ID: %d, Account ID: %d)\n", 
           (role == ROLE_CUSTOMER ? "Customer" : "Employee"), newUser.name, newUser.userID, newUser.accountID);
    
    return 0;
}

// Signature now matches the updated declaration in data_access.h
int create_transaction_record(const Transaction *txn) {
    // Placeholder: In a real app, this writes the transaction to a journal file.
    printf("[data_access.c] INFO: Transaction recorded for Account %d (Type: %d, Amount: $%.2f).\n", 
           txn->sourceAccountID, txn->type, txn->amount);
    return 0;
}

int update_user_status(int userID, UserStatus status) {
    // In a real system, you would lock and update the user record file
    printf("[data_access.c] INFO: User %d status updated to %s (Placeholder).\n", userID, (status == ACTIVE ? "ACTIVE" : "DEACTIVATED"));
    return 0;
}

// --- FIXED STUBS (for features not yet implemented) ---

int read_loan_record(__attribute__((unused)) int loanID, __attribute__((unused)) Loan *loan) { return -1; }
int write_loan_record(__attribute__((unused)) Loan *loan) { return -1; }
int create_feedback_record(__attribute__((unused)) Feedback *feedback) { return -1; }
int assign_loan_to_employee(__attribute__((unused)) int loanID, __attribute__((unused)) int employeeID) { return -1; }
int process_loan_application(__attribute__((unused)) int loanID, __attribute__((unused)) LoanStatus status) { return -1; }
int get_customer_transactions(__attribute__((unused)) int accID, __attribute__((unused)) Transaction *txns, __attribute__((unused)) int max_txns) {
    return 0; 
}

