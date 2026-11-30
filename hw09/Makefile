CC      = gcc
CFLAGS  = -std=c11 -Wall -Wextra -g -I.
TARGET  = test_ht
OBJS    = ht.o tests/test_ht.o

.PHONY: all test memcheck clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

ht.o: ht.c ht.h
	$(CC) $(CFLAGS) -c -o $@ ht.c

tests/test_ht.o: tests/test_ht.c ht.h
	$(CC) $(CFLAGS) -c -o $@ tests/test_ht.c

test: $(TARGET)
	./$(TARGET)

memcheck: ht.c ht.h tests/test_ht.c
	$(CC) $(CFLAGS) -fsanitize=address,undefined -o $(TARGET)_asan ht.c tests/test_ht.c
	./$(TARGET)_asan
	rm -f $(TARGET)_asan

clean:
	rm -f $(TARGET) $(TARGET)_asan $(OBJS)