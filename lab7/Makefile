CC = gcc
CFLAGS = -Wall -Wextra

all: src/tcpserver src/tcpclient src/udpserver src/udpclient

src/tcpserver: src/tcpserver.c
	$(CC) $(CFLAGS) -o $@ $<

src/tcpclient: src/tcpclient.c
	$(CC) $(CFLAGS) -o $@ $<

src/udpserver: src/udpserver.c
	$(CC) $(CFLAGS) -o $@ $<

src/udpclient: src/udpclient.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f src/tcpserver src/tcpclient src/udpserver src/udpclient