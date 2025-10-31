#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "config.h" 

#define BUFFER_SIZE 1024

int main() {
    int sock = 0;
    struct sockaddr_in serv_addr;
    char buffer[BUFFER_SIZE] = {0};

    // 1. Create socket file descriptor
    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        printf("\n Client: Socket creation error \n");
        return -1;
    }

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(SERVER_PORT);

    if (inet_pton(AF_INET, SERVER_ADDRESS, &serv_addr.sin_addr) <= 0) {
        printf("\n Client: Invalid address/Address not supported \n");
        return -1;
    }

    printf("Client: Attempting to connect to %s:%d...\n", SERVER_ADDRESS, SERVER_PORT);

    // 2. Connect to the server
    if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        perror("Client: Connection Failed");
        return -1;
    }

    printf("Client: Successfully connected to server.\n");

    // 3. Receive welcome message
    int read_val = read(sock, buffer, BUFFER_SIZE);
    if (read_val > 0) {
        buffer[read_val] = '\0';
        printf("Server: %s\n", buffer);
    }
    
    // Main interaction loop
    char input_buffer[BUFFER_SIZE];
    while (1) {
        printf("\n> ");
        if (fgets(input_buffer, BUFFER_SIZE, stdin) == NULL) break;
        
        // Remove newline character
        input_buffer[strcspn(input_buffer, "\n")] = 0;

        if (strcmp(input_buffer, "exit") == 0) break;

        // 4. Send message to server
        send(sock, input_buffer, strlen(input_buffer), 0);
        
        // 5. Read response from server
        memset(buffer, 0, BUFFER_SIZE);
        read_val = read(sock, buffer, BUFFER_SIZE);
        
        if (read_val > 0) {
            buffer[read_val] = '\0';
            printf("Server: %s\n", buffer);
            // If the server tells us it's disconnecting, break the loop
            if (strstr(buffer, "Server: Disconnecting...") != NULL) break;
        } else if (read_val == 0) {
            printf("Server closed connection.\n");
            break;
        } else {
            perror("Client: Read error");
            break;
        }
    }

    printf("Client: Disconnected.\n");
    close(sock);
    return 0;
}

