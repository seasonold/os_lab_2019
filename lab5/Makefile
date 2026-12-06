CC = gcc
CFLAGS = -Wall -Wextra
PTHREAD_FLAGS = -pthread

all: src/mutex src/factorial src/deadlock

src/mutex: src/mutex.c
	$(CC) $(CFLAGS) $(PTHREAD_FLAGS) -o $@ $<

src/factorial: src/factorial.c
	$(CC) $(CFLAGS) $(PTHREAD_FLAGS) -o $@ $<

src/deadlock: src/deadlock.c
	$(CC) $(CFLAGS) $(PTHREAD_FLAGS) -o $@ $<

clean:
	rm -f src/mutex src/factorial src/deadlock