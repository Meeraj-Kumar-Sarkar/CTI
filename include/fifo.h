#ifndef FIFO_H
#define FIFO_H

#ifdef _WIN32
#include <windows.h>
typedef HANDLE pipe_t;
#define INVALID_PIPE INVALID_HANDLE_VALUE
#else
typedef int pipe_t;
#define INVALID_PIPE (-1)
#endif

// Initialize the pipe system (creates FIFOs/pipes)
int init_pipe_system(const char *pipe_name, int is_server);

// Open the pipe for reading or writing
pipe_t open_pipe(const char *pipe_name, int is_server, int is_read);

// Read data from a pipe
int read_pipe(pipe_t pipe, void *buf, unsigned int size);

// Write data to a pipe
int write_pipe(pipe_t pipe, const void *buf, unsigned int size);

// Close a pipe
void close_pipe(pipe_t pipe);

// Cleanup pipe resources
void cleanup_pipe(const char *pipe_name, int is_server);

#endif
