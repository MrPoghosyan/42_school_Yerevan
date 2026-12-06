# mini_serv

A small non-blocking chat server in C, written for the **42 Yerevan – Exam Rank 06**.
Result: **100/100**.

Clients connect to `127.0.0.1` on a given port and talk to each other. The server relays every line to all other clients and announces arrivals and departures.

## Features

- Single process, single thread, built on `select()`
- Listens on `127.0.0.1` only
- Incremental client ids (the first client gets `0`, ids are never reused)
- Every received line is forwarded to all other clients with a `client N: ` prefix
- Messages can arrive split across several packets or many lines in one packet
- Lazy clients (that do not read) are never disconnected and do not block the others
- No memory or file descriptor leaks (checked with valgrind)

## Build

```sh
gcc -Wall -Wextra -Werror -o mini_serv mini_serv.c
```

## Usage

```sh
./mini_serv <port>
```

- No argument: prints `Wrong number of arguments` to stderr, exit status 1
- Any system call failing before the server starts accepting, or an allocation failure: prints `Fatal error` to stderr, exit status 1

### Try it with `nc`

Terminal 1:

```sh
./mini_serv 5555
```

Terminals 2 and 3:

```sh
nc 127.0.0.1 5555
```

Typing `hello` in terminal 3 shows in terminal 2:

```
server: client 1 just arrived
client 1: hello
```

When a client leaves, the others see:

```
server: client 1 just left
```

## Protocol

| Event | Sent to the other clients |
|---|---|
| Client connects | `server: client %d just arrived\n` |
| Client sends a line | `client %d: <line>\n` (the prefix is added to every line) |
| Client disconnects | `server: client %d just left\n` |

## How it works

- `select()` waits for readable sockets (new connections, incoming data, disconnects) and for sockets that can accept more output.
- Incoming data is collected per client until a full line (`\n`) is available, so partial lines are never forwarded.
- Outgoing data is queued in a per-client buffer and sent only when `select()` reports the socket writable, in chunks of at most 1000 bytes. A slow client therefore never stalls the server and loses nothing.
- File descriptors above `FD_SETSIZE` are rejected to stay within the limits of `fd_set`.

## Testing

Manual: open several `nc` clients as shown above. Press Ctrl+D once in the middle of a line to send a partial line without a newline.

Quick checks (server running on port 5555):

```sh
# interactive client: type lines, see what the others send
nc localhost 5555

# send 34 lines at once, then disconnect
# the other clients get 34 lines "client N: y", then "server: client N just left"
yes | head -n 34 | nc localhost 5555
```

If `nc` does not exit after its input ends, add `-N` (OpenBSD `nc`) or `-q 1`.

Leaks and open descriptors:

```sh
valgrind --leak-check=full --track-fds=yes ./mini_serv 5555
```

Stop the server with Ctrl+C after all clients have disconnected. Only the standard descriptors and the listening socket should remain open.

## Files

| File | Description |
|---|---|
| `mini_serv.c` | The server |
| `subject.en.txt` | The exam subject |

## Notes

This repository contains an exam exercise. If you are a 42 student, write your own solution instead of copying this one.
