CC = gcc
CFLAGS = -Wall -Wextra
PTHREAD_FLAGS = -pthread

all: src/parallel_min_max src/process_memory src/parallel_sum src/zombie

src/parallel_min_max: src/parallel_min_max.c src/find_min_max.c src/utils.c
	$(CC) $(CFLAGS) -o $@ $^

src/process_memory: src/process_memory.c
	$(CC) $(CFLAGS) -o $@ $<

src/parallel_sum: src/parallel_sum.c src/utils.c
	$(CC) $(CFLAGS) $(PTHREAD_FLAGS) -o $@ $^

src/zombie: src/zombie.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f src/parallel_min_max src/process_memory src/parallel_sum src/zombie