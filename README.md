# Terminal Chat Application in C – Project Roadmap

See levels below.

## Level 0 – Foundations

- C fundamentals
- Linux terminal
- Makefiles
- Git

## Level 1 – Terminal Messaging

- Input/output loop
- Commands
- History
- ANSI colors

## Level 2 – IPC Chat

- Named Pipes (FIFO)
- Two-terminal chat

## Level 3 – TCP Client/Server

- socket, bind, listen, accept, connect, send, recv

## Level 4 – Multithreading

- pthreads
- Separate send/receive threads
- Mutexes

## Level 5 – Multi-Client Server

- Broadcast
- Nicknames
- Client management

## Level 6 – Commands

- /list
- /msg
- /rename
- /exit

## Level 7 – Chat Rooms

- Join/leave rooms
- Room broadcasts

## Level 8 – Persistence

- Accounts
- Chat history
- Logs

## Level 9 – Terminal UI

- ncurses
- Windows, scrolling, input box

## Level 10 – Security

- OpenSSL
- TLS
- Password hashing

## Level 11 – Advanced

- File transfer
- Typing indicator
- Search
- Config

## Level 12 – Production

- Tests
- Documentation
- Packaging
- Profiling

## Suggested Structure

```text
chat/
├── src/
├── include/
├── docs/
├── tests/
├── history/
├── Makefile
└── README.md
```
