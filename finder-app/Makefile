CC=$(CROSS_COMPILE)gcc

all:
	$(CC) -g -Wall -c writer.c -o writer.o
	$(CC) -g -Wall writer.o -o writer

writer:
	$(CC) -g -Wall -c writer.c -o writer.o
	$(CC) -g -Wall writer.o -o writer

clean:
	$(RM) writer writer.o
