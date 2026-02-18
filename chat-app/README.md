# 💬 Chat App

A simple **multi-user chat application** built in C using **TCP sockets** and **epoll** for efficient I/O event handling. This project is designed to help beginners understand how real-time network communication works at a low level.

## 📖 What is This?

This is a terminal-based group chat where multiple users can connect to a server and send messages to each other in real-time — like a mini Discord or IRC, but built from scratch in C.

**How it works:**

```
┌──────────────┐                     ┌──────────────┐
│   Client A   │──── TCP Socket ────▶│              │
│  (terminal)  │◀───────────────────│              │
└──────────────┘                     │    Server    │
                                     │  (epoll I/O) │
┌──────────────┐                     │              │
│   Client B   │──── TCP Socket ────▶│              │
│  (terminal)  │◀───────────────────│              │
└──────────────┘                     └──────────────┘
```

1. The **server** listens for incoming connections on a TCP port
2. Each **client** connects to the server and enters a username
3. When a client sends a message, the server **broadcasts** it to all other connected clients
4. When someone joins or leaves, everyone gets a notification

## 🧠 Key Concepts

If you're new to systems programming, here's what you'll learn from this project:

### TCP Sockets
A **socket** is an endpoint for communication between two machines over a network. TCP (Transmission Control Protocol) ensures that data arrives in order and without errors — like a reliable phone call.

### epoll (Event Polling)
Instead of checking every client one-by-one to see if they sent data (which is slow), **epoll** lets the kernel tell us *which* clients have data ready. Think of it like a notification system — you don't keep checking your mailbox every second, you wait for the mailman to ring the doorbell.

### Non-blocking I/O
Normally, `read()` will freeze your program until data arrives. With non-blocking I/O, `read()` returns immediately even if there's no data — so the server can keep handling other clients without getting stuck.

### File Descriptors (fd)
In Linux, everything is a file — sockets, stdin, pipes. A **file descriptor** is just a number that refers to an open "file" (or socket). For example:
- `0` = stdin (keyboard input)
- `5` = a client's socket connection
- `7` = another client's socket connection

## 📁 Project Structure

```
chat-app/
├── Makefile              # Build system
├── server/
│   ├── server.h          # Server function declarations & structs
│   ├── server.c          # Server logic (socket, epoll, event loop)
│   ├── app.h             # Client management declarations
│   └── app.c             # Client management (add, remove, broadcast)
└── client/
    ├── client.h          # Client function declarations & structs
    └── client.c          # Client logic (connect, send, receive)
```

### Server Files

| File | What it does |
|------|-------------|
| `server.h` | Defines the `connection_state` struct and function prototypes for the server |
| `server.c` | Creates the TCP socket, sets up epoll, handles new connections, reads messages, and runs the main event loop |
| `app.h` | Defines the `Client` struct (fd, name, status) and chat-related function prototypes |
| `app.c` | Manages the client list (add/remove/find), broadcasts messages to all users, and sends join/leave announcements |

### Client Files

| File | What it does |
|------|-------------|
| `client.h` | Defines the `Client` struct and function prototypes for the client |
| `client.c` | Connects to the server, uses epoll to handle both keyboard input and server messages simultaneously |

## 🔧 Requirements

- **Linux** (epoll is Linux-specific)
- **GCC** (GNU C Compiler)
- **Make** (build tool)

## 🚀 Getting Started

### 1. Build

```bash
cd chat-app
make
```

This compiles both the server (`chat_server`) and client (`chat_client`).

### 2. Start the Server

```bash
./chat_server
```

You should see:
```
Server running on port 9341...
```

### 3. Connect Clients

Open **new terminal windows** and run:

```bash
./chat_client
```

You'll see:
```
Enter your name:
```

Type your name and press Enter. Now you can start chatting!

### 4. Chat!

Just type a message and press Enter. All other connected clients will see it.

## 💬 Example Session

**Terminal 1 (Server):**
```
Server running on port 9341...
New connection accepted: 5
New connection accepted: 6
```

**Terminal 2 (Client - Alice):**
```
Enter your name: Alice
「 Alice joined the chat 」
「 Bob joined the chat 」
Bob: Hey Alice!
Alice: Hi Bob! 👋
```

**Terminal 3 (Client - Bob):**
```
Enter your name: Bob
「 Bob joined the chat 」
Bob: Hey Alice!
Alice: Hi Bob! 👋
```

## 🧩 How the Code Works (Step by Step)

### Server Side

```
1. create_socket()     → Create a TCP socket, bind to port, start listening
2. create_epoll1()     → Create an epoll instance, register the server socket
3. epolling()          → Main event loop:
   │
   ├─ epoll_wait()     → Wait for events (new connection or client message)
   │
   ├─ If server socket has event:
   │   └─ handle_new_connection()  → Accept client, ask for username
   │
   └─ If client socket has event:
       └─ handle_message()
           ├─ First message?  → Store as username, announce join
           └─ Otherwise?     → Broadcast to all other clients
```

### Client Side

```
1. create_socket()     → Create TCP socket, connect to server
2. setup_epoll()       → Create epoll, monitor both stdin AND server socket
3. Main loop:
   │
   ├─ epoll_wait()     → Wait for keyboard input or server message
   │
   ├─ If server sent data:
   │   └─ read_server_message()   → Display the message
   │
   └─ If user typed something:
       └─ ask_user_input()        → Send to server
```

## 🛠️ Makefile Commands

| Command | Description |
|---------|-------------|
| `make` | Build both server and client |
| `make server` | Build server only |
| `make client` | Build client only |
| `make clean` | Remove compiled files |
| `make rebuild` | Clean and rebuild everything |
| `make run-server` | Build and run the server |
| `make run-client` | Build and run a client |
| `make help` | Show all available commands |

## 🔑 Important Functions Explained

### `epoll_create1(0)`
Creates a new epoll instance. Returns a file descriptor that represents the epoll "watcher."

### `epoll_ctl(epollfd, EPOLL_CTL_ADD, fd, &event)`
Tells epoll: "Hey, start watching this `fd` for me. Let me know when there's data to read (`EPOLLIN`)."

### `epoll_wait(epollfd, events, max, timeout)`
Blocks until one or more watched file descriptors have events. Returns how many fds are ready. This is where the magic happens — instead of polling every client, the kernel efficiently notifies us.

### `accept(server_sock, addr, addrlen)`
When a new client tries to connect, this function accepts the connection and returns a **new socket fd** specifically for that client.

### `send(fd, buffer, len, flags)` / `read(fd, buffer, len)`
Send data to or read data from a socket. This is how messages travel between server and client.

## ⚠️ Limitations

- **Linux only** — epoll is a Linux-specific API (macOS uses `kqueue`, Windows uses `IOCP`)
- **Local network only** — clients connect to `127.0.0.1` (localhost) by default
- **No encryption** — messages are sent as plain text
- **No message history** — if you join late, you won't see previous messages

## 📚 Further Reading

- [Beej's Guide to Network Programming](https://beej.us/guide/bgnet/) — The classic beginner guide to sockets in C
- [The Linux `epoll` man page](https://man7.org/linux/man-pages/man7/epoll.7.html) — Official documentation
- [TCP/IP Illustrated](https://en.wikipedia.org/wiki/TCP/IP_Illustrated) — Deep dive into how TCP works under the hood
