

CC = gcc
CFLAGS = -std=c99 -D_POSIX_C_SOURCE=200809L -D_XOPEN_SOURCE=700 -Wall -Wextra -Wno-unused-parameter -fno-asm -g -Iinclude
TARGET = shell.out

# MODIFIED: Use the 'find' command to recursively locate all .c files.
SRCS = $(shell find src -type f -name "*.c")
OBJS = $(SRCS:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

# This rule works for subdirectories automatically.
# Make will correctly match, for example, src/parser/lexer.c to src/parser/lexer.o
%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

run: all
	./$(TARGET)

	# MODIFIED: Use the OBJS variable to clean up all generated object files, wherever they are.
clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean run


