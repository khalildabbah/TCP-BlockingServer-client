# TCP Client-Server File Transfer Application

A Windows-based TCP client-server application for file transfer over a network. The server provides file access to clients, and the client can request files and measure network performance.

**Repository**: [https://github.com/khalildabbah/TCP-BlockingServer-client](https://github.com/khalildabbah/TCP-BlockingServer-client)

## Overview

This project implements a blocking TCP server that serves files from a local directory and a TCP client that can request files with support for different connection management strategies (HTTP 1.0 and HTTP 1.1 style).

## Features

### Server
- Listens on port 27015 for incoming client connections
- Serves files from the `Files` directory
- Handles file requests and sends file content to clients
- Measures processing time for each request
- Returns error messages when requested files are not found

### Client
- Connects to the server at 127.0.0.1:27015
- Supports two connection modes:
  - **HTTP 1.0 style**: Opens a new connection for each request
  - **HTTP 1.1 style**: Maintains a persistent connection for multiple requests
- View file data
- Send multiple requests in sequence
- Track and display Round Trip Time (RTT) statistics for all requests

## Project Structure

```
.
├── TCP_BlockingServer[1].c    # Server implementation
├── TCP_Client[1].c             # Client implementation
├── Files/                      # Directory containing files served by the server
│   ├── hello.txt
│   ├── hello_world.txt
│   └── users.txt
└── README.md
```

## Requirements

- Windows operating system
- C compiler (e.g., GCC, MinGW, Visual Studio)
- Winsock2 library (wsock32)

## Compilation

### Server
```bash
gcc TCP_BlockingServer[1].c -o server -lwsock32
```

### Client
```bash
gcc TCP_Client[1].c -o client -lwsock32
```

**Note**: Make sure to link the `wsock32` library during compilation.

## Usage

### Running the Server

1. Ensure the `Files` directory exists and contains the files you want to serve
2. Run the server executable:
   ```bash
   ./server
   ```
3. The server will start listening on port 27015 and wait for client connections

### Running the Client

1. Start the client executable:
   ```bash
   ./client
   ```
2. Follow the menu prompts:
   - Select the server (currently only one option available)
   - Choose HTTP version (1.0 or 1.1)
   - Select an operation:
     - **Option 1**: View file data (enter a filename)
     - **Option 2**: Send multiple requests (specify number and filename)
     - **Option 3**: Display RTT statistics for all previous requests
     - **Option 4**: Return to previous menu

## Protocol

The communication protocol between client and server:

1. Client sends a filename as a string
2. Server responds with:
   - First: The length of the data (as a string)
   - Second: The actual file content or error message
3. Client receives the length, allocates memory, then receives the data

## Technical Details

- **Server Type**: Blocking TCP server (handles one client at a time)
- **Port**: 27015
- **IP Address**: 127.0.0.1 (localhost)
- **Performance Measurement**: Uses Windows QueryPerformanceCounter for high-resolution timing
- **Error Handling**: Includes error checking for socket operations with Winsock error codes

## Notes

- The server must be running before starting the client
- The server will continue running until manually stopped
- File names are case-sensitive
- The client tracks RTT for up to 30 requests
- HTTP 1.0 mode closes the connection after each request
- HTTP 1.1 mode maintains the connection for multiple requests
