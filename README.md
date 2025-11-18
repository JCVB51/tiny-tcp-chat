# Tiny TCP Chat (`select()` Demo in C)

A minimal example of TCP networking and multiplexed I/O using `select()` in C.  
Includes a sender, a receiver, and a standalone `select()` demo.

## 📂 Files
- `vcrec.c` – TCP receiver/server (binds, listens, accepts one client)
- `vcsend.c` – TCP sender/client (connects to the receiver)
- `select.c` – Demonstrates `select()` and signal handling
- `Makefile` – Build instructions

## ⚙️ Build
```bash
make
# or clean binaries
make clean

