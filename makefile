CC = gcc
CFLAGS = -Wall -Wextra -g -std=c11 -D_POSIX_C_SOURCE=200809L
LDFLAGS = -lpthread

SRV_OBJ = server.o data_access.o
CLIENT_OBJ = client.o

.PHONY: all clean

all: server client

server: $(SRV_OBJ)
	$(CC) $(CFLAGS) -o server $(SRV_OBJ) $(LDFLAGS)

client: $(CLIENT_OBJ)
	$(CC) $(CFLAGS) -o client $(CLIENT_OBJ)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f server client *.o data/*/*.dat data/*.dat
	rmdir data/users data/accounts data/loans data/feedback data/txns data

