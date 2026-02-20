CC = gcc
CFLAGS = -Wall -Wextra -g

all: main tests

lexer.o: lexer.c lexer.h
	$(CC) $(CFLAGS) -c lexer.c

main: main.c lexer.o
	$(CC) $(CFLAGS) -o main main.c lexer.o

tests: tests.c lexer.o
	$(CC) $(CFLAGS) -o tests tests.c lexer.o

clean:
	rm -f *.o main tests
