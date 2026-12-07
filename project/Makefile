CC      = gcc
CFLAGS  = -std=c11 -Wall -Wextra
LDFLAGS = -lm

TARGET  = aquarium
TESTBIN = tests/test_project

MOD_OBJS = sensor.o scenario.o fsm.o store.o aux.o report.o iom361_r4.o
OBJS     = main.o $(MOD_OBJS)

.PHONY: all test memcheck clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(TARGET) $(LDFLAGS)

main.o: main.c aux.h fsm.h iom361_r4.h report.h scenario.h sensor.h store.h
	$(CC) $(CFLAGS) -c main.c -o main.o

sensor.o: sensor.c sensor.h iom361_r4.h
	$(CC) $(CFLAGS) -c sensor.c -o sensor.o

scenario.o: scenario.c scenario.h
	$(CC) $(CFLAGS) -c scenario.c -o scenario.o

fsm.o: fsm.c fsm.h sensor.h
	$(CC) $(CFLAGS) -c fsm.c -o fsm.o

store.o: store.c store.h fsm.h sensor.h
	$(CC) $(CFLAGS) -c store.c -o store.o

aux.o: aux.c aux.h
	$(CC) $(CFLAGS) -c aux.c -o aux.o

report.o: report.c report.h store.h fsm.h sensor.h
	$(CC) $(CFLAGS) -c report.c -o report.o

iom361_r4.o: iom361_r4.c iom361_r4.h
	$(CC) $(CFLAGS) -c iom361_r4.c -o iom361_r4.o

$(TESTBIN): tests/test_project.c $(MOD_OBJS) aux.h fsm.h iom361_r4.h report.h sensor.h store.h
	$(CC) $(CFLAGS) tests/test_project.c $(MOD_OBJS) -o $(TESTBIN) $(LDFLAGS)

test: $(TARGET) $(TESTBIN)
	./$(TESTBIN)
	sh regress.sh

memcheck: clean
	$(MAKE) CFLAGS="$(CFLAGS) -fsanitize=address,undefined -g" test

clean:
	rm -f $(OBJS) $(TARGET) $(TESTBIN)