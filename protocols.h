#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stddef.h> // For size_t
#include "models.h"

// --- Action Codes ---

// Universal Actions
#define LOGIN 1
#define LOGOUT 2
#define REGISTER_CUSTOMER 3

// Customer Actions
#define CUSTOMER_VIEW_BALANCE 10
#define CUSTOMER_DEPOSIT 11
#define CUSTOMER_WITHDRAW 12
#define CUSTOMER_TRANSFER 13
#define CUSTOMER_VIEW_DETAILS 14
#define CUSTOMER_CHANGE_PASSWORD 15

// Manager Actions
#define MANAGER_ADD_JOINT_ACCOUNT 20
#define MANAGER_UPDATE_ACCOUNT_STATUS 21
#define MANAGER_DELETE_ACCOUNT 22
#define MANAGER_VIEW_TXN_HISTORY 23

// Admin Actions
#define ADMIN_VIEW_ALL_USERS 30
#define ADMIN_VIEW_USER_DETAILS 31
#define ADMIN_UPDATE_USER_ROLE 32
#define ADMIN_FORCE_LOGOUT 33


// --- Request/Response Structures ---

// Generic request structure
typedef struct {
    int action;
    char data[MAX_BUFFER_LEN]; // For sending username:password:name or amount, etc.
} Request;

// Generic response structure
typedef struct {
    int status; // 0 for SUCCESS, 1 for FAILURE
    char message[MAX_BUFFER_LEN]; // Detailed response message
} Response;

// --- Function Prototypes (from server.c) ---
// Note: These functions handle communication (read/write) over the socket.
int send_response(int client_fd, const Response *res);
int receive_request(int client_fd, Request *req);

#endif // PROTOCOL_H

