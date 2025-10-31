#ifndef PROTOCOL_H
#define PROTOCOL_H

#include "models.h" // Needed for MAX_USERNAME_LEN, MAX_DATA_LEN, etc.

// Enum for server response status (Renamed to ResponseStatus to avoid conflicts)
typedef enum {
    RESPONSE_SUCCESS = 0,
    RESPONSE_FAILURE = 1,
    RESPONSE_LOGGED_OUT = 2 // Special status for successful logout
} ResponseStatus;

// Enum for client requests (Actions) - Updated to include all actions mentioned in the server.c switch warnings
typedef enum {
    NO_ACTION = 0, // Added to handle uninitialized requests safely

    // Pre-login actions
    LOGIN = 101,
    REGISTER_CUSTOMER,

    // Post-login actions (Common)
    LOGOUT = 199,

    // Customer Actions (2xx)
    CUSTOMER_VIEW_BALANCE = 201,
    CUSTOMER_DEPOSIT,
    CUSTOMER_WITHDRAW,
    CUSTOMER_TRANSFER,
    CUSTOMER_VIEW_DETAILS,
    CUSTOMER_CHANGE_PASSWORD,

    // Manager Actions (3xx)
    MANAGER_VIEW_CUSTOMERS = 301,
    MANAGER_VIEW_LOAN_REQUESTS,
    MANAGER_VIEW_ALL_ACCOUNTS,
    MANAGER_VIEW_ACCOUNT_DETAILS,
    MANAGER_CREATE_ACCOUNT,
    MANAGER_DELETE_ACCOUNT,
    MANAGER_VIEW_USER_DETAILS,

    // Admin Actions (4xx)
    ADMIN_ADD_USER = 401,
    ADMIN_DELETE_USER,
    ADMIN_VIEW_ALL_ACCOUNTS,
    ADMIN_ADD_MANAGER,
    ADMIN_DELETE_MANAGER,
    ADMIN_VIEW_ALL_USERS,
    ADMIN_VIEW_USER_LOGS
} Action;

// Request struct sent from client to server
typedef struct {
    Action action;
    char data[MAX_DATA_LEN]; // e.g., "username:password" or "amount"
} Request;

// Response struct sent from server to client
typedef struct {
    ResponseStatus status; // Updated type name
    char message[MAX_MESSAGE_LEN];
} Response;

#endif // PROTOCOL_H

