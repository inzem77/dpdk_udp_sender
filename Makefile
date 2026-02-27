
TARGET = udp_sender
SRCS = udp_sender_utils.c udp_sender.c
OBJS = $(SRCS:.c=.o)
CC = gcc

#ASAN_OPTS = -fsanitize=address -fno-omit-frame-pointer -static-libasan
#OPTS = -g -ggdb -Wall -O0
CFLAGS = -O3 -march=native ${OPTS} $(shell pkg-config --cflags libdpdk)
LDFLAGS = $(shell pkg-config --libs libdpdk)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $@ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean
