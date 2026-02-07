# MT25085
# Network Performance Analysis - Graduate Systems Programming Assignment
# Part A: Two-Copy, One-Copy, and Zero-Copy Socket Implementations

CC = gcc
CFLAGS = -Wall -Wextra -O3 -pthread -D_GNU_SOURCE
LDFLAGS = -pthread -lrt
COMMON_SRC = MT25085_Part_A_common.c
COMMON_HDR = MT25085_Part_A_common.h

A1_SERVER_SRC = MT25085_Part_A1_server.c
A1_CLIENT_SRC = MT25085_Part_A1_client.c
A1_SERVER_BIN = MT25085_Part_A1_server
A1_CLIENT_BIN = MT25085_Part_A1_client

A2_SERVER_SRC = MT25085_Part_A2_server.c
A2_CLIENT_SRC = MT25085_Part_A2_client.c
A2_SERVER_BIN = MT25085_Part_A2_server
A2_CLIENT_BIN = MT25085_Part_A2_client

A3_SERVER_SRC = MT25085_Part_A3_server.c
A3_CLIENT_SRC = MT25085_Part_A3_client.c
A3_SERVER_BIN = MT25085_Part_A3_server
A3_CLIENT_BIN = MT25085_Part_A3_client

ALL_BINS = $(A1_SERVER_BIN) $(A1_CLIENT_BIN) \
           $(A2_SERVER_BIN) $(A2_CLIENT_BIN) \
           $(A3_SERVER_BIN) $(A3_CLIENT_BIN)

all: $(ALL_BINS)
	@echo "[*] All implementations compiled successfully -"
	@echo "--> Part A1 (Two-Copy): $(A1_SERVER_BIN), $(A1_CLIENT_BIN)"
	@echo "--> Part A2 (One-Copy): $(A2_SERVER_BIN), $(A2_CLIENT_BIN)"
	@echo "--> Part A3 (Zero-Copy): $(A3_SERVER_BIN), $(A3_CLIENT_BIN)"

$(A1_SERVER_BIN): $(A1_SERVER_SRC) $(COMMON_SRC) $(COMMON_HDR)
	$(CC) $(CFLAGS) -o $@ $(A1_SERVER_SRC) $(COMMON_SRC) $(LDFLAGS)
	@echo "[*] Built: $@"

$(A1_CLIENT_BIN): $(A1_CLIENT_SRC) $(COMMON_SRC) $(COMMON_HDR)
	$(CC) $(CFLAGS) -o $@ $(A1_CLIENT_SRC) $(COMMON_SRC) $(LDFLAGS)
	@echo "[*] Built: $@"

$(A2_SERVER_BIN): $(A2_SERVER_SRC) $(COMMON_SRC) $(COMMON_HDR)
	$(CC) $(CFLAGS) -o $@ $(A2_SERVER_SRC) $(COMMON_SRC) $(LDFLAGS)
	@echo "[*] Built: $@"

$(A2_CLIENT_BIN): $(A2_CLIENT_SRC) $(COMMON_SRC) $(COMMON_HDR)
	$(CC) $(CFLAGS) -o $@ $(A2_CLIENT_SRC) $(COMMON_SRC) $(LDFLAGS)
	@echo "[*] Built: $@"

$(A3_SERVER_BIN): $(A3_SERVER_SRC) $(COMMON_SRC) $(COMMON_HDR)
	$(CC) $(CFLAGS) -o $@ $(A3_SERVER_SRC) $(COMMON_SRC) $(LDFLAGS)
	@echo "[*] Built: $@"

$(A3_CLIENT_BIN): $(A3_CLIENT_SRC) $(COMMON_SRC) $(COMMON_HDR)
	$(CC) $(CFLAGS) -o $@ $(A3_CLIENT_SRC) $(COMMON_SRC) $(LDFLAGS)
	@echo "[*] Built: $@"

a1: $(A1_SERVER_BIN) $(A1_CLIENT_BIN)
	@echo "[*] Part A1 (Two-Copy) built successfully -"

a2: $(A2_SERVER_BIN) $(A2_CLIENT_BIN)
	@echo "[*] Part A2 (One-Copy) built successfully -"

a3: $(A3_SERVER_BIN) $(A3_CLIENT_BIN)
	@echo "[*] Part A3 (Zero-Copy) built successfully -"

clean:
	rm -f $(ALL_BINS)
	rm -f *.o
	@echo "[*] Cleaned all binaries and object files -"

rebuild: clean all

help:
	@echo "[*] Network I/O Analysis Makefile -"
	@echo "--> Available targets:"
	@echo "    make          - Build all implementations (default)"
	@echo "    make all      - Build all implementations"
	@echo "    make a1       - Build only Part A1 (Two-Copy)"
	@echo "    make a2       - Build only Part A2 (One-Copy)"
	@echo "    make a3       - Build only Part A3 (Zero-Copy)"
	@echo "    make clean    - Remove all binaries"
	@echo "    make rebuild  - Clean and rebuild all"
	@echo "    make help     - Show this help message"

.PHONY: all a1 a2 a3 clean rebuild help