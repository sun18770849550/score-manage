CC     = gcc
CFLAGS = -Wall -Wextra -g -std=c99
TARGET = score
SRCS   = src/main.c src/list.c src/file.c src/stat.c
OBJS   = $(SRCS:.c=.o)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

src/%.o: src/%.c src/student.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: clean
