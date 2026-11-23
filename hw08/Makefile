CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -g

.PHONY: all test memcheck clean

all: treestats tests/test_bst

treestats: treestats.c bst.c bst.h
	$(CC) $(CFLAGS) -o treestats treestats.c bst.c

tests/test_bst: tests/test_bst.c bst.c bst.h
	$(CC) $(CFLAGS) -o tests/test_bst tests/test_bst.c bst.c

test: all
	./tests/test_bst

memcheck: CFLAGS += -fsanitize=address,undefined
memcheck: clean test

clean:
	rm -f treestats tests/test_bstm