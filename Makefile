CC = gcc
CFLAGS = -Wall -Wextra -g
LDFLAGS = -lm

SRCS = cache-sim.c cache.c ram.c cpu.c address.c data-block.c algorithms.c
OBJS = $(SRCS:.c=.o)
TARGET = cache-sim

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS) $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)