CC      = gcc
CFLAGS  = -Wall -Wextra -O2 -pthread
TARGET  = blockchain_sim
SRCS    = main.c sha256.c merkle.c block.c blockchain.c consensus.c
OBJS    = $(SRCS:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c blockchain.h
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean
