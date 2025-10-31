#ifndef CONFIG_H
#define CONFIG_H

// Network Configuration
#define SERVER_ADDRESS "127.0.0.1"
#define SERVER_PORT 8080
#define MAX_COMMAND_LENGTH 256
#define MAX_RESPONSE_LENGTH 1024
#define MAX_CONNECTIONS 10

// Data Limits
#define MAX_USERNAME 32
#define MAX_PASSWORD_HASH 64 // Use 64 for a standard SHA-256 hash length
#define MAX_NAME 100
#define MAX_FILE_PATH 256 // Defined MAX_FILE_PATH

// Data Directories (Must be created before first run)
#define USER_DATA_DIR "data/users/"
#define ACCOUNT_DATA_DIR "data/accounts/" // Defined ACCOUNT_DATA_DIR
#define TRANSACTION_DATA_DIR "data/transactions/"
#define LOAN_DATA_DIR "data/loans/"
#define FEEDBACK_DATA_DIR "data/feedback/"

#endif // CONFIG_H

