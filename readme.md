# *This project has been created as part of the 42 curriculum by aromani and ilel-hla.*

## Description
The `ft_irc` project is a C++ implementation of an Internet Relay Chat (IRC) server. The goal is to build a robust, multi-client server that adheres to the IRC protocol standards (RFC 1459). The server acts as a communication hub, allowing multiple users to connect, join channels, and exchange messages in real-time, all while managing concurrent connections using I/O multiplexing.

## Instructions
### Compilation
To compile the server, navigate to the root of the project and use the provided `Makefile`:
```bash
make
```
This will produce an executable file named `ircserv`.

### Execution
Run the server by providing the port number and a connection password:
```bash
./ircserv <port> <password>
```

## The Kernel's Socket Architecture
In Linux, a "socket" is a tiered architecture separating your interface from the networking logic:
- **`struct socket` (Interface Layer):** The user-facing object acting as the generic interface for BSD-style socket operations.
- **`struct sock` (Protocol Layer):** The low-level representation where the actual networking (TCP state machine, buffers) occurs.

## Step-by-Step Kernel Interaction

### 1. Signal Configuration
By invoking `signal()`, you modify how your process reacts to hardware or user-generated interrupts. [Reference: devpost](https://devpost.com/software/ft_irc-42-cursus)
- **SIGINT/SIGQUIT:** You map these to a custom handler, allowing your server to perform a clean teardown.
- **SIGPIPE:** You ignore this to prevent the server from crashing if a client disconnects unexpectedly.

### 2. Socket Creation
`socket(AF_INET, SOCK_STREAM, 0)` is the primary request for a new communication resource. [Reference: sciencedirect](https://www.sciencedirect.com/topics/computer-science/socket-system-call)
- **Transition:** Your CPU transitions into kernel mode via a software interrupt (e.g., `syscall`). [Reference: linux.it](https://www.linux.it/~rubini/docs/ksys/)
- **Allocation:** The kernel allocates the tiered `socket`/`sock` structures and returns an integer file descriptor (FD) to your process.

### 3. Socket Options and Address Configuration
Before binding, we configure the socket options and define the server's address structure. 

The `setsockopt()` system call configures specific behaviors for a socket; here, `SO_REUSEADDR` allows us to bind to a port immediately even if it was recently in use. The `sockaddr_in` structure is the standard C/C++ struct used to store IPv4 addresses (`sin_family = AF_INET`), ports (converted to network byte order via `htons()`), and IP addresses (where `INADDR_ANY` binds to all available interfaces).

```cpp
int opt = 1;
setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));                  

sockaddr_in serverAddr;
std::memset(&serverAddr, 0, sizeof(serverAddr));

serverAddr.sin_family = AF_INET;
serverAddr.sin_addr.s_addr = INADDR_ANY;
serverAddr.sin_port = htons(port);
```

### 4. Binding and Listening
- **Binding:** `bind()` maps your FD to a specific IP address and port in the kernel’s internal networking structures. [Reference: stackoverflow](https://stackoverflow.com/questions/14424378/socket-programming-bind-system-call)
- **Listening:** The `listen()` call transitions the socket to a "listening" state. The kernel now marks this socket as a passive endpoint and manages a backlog queue to track pending TCP handshakes. [Reference: linux.it](https://www.linux.it/~rubini/docs/ksys/)

## Summary Table of Concepts

| Component | Role in Your Code | Role in the Kernel |
| :--- | :--- | :--- |
| **File Descriptor** | An integer handle for operations | Index in the process's file table |
| **`struct socket`** | Interface for socket calls | Generic interface layer |
| **`struct sock`** | Hidden from application | TCP state machine and buffers |
| **`poll()`/`select()`** | Used for non-blocking I/O | Monitors the kernel's wait queues |
| **`bind()`** | Associates a port to a socket | Reserves a port in the net-stack |

## Kernel Role of Server::init
Every system call triggers a transition from user mode to kernel mode via a software interrupt, allowing the kernel to handle privileged networking tasks securely.

| System Call | Kernel’s Primary Responsibility |       
| :--- | :--- |
| **signal** | Updates the process signal disposition table in the kernel PCB |
| **socket** | Allocates kernel memory structures and returns an FD index |
| **setsockopt** | Modifies configuration flags within the network stack |
| **bind** | Validates port availability and registers ownership in the net-stack |
| **listen** | Transitions socket state to `LISTEN` and allocates memory for the backlog |
| **poll** | Monitors wait queues and manages process scheduling (sleep/wake) |

## Resources
- [The Linux Programming Interface (TLPI)](https://man7.org/tlpi/) - The core reference for system-level programming.
- [RFC 1459](https://datatracker.ietf.org/doc/html/rfc1459) - Official Internet Relay Chat protocol documentation.
- [Linux Kernel Labs - Networking](https://linux-kernel-labs.github.io/refs/heads/master/so2/lab10-networking.html) - Detailed technical look at Linux networking.

### AI Usage Disclosure
AI was used to assist with the following parts of the project:
- **Project Structure:** Providing low-level summaries to help bridge the gap between C++ code and Linux kernel operations.
- **Technical Clarification:** Explaining how system calls (`socket`, `bind`, `listen`, `poll`) interact with kernel structures (`struct socket` and `struct sock`).
- **Documentation:** Assisting in formatting and organizing the technical requirements of this `README.md` to ensure clarity and compliance with project standards.