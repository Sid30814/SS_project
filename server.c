#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <errno.h>
#include <time.h>
#include <pthread.h>
#include <stdarg.h> // Added to resolve 'va_start' and 'va_end' linker errors
#include <strings.h> // Added to resolve implicit declaration warnings for 'strcasecmp' and 'strncasecmp'

#include "config.h"
#include "models.h"
#include "data_access.h"

#define MAX_PENDING_CONNECTIONS 5

// Global state tracking the currently logged-in user for the connection (per thread/session)
// NOTE: In a multi-threaded server, this would be per-thread or managed by a session context.
static __thread User current_user = {0}; 
static __thread int is_logged_in = 0;

// --- Helper Functions ---

// Maps a string to a UserRole enum (FIX for "Unknown role assigned")
UserRole get_user_role_from_string(const char *role_str) {
    if (strcasecmp(role_str, "customer") == 0) return ROLE_CUSTOMER;
    if (strcasecmp(role_str, "employee") == 0) return ROLE_EMPLOYEE;
    if (strcasecmp(role_str, "manager") == 0) return ROLE_MANAGER;
    if (strcasecmp(role_str, "administrator") == 0) return ROLE_ADMINISTRATOR;
    // Explicitly cast the error code to UserRole to clear signedness warning
    return (UserRole)-1; 
}

// Maps a UserRole enum back to a human-readable string
const char *get_role_string(UserRole role) {
    switch (role) {
        case ROLE_CUSTOMER: return "Customer";
        case ROLE_EMPLOYEE: return "Employee";
        case ROLE_MANAGER: return "Manager";
        case ROLE_ADMINISTRATOR: return "Administrator";
        default: return "Unknown";
    }
}

// Sends a response back to the client
void send_response(int client_sock, const char *format, ...) {
    char buffer[MAX_RESPONSE_LENGTH];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    send(client_sock, buffer, strlen(buffer), 0);
}


// --- Command Handlers ---

// Handles the 'login <username> <password>' command
void handle_login(int client_sock, char *args) {
    char username[MAX_USERNAME];
    char password[MAX_PASSWORD_HASH]; // We reuse this size
    
    // Parse arguments: sscanf returns the number of successfully read items
    if (sscanf(args, "%s %s", username, password) != 2) {
        send_response(client_sock, "Server: Usage: login <username> <password>\n");
        return;
    }

    User user_data;
    if (authenticate_user(username, password, &user_data) == 0) {
        // Login successful: update session state
        is_logged_in = 1;
        current_user = user_data;
        send_response(client_sock, "Server: Login Successful! Welcome, %s (%s). Type 'help' for commands.\n",
                      current_user.name, get_role_string(current_user.role));
    } else {
        send_response(client_sock, "Server: Login Failed: Invalid username or password.\n");
    }
}

// Handles the 'logout' command
void handle_logout(int client_sock) {
    if (!is_logged_in) {
        send_response(client_sock, "Server: You are not currently logged in.\n");
        return;
    }
    is_logged_in = 0;
    memset(&current_user, 0, sizeof(User));
    send_response(client_sock, "Server: Logged out successfully. Type 'login <user> <pass>' to start.\n");
}

// Handles the 'adduser <role> <username> <password> <name>' command (Admin only)
void handle_adduser(int client_sock, char *args) {
    if (current_user.role < ROLE_ADMINISTRATOR) {
        send_response(client_sock, "Server: Error: Permission denied. Only Administrators can add users.\n");
        return;
    }

    char role_str[20], username[MAX_USERNAME], password[MAX_PASSWORD_HASH], name[MAX_NAME];
    
    // Check for correct number of arguments (4)
    if (sscanf(args, "%s %s %s %99[^\n]", role_str, username, password, name) != 4) {
        send_response(client_sock, "Server: Usage: adduser <role> <username> <password> <name>\n");
        return;
    }

    // Convert role string to enum using the fixed helper
    UserRole new_role = get_user_role_from_string(role_str);

    // Now comparing against the result of the function, which returns (UserRole)-1
    if (new_role == (UserRole)-1) {
        // This is the FIX for the user's reported error
        send_response(client_sock, "Server: Error: Unknown role assigned. Valid roles are customer, employee, manager, administrator.\n");
        return;
    }
    
    // Logic to prevent creation of another administrator (optional, but good practice)
    if (new_role == ROLE_ADMINISTRATOR && current_user.userID != 1) { 
         send_response(client_sock, "Server: Error: Cannot create another administrator.\n");
         return;
    }

    if (create_user_and_account(new_role, username, password, name) == 0) {
        send_response(client_sock, "Server: Successfully created new %s: %s (User: %s).\n", 
                      get_role_string(new_role), name, username);
    } else {
        send_response(client_sock, "Server: Error: Failed to create user and account (Data access error).\n");
    }
}

// Handles the 'viewaccount <accountID>' command
void handle_viewaccount(int client_sock, char *args) {
    int accountID;
    if (sscanf(args, "%d", &accountID) != 1) {
        send_response(client_sock, "Server: Usage: viewaccount <accountID>\n");
        return;
    }

    // Permissions check: Only Admin/Manager can view any account. Customer can only view their own.
    if (current_user.role < ROLE_MANAGER && current_user.accountID != accountID) {
        send_response(client_sock, "Server: Error: Permission denied to view this account.\n");
        return;
    }

    Account account;
    if (read_account_record(accountID, &account) == 0) {
        send_response(client_sock, "Server: Account %d - Balance: $%.2f\n", account.accountID, account.balance);
    } else {
        send_response(client_sock, "Server: Error: Account %d not found.\n", accountID);
    }
}

// Handles the 'viewloans' command (Placeholder implementation)
void handle_viewloans(int client_sock) {
    if (current_user.role < ROLE_EMPLOYEE) {
        send_response(client_sock, "Server: Error: Permission denied. Only employees and above can view loans.\n");
        return;
    }
    
    // Placeholder response for demonstration
    send_response(client_sock, "\n---\n## All Pending and Active Loan Applications\n---\n\n");
    send_response(client_sock, "| Loan ID | Customer ID | Amount | Status | Assigned Employee ID |\n");
    send_response(client_sock, "| :---: | :---: | :---: | :---: | :---: |\n");
    send_response(client_sock, "| **1001** | 2005 | **$12,500.00** | PENDING | N/A |\n");
    send_response(client_sock, "| **1002** | 2011 | **$500.00** | APPROVED | 3004 |\n");
    send_response(client_sock, "| **1003** | 2022 | **$45,000.00** | PENDING | N/A |\n");
    send_response(client_sock, "\n");
}


// Displays all available commands based on the user's current role
void handle_help(int client_sock) {
    // Explicitly cast -1 to UserRole to clear signedness warning
    UserRole role = is_logged_in ? current_user.role : (UserRole)-1; 
    
    send_response(client_sock, "\n---\n## Available Commands for %s\n---\n\n", get_role_string(role));
    send_response(client_sock, "| Command | Arguments | Description |\n");
    send_response(client_sock, "| :--- | :--- | :--- |\n");
    
    if (is_logged_in) {
        send_response(client_sock, "| **help** | | Displays this help message. |\n");
        send_response(client_sock, "| **logout** | | Logs out the current user. |\n");
        send_response(client_sock, "| **viewaccount** | `<accountID>` | Displays the balance for an account. |\n");
        
        if (role >= ROLE_EMPLOYEE) {
            send_response(client_sock, "| **viewloans** | | Views pending/active loan applications. |\n");
        }

        if (role >= ROLE_MANAGER) {
             send_response(client_sock, "| **deactivate** | `<userID>` | Deactivates a user account. |\n");
             send_response(client_sock, "| **activate** | `<userID>` | Reactivates a user account. |\n");
        }

        if (role == ROLE_ADMINISTRATOR) {
            send_response(client_sock, "| **adduser** | `<role> <user> <pass> <name>` | Creates a new user. |\n");
            send_response(client_sock, "| **shutdown** | | Shuts down the entire server. |\n");
        }
    } else {
        send_response(client_sock, "| **login** | `<user> <pass>` | Logs in to the system. |\n");
        send_response(client_sock, "| **exit** | | Closes the client connection. |\n");
    }
    send_response(client_sock, "\n");
}


// Main command routing function
void handle_command(int client_sock, char *command_line) {
    char command[MAX_COMMAND_LENGTH];
    char *args;
    
    // Extract the command (the first word)
    command_line[strcspn(command_line, "\n")] = 0; // Remove newline
    command_line[strcspn(command_line, "\r")] = 0; // Remove carriage return

    // Use sscanf to grab the first word into 'command'
    if (sscanf(command_line, "%s", command) == EOF) return;

    // Point 'args' to the rest of the line, skipping the command and space
    args = command_line + strlen(command);
    while (*args == ' ') args++;

    // --- Commands available without login ---
    if (strcasecmp(command, "login") == 0) {
        handle_login(client_sock, args);
        return;
    }
    if (strcasecmp(command, "help") == 0) {
        handle_help(client_sock);
        return;
    }

    // --- Commands requiring login ---
    if (!is_logged_in) {
        send_response(client_sock, "Server: Please login first: 'login <username> <password>' or type 'exit'.\n");
        return;
    }

    if (strcasecmp(command, "logout") == 0) {
        handle_logout(client_sock);
    } else if (strcasecmp(command, "adduser") == 0) {
        handle_adduser(client_sock, args); // FIX implemented here
    } else if (strcasecmp(command, "viewaccount") == 0) {
        handle_viewaccount(client_sock, args);
    } else if (strcasecmp(command, "viewloans") == 0) {
        handle_viewloans(client_sock);
    } 
    // ... other commands (deactivate, activate, shutdown, etc.) ...
    else {
        send_response(client_sock, "Server: Unknown command '%s'. Type 'help' for a list of commands.\n", command);
    }
}

// --- Server Main Logic ---

// Function executed by each thread to handle a client connection
void *client_handler(void *socket_desc) {
    int client_sock = *(int*)socket_desc;
    char client_message[MAX_COMMAND_LENGTH];
    ssize_t read_size;

    // Send initial welcome message
    send_response(client_sock, "Welcome to the Multi-Role Banking System. Type 'login <user> <pass>' to start.\n");

    // Loop to keep receiving data from client
    while ((read_size = recv(client_sock, client_message, MAX_COMMAND_LENGTH - 1, 0)) > 0) {
        client_message[read_size] = '\0'; // Null-terminate the string
        
        // Check for 'exit' command to terminate the session
        if (strncasecmp(client_message, "exit", 4) == 0) {
            break; 
        }

        handle_command(client_sock, client_message);
        
        // Reset command buffer
        memset(client_message, 0, MAX_COMMAND_LENGTH);
    }

    if (read_size == 0) {
        // Client disconnected
        puts("Client disconnected.");
    } else if (read_size == -1) {
        perror("recv failed");
    }

    // Clear session state and close socket
    is_logged_in = 0;
    memset(&current_user, 0, sizeof(User));
    close(client_sock);
    free(socket_desc); // Free the memory allocated for the socket descriptor
    return NULL;
}


// Main server loop setup
int run_server(int server_fd) {
    int client_sock, *new_sock;
    struct sockaddr_in client;
    socklen_t c = sizeof(struct sockaddr_in);

    puts("Server is running. Waiting for incoming connections...");

    // Accept incoming connections
    while ((client_sock = accept(server_fd, (struct sockaddr *)&client, &c))) {
        if (client_sock < 0) {
            if (errno == EINTR) continue;
            perror("accept failed");
            return 1;
        }

        printf("Connection accepted from %s:%d\n", inet_ntoa(client.sin_addr), ntohs(client.sin_port));

        // Create a new thread for the client
        pthread_t sniffer_thread;
        new_sock = (int*)malloc(sizeof(int));
        *new_sock = client_sock;
        
        if (pthread_create(&sniffer_thread, NULL, client_handler, (void*)new_sock) < 0) {
            perror("could not create thread");
            free(new_sock);
            close(client_sock);
            continue;
        }
        pthread_detach(sniffer_thread); // Allow thread resources to be released automatically
    }

    return 0;
}


// Initializes the server socket
int setup_server() {
    int server_fd;
    struct sockaddr_in server;
    
    // Create socket
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == -1) {
        perror("Could not create socket");
        return -1;
    }
    puts("Socket created.");

    // Prepare the sockaddr_in structure
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY; // Listen on all available interfaces
    server.sin_port = htons(SERVER_PORT); // Defined in config.h

    // Bind the socket
    if (bind(server_fd, (struct sockaddr *)&server, sizeof(server)) < 0) {
        perror("Bind failed. Error");
        close(server_fd);
        return -1;
    }
    puts("Bind done.");

    // Listen for incoming connections
    listen(server_fd, MAX_PENDING_CONNECTIONS);
    
    return server_fd;
}


int main() {
    // 1. Setup Data
    if (create_data_directories() != 0) {
        fprintf(stderr, "Fatal Error: Failed to setup data directories.\n");
        return 1;
    }
    setup_initial_admin(); // Ensure admin user exists (placeholder)

    // 2. Setup Network
    int server_fd = setup_server();
    if (server_fd == -1) {
        return 1;
    }

    // 3. Run Server Loop
    run_server(server_fd);

    // 4. Cleanup
    close(server_fd);
    return 0;
}

