# Compiler
CC = gcc

# Compiler flags
CFLAGS = -Wall -Wextra -Iinclude

# Source files
SRC = src/main.c \
      src/net.c \
      src/server.c \
      src/client.c \
      src/history.c \
      src/commands.c \
      src/utils.c

# Platform-specific settings
ifeq ($(OS),Windows_NT)
    LDFLAGS = -lws2_32 -lbthprops
    TARGET = tchat.exe
else
    LDFLAGS = -lpthread
    TARGET = tchat
    ifeq ($(BLUETOOTH),1)
        CFLAGS += -DUSE_BLUEZ
        LDFLAGS += -lbluetooth
    endif
endif

all:
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET) $(LDFLAGS)

clean:
	rm -f $(TARGET)

run: all
	./$(TARGET)
