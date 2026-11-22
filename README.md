# Terminal Chat Application in C (TChat)

A cross-platform (Windows & Linux/macOS) multi-client terminal chat application written in C, supporting both **TCP/IP** (Wi-Fi/LAN/Internet) and **Bluetooth Classic (RFCOMM)** for short-range offline chat without Wi-Fi or routers.

## Quick Start

### Build

**Windows (MinGW-w64 / MSYS2 GCC):**
```bash
make
```

**Linux / macOS (TCP mode):**
```bash
make
```

**Linux with Bluetooth Classic (BlueZ):**
```bash
sudo apt-get install libbluetooth-dev
make BLUETOOTH=1
```

---

### Mode 1: TCP/IP Chat (Wi-Fi / LAN / Internet)

**1. Start the server (on one computer):**
```bash
./tchat --server 5555
```
Or run `./tchat` with no arguments and pick option `1` from the interactive menu. The server prints its local network IP address (e.g. `192.168.1.5:5555`).

**2. Connect clients (from 2 or more computers):**
- **Same Wi-Fi / LAN:**
  ```bash
  ./tchat --connect <SERVER_LAN_IP> 5555 Alice
  ```
- **Over the Internet (different networks):**
  - **Tailscale / ZeroTier:** Connect using the host's virtual IP (`./tchat --connect 100.x.y.z 5555 Alice`).
  - **TCP Tunnel (ngrok):** On the server computer, run `ngrok tcp 5555` and share the generated host & port (e.g. `./tchat --connect 0.tcp.ngrok.io 12345 Alice`).
  - **Port Forwarding:** Forward TCP port `5555` on the server's router to the server computer and connect using its public IP.

---

### Mode 2: Bluetooth Classic Chat (RFCOMM, No Wi-Fi / No TCP/IP)

Bluetooth Classic uses **RFCOMM** (a serial-port emulation transport over Bluetooth L2CAP) so two or more nearby computers (~10–100 m) can chat directly without any IP network or router.

**Prerequisite:** Pair both computers first in your OS Bluetooth settings.

**1. (Optional) Scan paired & nearby Bluetooth devices:**
```bash
./tchat --bt-scan
```

**2. Start the Bluetooth server (on one computer):**
```bash
./tchat --bt-server 4
```
*(Use `0` instead of `4` to let the OS automatically pick a free RFCOMM channel.)*  
The server automatically displays its local Bluetooth MAC address and the exact command for clients to run, e.g.:
```bash
./tchat --bt-connect AA:BB:CC:DD:EE:FF 4 Bob
```

**3. Connect from another paired computer:**
```bash
./tchat --bt-connect <SERVER_BT_MAC> 4 Bob
```

---

### In-Chat Commands

| Command | Description |
| --- | --- |
| `/list` | Show all connected users |
| `/msg <user> <text>` | Send a private message to a specific user |
| `/rename <new_name>` | Change your nickname |
| `/history` | View saved chat history (`history/hist.txt`) |
| `/clear` | Clear the terminal screen |
| `/time` | Show current local time |
| `/help` | Show available commands |
| `/exit` | Disconnect and exit |

---

## Research, Blogs & Videos (How the System Works)

### Bluetooth Classic & RFCOMM (Short-Range Non-TCP/IP)
- **Foundational Guide (MIT CSAIL):** [An Introduction to Bluetooth Programming](https://people.csail.mit.edu/albert/bluez/) by Albert Huang & Larry Rudolph — classic reference explaining the Bluetooth stack, L2CAP, and [RFCOMM Sockets in C (BlueZ)](https://people.csail.mit.edu/albert/bluez/rfcomm.html).
- **Windows API Reference:** [Bluetooth Programming with Windows Sockets (Microsoft Learn)](https://learn.microsoft.com/en-us/windows/win32/bluetooth/bluetooth-programming-with-windows-sockets) and [`SOCKADDR_BTH` (`ws2bth.h`)](https://learn.microsoft.com/en-us/windows/win32/api/ws2bth/ns-ws2bth-sockaddr_bth) — official documentation for `AF_BTH` and `BTHPROTO_RFCOMM` used in `TChat`.
- **Official Specification:** [Bluetooth SIG Core & RFCOMM Specifications](https://www.bluetooth.com/specifications/specs/) — authoritative technical spec detailing how RFCOMM emulates RS-232 serial ports over L2CAP (derived from ETSI TS 07.10).
- **Video Explainer:** [How Bluetooth Works (YouTube search: Computerphile / Ben Eater / Branch Education)](https://www.youtube.com/results?search_query=how+bluetooth+works+RFCOMM+L2CAP+protocol+stack) — visual breakdowns of frequency hopping, piconets, L2CAP, and RFCOMM framing.

### Long-Distance Off-Grid Messaging (LoRa, Mesh Radio & Satellites)
- **LoRa Mesh Networking (2–15+ km, no internet):** [Meshtastic Official Documentation](https://meshtastic.org/docs/introduction/) — open-source off-grid text messaging over unlicensed LoRa radio bands with multi-hop mesh routing.
- **Cryptography-First Off-Grid Stack:** [Reticulum Network Stack](https://reticulum.network/) — research and implementation of a non-TCP/IP networking stack designed to run over LoRa, packet radio, serial lines, and low-bandwidth links.
- **Satellite Messaging (Global, non-IP):** [Iridium Short Burst Data (SBD) & RockBLOCK Developer Docs](https://docs.groundcontrol.com/iot/rockblock/getting-started) — how terminal/embedded apps send ~340-byte text packets via low-Earth-orbit satellites using serial `AT` commands.
- **LoRa-to-Satellite Bridge Project:** [MeshSat](https://meshsat.net/) — open-source gateway bridging local LoRa Meshtastic nodes to Iridium SBD satellites.
- **Audio / Walkie-Talkie Data Modem:** [minimodem](http://www.whence.com/minimodem/) — sending terminal text over ordinary audio/voice radios using FSK modulation.
- **Video Guides:**
  - [Meshtastic & LoRa Off-Grid Messaging Tutorials (YouTube)](https://www.youtube.com/results?search_query=Meshtastic+LoRa+off+grid+messaging+explained)
  - [Iridium SBD / RockBLOCK Satellite Messaging Tutorials (YouTube)](https://www.youtube.com/results?search_query=RockBLOCK+Iridium+SBD+satellite+messaging+tutorial)

### TCP/IP Socket Programming (Foundation)
- **Classic C Guide:** [Beej's Guide to Network Programming](https://beej.us/guide/bgnet/) — the gold-standard free book on C sockets (`socket`, `bind`, `listen`, `accept`, `connect`, `send`, `recv`).

---

## Project Roadmap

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
