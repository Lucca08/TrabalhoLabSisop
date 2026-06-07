
CC = gcc
CFLAGS = -O2 -Wall -pthread
TARGET = sched_profiler

all: $(TARGET)

$(TARGET): sched_profiler.c
	$(CC) $(CFLAGS) -o $(TARGET) sched_profiler.c

static: CFLAGS += -static -s
static: $(TARGET)

clean:
	rm -f $(TARGET)
