CC = gcc
CFLAGS = -Wall -Wextra -O2

SRCS = main.c commands.c validators.c net.c peer.c
OBJS = $(SRCS:.c=.o)

all: user

user: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

%.o: %.c common.h commands.h validators.h net.h peer.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) user

.PHONY: all clean
