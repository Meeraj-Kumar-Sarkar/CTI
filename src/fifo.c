#include "../include/fifo.h"
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/stat.h>
#include <sys/types.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#endif

int init_pipe_system(const char *pipe_name, int is_server) {
#ifdef _WIN32
    // Windows named pipes are created on the fly in open_pipe
    (void)pipe_name;
    (void)is_server;
    return 0;
#else
    if (is_server) {
        // POSIX: Create the FIFO file
        unlink(pipe_name); // Remove if exists
        if (mkfifo(pipe_name, 0666) == -1) {
            perror("mkfifo failed");
            return -1;
        }
    }
    return 0;
#endif
}

pipe_t open_pipe(const char *pipe_name, int is_server, int is_read) {
#ifdef _WIN32
    char path[256];
    snprintf(path, sizeof(path), "\\\\.\\pipe\\%s", pipe_name);

    if (is_server) {
        // Server creates and connects the named pipe
        // We use PIPE_ACCESS_DUPLEX to be safe and robust
        HANDLE hPipe = CreateNamedPipe(
            path,
            PIPE_ACCESS_DUPLEX,
            PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT,
            1,             // Max instances
            1024,          // Out buffer
            1024,          // In buffer
            0,             // Timeout
            NULL           // Security attributes
        );

        if (hPipe == INVALID_HANDLE_VALUE) {
            return INVALID_PIPE;
        }

        // Wait for client to connect
        BOOL connected = ConnectNamedPipe(hPipe, NULL) ? TRUE : (GetLastError() == ERROR_PIPE_CONNECTED);
        if (!connected) {
            CloseHandle(hPipe);
            return INVALID_PIPE;
        }

        return hPipe;
    } else {
        // Client connects to the named pipe
        HANDLE hPipe = INVALID_HANDLE_VALUE;
        int retries = 20;
        while (retries-- > 0) {
            hPipe = CreateFile(
                path,
                is_read ? GENERIC_READ : GENERIC_WRITE,
                0,
                NULL,
                OPEN_EXISTING,
                0,
                NULL
            );
            if (hPipe != INVALID_HANDLE_VALUE) {
                break;
            }
            Sleep(500); // Wait for server pipe to be ready
        }
        return hPipe;
    }
#else
    // POSIX
    int flags = is_read ? O_RDONLY : O_WRONLY;
    int fd = open(pipe_name, flags);
    if (fd == -1) {
        return INVALID_PIPE;
    }
    return fd;
#endif
}

int read_pipe(pipe_t pipe, void *buf, unsigned int size) {
#ifdef _WIN32
    DWORD bytesRead = 0;
    BOOL success = ReadFile(pipe, buf, size, &bytesRead, NULL);
    if (!success || bytesRead == 0) {
        return -1;
    }
    return (int)bytesRead;
#else
    int res = read(pipe, buf, size);
    return res;
#endif
}

int write_pipe(pipe_t pipe, const void *buf, unsigned int size) {
#ifdef _WIN32
    DWORD bytesWritten = 0;
    BOOL success = WriteFile(pipe, buf, size, &bytesWritten, NULL);
    if (!success) {
        return -1;
    }
    return (int)bytesWritten;
#else
    int res = write(pipe, buf, size);
    return res;
#endif
}

void close_pipe(pipe_t pipe) {
    if (pipe != INVALID_PIPE) {
#ifdef _WIN32
        CloseHandle(pipe);
#else
        close(pipe);
#endif
    }
}

void cleanup_pipe(const char *pipe_name, int is_server) {
#ifndef _WIN32
    if (is_server) {
        unlink(pipe_name);
    }
#else
    (void)pipe_name;
    (void)is_server;
#endif
}
