CC = gcc
CFLAGS = -Wall -Wextra
PTHREAD_FLAGS = -pthread

all: src/server src/client

src/server: src/server.c src/common.c
	$(CC) $(CFLAGS) $(PTHREAD_FLAGS) -o $@ $^

src/client: src/client.c src/common.c
	$(CC) $(CFLAGS) $(PTHREAD_FLAGS) -o $@ $^

clean:
	rm -f src/server src/client