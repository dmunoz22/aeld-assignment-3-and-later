CC=$(CROSS_COMPILE)gcc

all:
	$(CC) -g -Wall -c aesdsocket.c -o aesdsocket.o
	$(CC) -g -Wall aesdsocket.o -o aesdsocket

aesdsocket:
	$(CC) -g -Wall  -c aesdsocket.c -o aesdsocket.o
	$(CC) -g -Wall aesdsocket.o -o aesdsocket

clean:
	$(RM) aesdsocket aesdsocket.o
