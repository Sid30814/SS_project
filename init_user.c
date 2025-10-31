// init_user.c
// Utility to create the very first Administrator/Customer user record.

#include "models.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

void initialize_data_dir() {
    mkdir(DATA_DIR, 0777);
    mkdir(DATA_DIR "accounts", 0777);
    mkdir(DATA_DIR "transactions", 0777);
}

int main() {
    initialize_data_dir();
    
    // 1. Create the Admin User
    User admin_user = {0};
    admin_user.userID = 1;
    admin_user.role = ADMIN;
    strcpy(admin_user.username, "admin");
    strcpy(admin_user.passwordHash, "adminpass"); // INSECURE: Use hashing in real project!
    admin_user.loginStatus = 0;

    // 2. Create the Test Customer User (for 'sid')
    User customer_user = {0};
    customer_user.userID = 2; // Next sequential ID
    customer_user.role = CUSTOMER;
    strcpy(customer_user.username, "sid");
    strcpy(customer_user.passwordHash, "sidpass"); 
    customer_user.loginStatus = 0;

    // 3. Create the Customer Account File
    Account customer_account = {0};
    customer_account.accountNo = 2; // Matches customer_user.userID
    customer_account.balance = 500.00; // Starting balance
    customer_account.status = ACTIVE;
    strcpy(customer_account.name, "Siddhesh Mahajan");
    customer_account.transactionsCount = 0;

    // --- Write User Records to users.dat ---
    int fd_user = open(USER_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd_user == -1) {
        perror("Failed to open users.dat");
        return 1;
    }
    write(fd_user, &admin_user, sizeof(User));
    write(fd_user, &customer_user, sizeof(User));
    close(fd_user);
    printf("Created users: 'admin' (ID 1, ADMIN) and 'sid' (ID 2, CUSTOMER).\n");

    // --- Write Customer Account File ---
    char acc_path[MAX_PATH];
    snprintf(acc_path, MAX_PATH, "%saccounts/%d.acc", DATA_DIR, customer_account.accountNo);
    
    int fd_acc = open(acc_path, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd_acc == -1) {
        perror("Failed to create customer account file");
        return 1;
    }
    write(fd_acc, &customer_account, sizeof(Account));
    close(fd_acc);
    printf("Created account file for 'sid' (ID 2) with starting balance $500.00.\n");

    return 0;
}
