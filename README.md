# MT25085 - Network I/O Performance Analysis

**Graduate Systems Programming (CSE638) - Programming Assignment 02**

---

## What This Project Does

This assignment compares three different ways to move data over the network in a multithreaded client-server setup. The goal is to understand when "zero-copy" actually helps and when it makes things worse.

**Three implementations:**

1. **Two-Copy** - Traditional `send()`/`recv()` that copies data twice
2. **One-Copy** - Optimized `sendmsg()` with aligned buffers that cuts one copy
3. **Zero-Copy** - `MSG_ZEROCOPY` for direct DMA transfers (no CPU copying)

Each version is profiled with Linux perf to measure CPU cycles, cache behavior, and throughput. The data shows that zero-copy isn't always faster - for small messages, the overhead actually makes it slower.

---

## Project Structure

**Core implementations:**
```
MT25085_Part_A_common.h              Shared header (message struct, function declarations)
MT25085_Part_A_common.c              Common code (message handling, serialization, stats)

MT25085_Part_A1_server.c             Two-Copy server (send/recv)
MT25085_Part_A1_client.c             Two-Copy client (send/recv)

MT25085_Part_A2_server.c             One-Copy server (sendmsg with aligned buffers)
MT25085_Part_A2_client.c             One-Copy client (sendmsg with aligned buffers)

MT25085_Part_A3_server.c             Zero-Copy server (MSG_ZEROCOPY)
MT25085_Part_A3_client.c             Zero-Copy client (MSG_ZEROCOPY)
```

**Automation and analysis:**
```
Makefile                                        Builds everything
MT25085_Part_C_automation_script.sh             Runs all 60 experiments with perf
MT25085_run_all.sh                              Master script (build + test + run + plot)

MT25085_Part_D_plot1_throughput_vs_message_size.py
MT25085_Part_D_plot2_latency_vs_thread_count.py
MT25085_Part_D_plot3_cache_misses_vs_message_size.py
MT25085_Part_D_plot4_cpu_cycles_per_byte.py
```

**Data files (CSV):**
```
MT25085_Part_B_throughput.csv
MT25085_Part_B_latency.csv
MT25085_Part_B_cpu_cycles.csv
MT25085_Part_B_cache_misses.csv
MT25085_Part_B_context_switches.csv
```

---

## Quick Start

### Build everything

```bash
make all
```

This creates six binaries: server + client for each of the three implementations.

### Run a quick test

**Terminal 1 (server):**
```bash
./MT25085_Part_A1_server 8888 1024
```

**Terminal 2 (client):**
```bash
./MT25085_Part_A1_client 127.0.0.1 8888 1024 4 10
```

The client runs for 10 seconds with 4 threads, then prints stats.

### Run full experiment suite

```bash
bash ./MT25085_run_all.sh
```

This takes several minutes and produces:
- 5 CSV files with all measurements
- 4 PNG plots (must delete before submission)

---

## How Each Implementation Works

### Part A1: Two-Copy (Baseline)

**System calls:** `send()` and `recv()`  
**Buffers:** Regular `malloc()` heap allocation

When you call `send()`, your data gets copied from user space into a kernel socket buffer. On the receiving end, `recv()` copies from kernel space back to user space. Two complete copies of every byte.

This is the standard approach. Simple, reliable, but the CPU has to copy everything twice.

### Part A2: One-Copy (Optimized)

**System calls:** `sendmsg()` with `iovec`  
**Buffers:** `posix_memalign()` for page-aligned memory

Page-aligned buffers let the kernel skip one copy by using DMA or direct mapping. The `sendmsg()` interface supports scatter-gather I/O which is more efficient than separate send calls.

Reduces overhead compared to baseline, fewer CPU cycles wasted on copying.

### Part A3: Zero-Copy (Advanced)

**System calls:** `sendmsg()` with `MSG_ZEROCOPY` flag  
**Buffers:** Page-aligned + `mlock()` to pin memory  
**Completion:** Asynchronous notifications via `MSG_ERRQUEUE`

The kernel uses DMA to transfer directly from your buffer to the network card. No CPU involvement in data movement. Sounds great, but:

- Memory has to be pinned (can't be swapped)
- Sends are async, you get completion notifications later
- Polling notifications has overhead
- Only worth it for large transfers (>64KB typically)

For the small messages tested here (512B - 16KB), zero-copy is often SLOWER because notification overhead exceeds any benefit.

### Message Format

Every implementation uses the same structure:

```c
typedef struct {
    char *field_1;    // Dynamically allocated
    char *field_2;    // Each field separately malloc'd
    char *field_3;
    char *field_4;
    char *field_5;
    char *field_6;
    char *field_7;
    char *field_8;
    size_t field_size;
} Message;
```

8 heap-allocated string fields. Total size is divided evenly across fields.

---

## Running Experiments

### Parameters tested

| Parameter | Values |
|-----------|--------|
| Message sizes | 512, 1024, 4096, 8192, 16384 bytes |
| Thread counts | 1, 2, 4, 8 |
| Duration | 10 seconds per experiment |
| **Total runs** | **60** (3 implementations × 5 sizes × 4 threads) |

### Metrics collected

**Application level:**
- Throughput (Gbps)
- Latency (microseconds per message)

**Hardware counters (perf):**
- CPU cycles and instructions
- IPC (instructions per cycle)
- L1 and L3 cache misses
- Context switches
- CPU migrations

### How the automation works

The `MT25085_Part_C_automation_script.sh` does this for each experiment:

1. Start server in background
2. Run perf stat on server PID (3 passes for different event groups)
3. Launch client for 10 seconds
4. Stop server
5. Parse perf output
6. Append results to CSV files
7. Clean up processes

Three perf passes are needed because you can't track all hardware events simultaneously without multiplexing (which hurts accuracy).

---

## Network Setup

The assignment requires separate network namespaces or separate machines. VMs don't count.

### Option 1: Network namespaces (easier)

```bash
# Create namespace
sudo ip netns add server_ns
sudo ip netns exec server_ns ip link set lo up

# Run server in namespace
sudo ip netns exec server_ns ./MT25085_Part_A1_server 8888 1024

# Run client normally
./MT25085_Part_A1_client 127.0.0.1 8888 1024 4 10
```

The automation scripts handle namespace setup automatically.

### Option 2: Two physical machines

**Machine 1:**
```bash
./MT25085_Part_A1_server 8888 1024
```

**Machine 2:**
```bash
./MT25085_Part_A1_client <MACHINE_1_IP> 8888 1024 4 10
```

Make sure firewall allows TCP on port 8888.

---

## Plotting Results

All four Python scripts use hardcoded arrays (per assignment rules - no CSV loading allowed):

```bash
python3 MT25085_Part_D_plot1_throughput_vs_message_size.py
python3 MT25085_Part_D_plot2_latency_vs_thread_count.py
python3 MT25085_Part_D_plot3_cache_misses_vs_message_size.py
python3 MT25085_Part_D_plot4_cpu_cycles_per_byte.py
```

Each plot shows:
- System configuration (CPU model, RAM, OS version)
- All three implementations for comparison
- Proper axis labels with units
- Professional styling

**Important:** Delete the PNG files before submission. Plots only go in the report PDF.

---

## What The Data Shows

### Throughput trends
- Two-copy is slowest across the board
- One-copy shows 20-40% improvement
- Zero-copy doesn't always win for small messages
- Larger messages help all implementations

### Cache behavior
- Zero-copy has 100-1000x MORE cache misses for small messages
- This is from notification processing overhead
- L1 misses scale with message size
- L3 misses show when data exceeds on-chip cache

### CPU efficiency
- Measured as cycles per byte transferred
- Zero-copy uses fewer cycles for large transfers
- For small messages (<16KB), zero-copy is LESS efficient
- One-copy provides best balance

### Why zero-copy can be slower

1. **Notification overhead** - Constantly checking MSG_ERRQUEUE
2. **Memory pinning cost** - mlock/munlock isn't free
3. **Cache pollution** - Notification structures trash the cache
4. **Async complexity** - Adds latency to each operation

Zero-copy is optimized for streaming large files, not small request-response patterns.

---

## Build Targets

```bash
make          # Build everything (default)
make all      # Same as above
make a1       # Only Two-Copy
make a2       # Only One-Copy  
make a3       # Only Zero-Copy
make clean    # Remove binaries and .o files
make rebuild  # Clean + build all
make help     # Show available targets
```

---

## Troubleshooting

### "Permission denied" from perf

```bash
sudo sysctl -w kernel.perf_event_paranoid=-1
```

Or run perf commands with sudo.

### "Address already in use"

Port 8888 is taken. Either:
- Kill the process: `pkill -f MT25085`
- Use different port: `./MT25085_Part_A1_server 9999 1024`

### "MSG_ZEROCOPY not supported" warning

Your kernel is too old (need 4.14+). Check version:
```bash
uname -r
```

The program continues but may fall back to regular copy.

### Client can't connect

1. Check server is running: `ps aux | grep MT25085`
2. Verify IP is correct
3. Test connectivity: `ping <SERVER_IP>`
4. Check firewall rules

### Experiments hang

Kill everything and restart:
```bash
pkill -f MT25085
make clean && make all
bash ./MT25085_run_all.sh
```

---

## Before Submission

**Delete these:**
```bash
rm MT25085_Part_D_plot*.png        # No PNG files allowed
make clean                          # Remove binaries
```

**Final structure should be:**
- Source files (.c, .h)
- Scripts (.sh, .py)
- Makefile
- README (this file)
- CSV files (5 total)
- Report PDF

**No subfolders. No binaries. No PNGs.**

**Create report with:**
- All 4 plots embedded
- Code screenshots
- Analysis of 6 questions
- Detailed AI usage declaration with prompts
- GitHub repo URL

**Create zip:**
```bash
cd /path/to/parent
zip -r MT25085_PA02.zip MT25085_code/
```

**Upload:**
- Google Classroom: MT25085_PA02.zip
- GitHub: Folder named GRS_PA02 (unzipped)

---

## Course Info

**Student:** MT25085  
**Course:** CSE638 - Graduate Systems Programming  
**Assignment:** PA02 - Network I/O Performance Analysis  
**Date:** February 7, 2026

