# ft_ping

A C reimplementation of `ping` following inetutils-2.0 behaviour over raw IPv4 ICMP sockets, built as part of the École 42 curriculum.

## Overview

`ft_ping` opens a raw IPv4 socket and sends ICMP Echo Requests to a single host, printing each reply with its sequence number, TTL and round-trip time. On `SIGINT` it prints a summary of transmitted/received counts, loss and min/avg/max/stddev RTT. Hostname resolution happens once at startup.

## Highlights

- Raw socket handling: `socket(AF_INET, SOCK_RAW, IPPROTO_ICMP)`, a dedicated `EPERM`/`EACCES` error path, and outgoing TTL set through `IP_TTL`.
- Hand-built ICMP Echo Request (8-byte header, 56-byte payload, identifier `getpid() & 0xffff`, sequence from 0) and its RFC 1071 one's-complement checksum, re-verified on receive.
- IP header parsing driven by the variable IHL nibble instead of a fixed 20 bytes, for replies and for the datagram echoed inside ICMP errors.
- Reply filtering by ICMP identifier plus a bitmap of seen sequence numbers: duplicates print `(DUP!)`, do not count as received, but do feed RTT statistics.
- RTT from a `struct timeval` embedded in the payload at send time, and population standard deviation in one pass over sums and sum-of-squares.
- `-v` decodes ICMP type/code pairs (unreachable variants, Source Quench, Redirect, Time Exceeded, Parameter Problem) with a numeric fallback, without stopping the run.
- Signal-safe design: handlers only set `volatile sig_atomic_t` flags; sending and printing happen in the main loop.
- inetutils-compatible output: `icmp_seq` starts at 0, `time=%.3f ms`, `round-trip min/avg/max/stddev`, integer loss percentage.

## Build & Run

```sh
make                 # release build -> target/release/ft_ping + ./ft_ping symlink
make debug           # -O0 -g3 with AddressSanitizer and UBSan
```

Raw sockets require root or `CAP_NET_RAW`:

```sh
sudo ./ft_ping 8.8.8.8
sudo ./ft_ping -v google.com
sudo ./ft_ping -v --ttl 2 8.8.8.8
```

Options: `-v` (verbose), `--ttl <1-255>` (default 64), `-?` (usage).

## Implementation notes

`main.c` sends the first echo and loops; the `SIGALRM` handler re-arms `alarm(1)` and sets a flag that triggers the next send. `recvfrom` uses a 900 ms `SO_RCVTIMEO`, and handlers are installed without `SA_RESTART` so a signal interrupts a blocking receive. `SIGINT` sets a stop flag, the summary prints in the main loop, and the exit code is 1 on total loss.

Layout: `main.c` (dispatch and loop), `args.c`, `resolve.c`, `socket.c`, `send.c`, `recv.c`, `checksum.c`, `stats.c`, `verbose.c`, `signals.c`, plus shared wire structs in `include/ft_ping.h`.

## Testing

- `src/*.test.c` — munit unit tests for argument parsing, checksum edge cases, statistics and the ICMP type/code mapping; run with `make utests`.
- `tests/integration.sh` — format, loss and error-path checks against the built binary; run with `make test` (root-only cases are skipped otherwise).
- `integration_tests.sh` — root-only suite of 18 inetutils-derived cases, including a valgrind run.

## Notes

- Implements the mandatory subject scope: runs are continuous and end with `SIGINT`. TTL is set with `--ttl` rather than the `-t` shorthand, and verbose mode adds the ICMP identifier to the `PING` line instead of inetutils’ startup banner.
