*This project has been created as part of the 42 curriculum by aromani, ilel-hla.*

## Description
`ft_irc` is a C++ implementation of an Internet Relay Chat (IRC) server based on RFC 1459. The goal is to build a robust, multi-client server capable of handling concurrent TCP connections, registering users, managing channels, and routing messages in real time using standard IRC commands.

The server acts as a communication hub where clients can:
- Authenticate/register with `PASS`, `NICK`, and `USER`
- Join/create channels (channels are created automatically when the first client joins)
- Exchange messages via `PRIVMSG`
- Use channel/user management commands depending on the implemented subset (e.g., `JOIN`, `PART`, `MODE`, `INVITE`, etc.)

The project emphasizes socket programming fundamentals and concurrency using I/O multiplexing (e.g., `poll()`/`select()`).

## Instructions

### Compilation
From the root of the repository:
```bash
make
```

This produces:
- `ircserv`

(Optional) clean targets:
```bash
make clean
make fclean
make re
```

### Execution
Run the server by providing a port and a connection password:
```bash
./ircserv <port> <password>
```

Example:
```bash
./ircserv 6666 p
```

### Connecting (examples)
You can connect with any IRC client. For quick protocol-level testing you can use `nc`:

```bash
nc localhost 6666
```

Then send the registration commands:
```text
PASS <password>
NICK <nickname>
USER <username> 0 * :<realname>
```

### Channels & common commands (examples)
Join (or create) a channel:
```text
JOIN #channel
```

Send a message to a channel:
```text
PRIVMSG #channel :Hello everyone!
```

Send a private message to a user:
```text
PRIVMSG nickname :Hello!
```

Invite a user to a channel:
```text
INVITE nickname #channel
```

Query or set channel modes (depending on your privileges and implementation):
```text
MODE #channel
MODE #channel +i
```

> Note when using `nc`: typing plain text like `hello` will be interpreted as an IRC command. To “talk”, always use `PRIVMSG`.

## Resources
Classic references related to IRC and network programming:
- RFC 1459 — Internet Relay Chat Protocol: https://datatracker.ietf.org/doc/html/rfc1459
- Linux man pages (sockets, I/O, multiplexing): https://man7.org/linux/man-pages/
  - `man 2 socket`, `bind`, `listen`, `accept`, `send`, `recv`, `poll`, `select`
- The Linux Programming Interface (TLPI) — Michael Kerrisk: https://man7.org/tlpi/

### AI usage disclosure
AI was used only as a support tool to **clarify concepts** and **assist during development**, for example:
- clarifying IRC protocol details and expected message formats (RFC-level understanding),
- providing high-level explanations of socket/I/O multiplexing concepts to support learning,
- assisting in writing and organizing this `README.md` to match the project requirements.

AI was **not** used to generate the project’s core architecture or implement the main required features; the server design, code, and testing were done by the project authors.