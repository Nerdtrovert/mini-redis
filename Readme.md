# Mini Redis (C++)

## Overview

Mini Redis is an educational in-memory key-value store written in C++17. It demonstrates basic TCP connection handling, text command parsing, in-memory state management, and file persistence.

---

## Version History

### v1: Foundation
- **Goal**: Understand the building blocks of a database server from scratch.
- **Features**: Basic in-memory storage (`SET`, `GET`, `DEL`), TCP server on port 8080, command-line interface via netcat.
- **Architecture**: Monolithic design with tight coupling between networking, parsing, and storage.
- **Outcome**: A working prototype that taught socket programming, request-response cycles, and hash-based storage.

### v2: Refinement (Current)
- **Goal**: Elevate the prototype into a modular, maintainable system that mirrors real-world database architecture.
- **Key Improvements**:
  - **Separation of Concerns**: Split networking, parsing, execution, and storage into distinct components.
  - **Command Parsing**: A dedicated parser separates a command, its first argument, and any remaining value text.
  - **Extensible Command System**: Designed for easy addition of new commands (e.g., `LIST`, `COUNT`, `SAVE`, `LOAD`).
  - **Persistent State**: Added file-based persistence via `SAVE`/`LOAD` to synchronize memory with disk.
  - **Input and Connection Handling**: Missing required arguments and unknown commands produce error replies; client disconnects end the current session.
  - **C++ Features**: Uses `std::optional` and `std::unordered_map`.
- **Architecture**: Layered design with clear interfaces between components (see Architecture section below).
- **Outcome**: A modular and extensible codebase for exploring database and systems concepts.

---

## Features

- **In-Memory Storage**: Average O(1) lookup complexity using `std::unordered_map`.
- **TCP Server**: Listens on port 8080. The server handles one client at a time: it accepts a connection and processes it until the client disconnects or sends `EXIT`, then accepts another.
- **Persistent Client Sessions**: A client can issue multiple newline-delimited commands over one TCP connection.
- **File Persistence**: `SAVE` writes memory to `redis.txt`; `LOAD` reconstructs state from disk.
- **Command Set**: 
  - Data manipulation: `SET`, `GET`, `DEL`, `EXISTS`
  - Utilities: `LIST`, `COUNT`, `CLEAR`, `HELP`, `EXIT`
  - Persistence: `SAVE`, `LOAD`
- **Input Handling**: Missing required arguments and unknown commands receive error replies. See Parsing behavior for cases that are not validated.
- **Modular Design**: Each component (`Parser`, `CommandExecutor`, `Storage`) has a single responsibility and clear interface.

---

## Architecture

The v2 architecture embraces clean separation of concerns, making the system understandable, testable, and extensible:

```
                                Client (telnet/nc)
                                      │
                                      ▼
                           [ TCP Socket Server ]
                     (main.cpp: blocking accept/recv loop)
                                      │
                                      ▼
                                 [ Parser ]
                               (Parser.cpp:parse)
                                      │
                                      ▼
                        [ Command Structure ]
                         (Command.h:Command)
                                      │
                                      ▼
                        [ Command Executor ]
                     (CommandExecutor.cpp:execute)
                                      │
          ┌───────────────────────┴───────────────────────┐
          ▼                                               ▼
     [ Storage Layer ]                            [ Response Builder ]
   (Storage.cpp:get/set)                   (CommandExecutor.cpp:respond)
          │                                               │
          ▼                                               ▼
   std::unordered_map<std::string, std::string>      Formatted TCP Response
          │
          ▼
      [ Persistence Layer ]
   (Storage.cpp:saveToFile/loadFromFile)
          │
          ▼
           redis.txt (on disk)
```

### Data Flow
1. **Connection Handling**: `main.cpp` uses blocking `accept` and `recv` calls. It serves one client connection at a time until that client disconnects or sends `EXIT`; other clients wait in the listen backlog.
2. **Request Framing and Parsing**: The server buffers received TCP bytes until newline delimiters, strips an optional trailing carriage return, and passes each non-empty line to `Parser`. `Parser` creates a `Command` object containing a command string and optional argument/value strings.
3. **Command Execution**: The `CommandExecutor` takes the parsed command, interacts with `Storage` to perform operations (e.g., `SET` inserts into the hash map), and builds a response.
4. **Storage & Persistence**: 
   - In-flight operations use the in-memory `std::unordered_map`.
   - `SAVE` writes the map to `redis.txt`, one `key,value` pair per line.
   - `LOAD` reads `redis.txt` on demand; data is not automatically loaded at startup.
5. **Response Generation**: Replies are plain text. The built-in client uses a handshake and NUL-terminated responses; raw clients receive newline-terminated replies.

### Parsing behavior

- Empty lines are ignored by the server, and an empty or whitespace-only command is parsed as an empty command and reported as unknown.
- Missing arguments for commands such as `SET` and `GET` produce usage errors.
- For `SET`, everything after the key (after leading whitespace) is treated as the value, so values can contain spaces.
- For commands that take only a key, additional trailing text is currently ignored; argument counts and key/value contents are not otherwise validated.
- Commands are case-sensitive.

---

## Tech Stack

### Language
- **C++17**: Modern features for safety and expressiveness (`std::optional`, structured bindings, filesystem-agnostic file I/O).

### Platform
- **POSIX-Compatible**: Tested on Linux and macOS; relies on BSD sockets API.

### Core Components
- **Containers**: `std::unordered_map` (hash table for key-value storage).
- **Utilities**: `std::stringstream` (parsing), `std::fstream` (persistence), `std::optional` (command validation).
- **Networking**: Raw POSIX sockets (`socket`, `bind`, `listen`, `accept`, `recv`, `send`, `close`).

### Build System
- **CMake**: Cross-platform build configuration.
- **Compiler**: GCC ≥7 or Clang ≥5 (fully C++17 compliant).

### Dependencies
- Zero external libraries—pure standard library and system calls.

---

## Project Structure

```
mini-redis/
├── src/
│   ├── main.cpp          # Server entry point and connection acceptor
│   ├── Command.h         # Command enum and data structure
│   ├── Parser.h          # Parser interface
│   ├── Parser.cpp        # Text-to-command parsing logic
│   ├── CommandExecutor.h # Executor interface
│   ├── CommandExecutor.cpp # Command execution and response building
│   ├── Storage.h         # Storage interface (in-memory + file)
│   └── Storage.cpp       # Hash map logic and file persistence
│
├── tests/
│   └── test_client.cpp   # TCP integration test client
│
├── redis.txt             # Persistence file (auto-created on SAVE)
├── CMakeLists.txt        # Build instructions
└── Readme.md             # This file
```

---

## How to Build

```bash
# From the project root:
cmake -S . -B build
cmake --build build
```
The executable `mini-redis` will be placed in `./build/`.

---

## How to Run

1. **Start the Server**:
   ```bash
   ./build/mini-redis
   ```
   Server listens on port 8080 on all network interfaces.

2. **Connect with the interactive client** (shows the `> ` prompt):
   ```bash
   ./build/mini-redis-client
   ```

   Or connect with netcat (the server accepts newline-delimited commands):
   ```bash
   nc localhost 8080

   # Non-interactive commands
   printf "SET greetings hello\\nGET greetings\\nEXIT\\n" | nc localhost 8080
   ```

### Interactive Client Example
```text
> SET language cpp
OK
> GET language
OK cpp
> COUNT
OK 1
> LIST
language : cpp
> SAVE
SAVED
> EXIT
```

`EXIT` closes the connection; the server does not send a command reply for it.

---

## Testing

The repository includes a TCP integration test client, but it is not registered as a CTest target. Build it separately and run it while the server is running:

```bash
c++ -std=c++17 tests/test_client.cpp -o build/test_client
./build/test_client
```

The integration test exercises commands, persistence, and invalid-command handling over a TCP connection. It writes `redis.txt` through `SAVE` and `LOAD`, so run it from a disposable working directory or back up any existing persistence file first.

For manual checks, connect with `nc localhost 8080` and try `SET`, `GET`, `COUNT`, `LIST`, `SAVE`, and `LOAD`. Each command must end with Enter.

---

## Concepts Practiced

- **Network Fundamentals**: TCP three-way handshake, socket lifecycle, buffering, and byte-stream semantics.
- **Protocol Design**: Creating a simple, extensible request-response protocol over TCP.
- **Memory Management**: RAII principles, avoiding leaks in long-running servers.
- **Data Structures**: Hash tables for O(1) lookups, collision handling, and load factors.
- **File I/O**: Serializing complex state to disk and reconstructing it accurately.
- **Connection Handling**: A single-threaded blocking server that services one client connection at a time.
- **Modularity**: Interface-based design for swapping implementations (e.g., persistent storage backends).
- **Error Handling**: Usage errors for missing required arguments, unknown-command replies, newline framing across partial TCP reads, and handling of client disconnects.

---

## Why This Project?

Mini Redis is a small codebase for practicing systems concepts such as TCP networking, command parsing, in-memory storage, and persistence.

---

## Learning Outcomes

By studying and extending this codebase, you will:
- Grasp how TCP servers manage state across multiple client connections.
- Understand the trade-offs between in-memory speed and disk durability.
- See how layered architecture prevents spaghetti code in networked applications.
- Appreciate the role of parsers in transforming raw input into actionable commands.
- Learn to design extensible systems where new features (like TTL or pub/sub) can be added without rewriting core logic.
- Gain confidence in reading and writing systems-level C++ that's both efficient and maintainable.

---

## Author

**Prajwal Navada G P**