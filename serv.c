// server.c

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/wait.h>
#include <signal.h>
#include <errno.h>
#include "models.h"

#define PORT 8080
#define MAX_CLIENTS 10 

// Forward declarations
void sigchld_handler(int s);
void setup_signal_handler();
void handle_client(int client_fd);
void process_customer_request(int client_fd, Request *req, Response *res, User *user);
void process_employee_request(int client_fd, Request *req, Response *res, User *user);
void process_manager_request(int client_fd, Request *req, Response *res, User *user);
void process_admin_request(int client_fd, Request *req, Response *res, User *user);
int attempt_login(const char *data, User *user);
int logout_user(User *user);

// Implementations of the core server logic (main, signal handler, setup) are the same as before...

// --- Main Server Function (Same as previous version) ---
int main() {
    // ... socket setup and accept loop ...
    // Fork and handle_client(client_fd) call
    // ...
    int server_fd, client_fd;
    struct sockaddr_in address;
    int addrlen = sizeof(address);
    int opt = 1;

    setup_signal_handler();

    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
        perror("socket failed");
        exit(EXIT_FAILURE);
    }
    
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR | SO_REUSEPORT, &opt, sizeof(opt))) {
        perror("setsockopt failed");
        exit(EXIT_FAILURE);
    }
    
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("bind failed");
        exit(EXIT_FAILURE);
    }
    
    if (listen(server_fd, MAX_CLIENTS) < 0) {
        perror("listen failed");
        exit(EXIT_FAILURE);
    }
    printf("Server listening on port %d...\n", PORT);

    while (1) {
        if ((client_fd = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen)) < 0) {
            perror("accept failed");
            continue;
        }

        pid_t pid = fork();
        if (pid < 0) {
            perror("fork failed");
            close(client_fd);
        } else if (pid == 0) {
            close(server_fd);
            handle_client(client_fd);
            exit(0);
        } else {
            close(client_fd);
        }
    }
    return 0;
}

void sigchld_handler(int s) {
    int saved_errno = errno;
    while(waitpid(-1, NULL, WNOHANG) > 0);
    errno = saved_errno;
}

void setup_signal_handler() {
    struct sigaction sa;
    sa.sa_handler = sigchld_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    if (sigaction(SIGCHLD, &sa, NULL) == -1) {
        perror("sigaction failed");
        exit(1);
    }
}

// --- Request Dispatcher ---
void handle_client(int client_fd) {
    Request req = {0};
    Response res = {0};
    User current_user = {0}; 
    int logged_in = 0;

    while (read(client_fd, &req, sizeof(Request)) > 0) {
        memset(&res, 0, sizeof(Response)); // Clear response for each request
        res.status = -1; // Default to failure
        strcpy(res.message, "Unknown error or action.");

        if (req.action == 1) { // LOGIN action (1)
            if (logged_in) {
                strcpy(res.message, "Already logged in.");
                res.status = -1;
            } else if (attempt_login(req.data, &current_user) == 0) {
                logged_in = 1;
                res.status = 0;
                snprintf(res.message, MAX_DATA, "Login successful. Welcome, %s (%s).", 
                         current_user.username, 
                         current_user.role == CUSTOMER ? "Customer" : 
                         current_user.role == EMPLOYEE ? "Employee" : 
                         current_user.role == MANAGER ? "Manager" : "Admin");
            } else {
                strcpy(res.message, "Invalid credentials or user already logged in.");
            }
        } else if (req.action == 999) { // LOGOUT action (999)
            if (logged_in && logout_user(&current_user) == 0) {
                logged_in = 0;
                res.status = 0;
                strcpy(res.message, "Logout successful. Connection closing.");
            } else {
                strcpy(res.message, "Logout failed or not logged in.");
            }
        } else if (!logged_in) {
            strcpy(res.message, "Please log in first (Action 1).");
        } else {
            // Dispatch based on role
            switch (current_user.role) {
                case CUSTOMER:
                    process_customer_request(client_fd, &req, &res, &current_user); break;
                case EMPLOYEE:
                    process_employee_request(client_fd, &req, &res, &current_user); break;
                case MANAGER:
                    process_manager_request(client_fd, &req, &res, &current_user); break;
                case ADMIN:
                    process_admin_request(client_fd, &req, &res, &current_user); break;
                default:
                    strcpy(res.message, "Invalid role."); break;
            }
        }

        write(client_fd, &res, sizeof(Response));
        
        if (req.action == 999 || req.action == 0) break; // Exit loop on logout or client disconnect
    }

    // Clean up if the client abruptly disconnects
    if (logged_in) {
        logout_user(&current_user); 
    }
    
    close(client_fd);
    printf("Client handler for PID %d closed.\n", getpid());
}

// --- Authentication & Session Management ---

int attempt_login(const char *data, User *user) {
    char username[MAX_USERNAME], password[MAX_PASSWORD];
    // Simple parsing of "username:password"
    if (sscanf(data, "%[^:]:%s", username, password) != 2) return -1;

    User temp_user;
    if (authenticate_user(username, password, &temp_user) != 0) return -1;
    
    // CRITICAL SECTION: Check and set loginStatus using file lock
    int fd;
    if (read_user_record(temp_user.userID, user, 1) != 0) return -1; // Lock acquired
    
    if (user->loginStatus == 1) {
        // Already logged in - release lock and fail
        release_lock(open(USER_FILE, O_RDWR), (off_t)(user->userID - 1) * sizeof(User), sizeof(User));
        close(open(USER_FILE, O_RDWR)); // Need to close the FD obtained inside read_user_record
        return -1;
    }

    user->loginStatus = 1;
    if (write_user_record(user, 1) != 0) return -1; // Writes, releases lock, and closes FD.
    
    // User data is now copied to the `user` parameter
    return 0;
}

int logout_user(User *user) {
    // CRITICAL SECTION: Reset loginStatus using file lock
    int fd;
    if (read_user_record(user->userID, user, 1) != 0) return -1; // Lock acquired

    user->loginStatus = 0;
    if (write_user_record(user, 1) != 0) return -1; // Writes, releases lock, and closes FD.
    
    return 0;
}

// --- Role-Specific Request Handlers (Expanded Customer Logic) ---

void process_customer_request(int client_fd, Request *req, Response *res, User *user) {
    Account acc;
    int acc_fd;
    double amount;

    switch (req->action) {
        case 101: // View Balance
            if (read_account_record_locked(user->userID, &acc, &acc_fd) == 0) {
                snprintf(res->message, MAX_DATA, "Your current balance is: $%.2f", acc.balance);
                res->status = 0;
                write_account_record_unlocked(acc_fd, &acc); // Release lock and close FD
            } else {
                strcpy(res->message, "Failed to retrieve account details.");
            }
            break;

        case 102: // Deposit Money
            amount = atof(req->data);
            if (amount <= 0.0) { strcpy(res->message, "Invalid deposit amount."); break; }

            // CRITICAL SECTION: Acquire lock, modify, write, and release lock
            if (read_account_record_locked(user->userID, &acc, &acc_fd) == 0) {
                acc.balance += amount;
                if (write_account_record_unlocked(acc_fd, &acc) == 0) {
                    record_transaction(user->userID, DEPOSIT, amount);
                    snprintf(res->message, MAX_DATA, "Deposit of $%.2f successful. New balance: $%.2f", amount, acc.balance);
                    res->status = 0;
                } else {
                    strcpy(res->message, "Deposit failed: could not write to account file.");
                }
            } else {
                strcpy(res->message, "Deposit failed: could not lock account.");
            }
            break;
            
        case 103: // Withdraw Money
            amount = atof(req->data);
            if (amount <= 0.0) { strcpy(res->message, "Invalid withdrawal amount."); break; }

            if (read_account_record_locked(user->userID, &acc, &acc_fd) == 0) {
                if (acc.balance >= amount) {
                    acc.balance -= amount;
                    if (write_account_record_unlocked(acc_fd, &acc) == 0) {
                        record_transaction(user->userID, WITHDRAW, amount);
                        snprintf(res->message, MAX_DATA, "Withdrawal of $%.2f successful. New balance: $%.2f", amount, acc.balance);
                        res->status = 0;
                    } else {
                        strcpy(res->message, "Withdrawal failed: could not write to account file.");
                    }
                } else {
                    write_account_record_unlocked(acc_fd, &acc); // Release lock on failure
                    strcpy(res->message, "Withdrawal failed: insufficient balance.");
                }
            } else {
                strcpy(res->message, "Withdrawal failed: could not lock account.");
            }
            break;

        // case 104: Transfer Funds (Requires 2PC and Deadlock Prevention - left for full implementation)
        // ... all other customer actions ...
        default:
            strcpy(res->message, "Invalid Customer action.");
            break;
    }
}

// --- Role-Specific Request Handlers (Manager and Administrator Skeleton) ---

void process_employee_request(int client_fd, Request *req, Response *res, User *user) {
    // Implement Add New Customer, Modify Customer, Process Loan Applications
    res->status = -1;
    strcpy(res->message, "Employee function not yet fully implemented.");
    if (req->action == 201) { /* Add New Customer */ }
}

void process_manager_request(int client_fd, Request *req, Response *res, User *user) {
    // Implement Activate/Deactivate Customer Accounts, Assign Loan Applications, Review Feedback
    res->status = -1;
    strcpy(res->message, "Manager function not yet fully implemented.");
    if (req->action == 301) { /* Activate/Deactivate Account */ }
}

void process_admin_request(int client_fd, Request *req, Response *res, User *user) {
    // Implement Add New Bank Employee, Modify User Details, Manage User Roles
    res->status = -1;
    strcpy(res->message, "Administrator function not yet fully implemented.");
    if (req->action == 401) { /* Add New Employee */ }
}
