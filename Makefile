# Compiler
CC = gcc

# Compiler flags
CFLAGS = -Wall -Wextra -Iinclude

# Source files
SRC = src/main.c \
      src/history.c \
      src/commands.c \
      src/utils.c \
      src/fifo.c

# Output executable
TARGET = tchat

all:
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET) -lpthread

clean:
	rm -f $(TARGET)

run: all
	./$(TARGET)