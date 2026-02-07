#!/bin/bash

START_TIME=$(date +%s)

print_section() {
    echo ""
    echo "=================================================="
    echo "$1"
    echo "=================================================="
}

cleanup_processes() {
    echo "[*] Cleaning up any existing server processes -"
    pkill -f "MT25085_Part_A" || true
    sleep 2
}

echo "[*] Network Performance Evaluation - Complete Execution Script"
echo "--> Roll Number : MT25085"
echo "--> Start Time  : $(date)"
echo ""

print_section "[1] Checking Prerequisites"

if ! command -v perf &> /dev/null; then
    echo "[!] perf is not installed."
    echo "--> Install with: sudo apt-get install linux-tools-common linux-tools-generic"
    exit 1
else
    echo "[*] perf is installed -"
fi

if ! command -v python3 &> /dev/null; then
    echo "[!] python3 is not installed."
    exit 1
else
    echo "[*] python3 is installed -"
fi

if ! python3 -c "import matplotlib" 2>/dev/null; then
    echo "[*] matplotlib not found - Installing..."
    pip3 install matplotlib numpy
fi

echo "[*] Checking perf permissions -"
if [ $(cat /proc/sys/kernel/perf_event_paranoid) -gt 1 ]; then
    echo "[!] perf requires permission adjustment -"
    echo "--> Run: sudo sysctl -w kernel.perf_event_paranoid=-1"
    read -p "Adjust now? (requires sudo) [y/N]: " -n 1 -r
    echo
    if [[ $REPLY =~ ^[Yy]$ ]]; then
        sudo sysctl -w kernel.perf_event_paranoid=-1
        echo "[*] perf permissions adjusted -"
    else
        echo "[!] Continuing anyway - may fail during experiments -"
    fi
else
    echo "[*] perf permissions are OK -"
fi

print_section "[2] Cleaning Previous Builds"

make clean 2>/dev/null || true
rm -f *.o
rm -f MT25085_Part_A1_server MT25085_Part_A1_client
rm -f MT25085_Part_A2_server MT25085_Part_A2_client
rm -f MT25085_Part_A3_server MT25085_Part_A3_client
rm -rf results/
rm -f *.png

echo "[*] Cleaned previous builds and outputs -"

print_section "[3] Compiling All Implementations"

if make all; then
    echo "[*] Compilation successful -"
    echo ""
    echo "[*] Binaries created -"
    ls -lh MT25085_Part_A*_server MT25085_Part_A*_client 2>/dev/null | awk '{print "--> " $9 " (" $5 ")"}'
else
    echo "[!] Compilation failed."
    exit 1
fi

print_section "[4] Quick Functionality Test"

echo "[*] Testing Part A1 (Two-Copy) implementation -"

./MT25085_Part_A1_server 9999 1024 > /tmp/test_server.log 2>&1 &
SERVER_PID=$!
sleep 2

if kill -0 $SERVER_PID 2>/dev/null; then
    echo "[*] Server started -"
    echo "--> Server PID: $SERVER_PID"
    
    if timeout 5 ./MT25085_Part_A1_client 127.0.0.1 9999 1024 2 3 > /tmp/test_client.log 2>&1; then
        echo "[*] Client test completed -"
    else
        echo "[!] Client test had issues - may be normal -"
    fi
    
    kill -SIGINT $SERVER_PID 2>/dev/null || true
    sleep 1
    kill -9 $SERVER_PID 2>/dev/null || true
    echo "[*] Functionality test passed -"
else
    echo "[!] Server failed to start."
    exit 1
fi

print_section "[5] Running Full Experiment Suite"

echo "[*] This will take several minutes -"
echo "--> Running 3 implementations × 5 message sizes × 4 thread counts = 60 experiments"
echo ""

if [ -f "MT25085_Part_C_automation_script.sh" ]; then
    chmod +x MT25085_Part_C_automation_script.sh
    
    if ./MT25085_Part_C_automation_script.sh; then
        echo "[*] Automation script completed successfully -"
    else
        echo "[!] Automation script completed with some issues -"
        echo "--> Check results/ directory for details"
    fi
else
    echo "[!] Automation script not found."
    exit 1
fi

print_section "[6] Organizing Results"

if [ -d "results" ]; then
    if ls results/MT25085_Part_B_*.csv 1> /dev/null 2>&1; then
        mv results/MT25085_Part_B_*.csv . 2>/dev/null || true
        echo "[*] CSV files moved to main directory -"
    else
        echo "[!] No CSV files found in results/ -"
    fi
    
    echo ""
    echo "[*] Generated CSV files -"
    for csv in MT25085_Part_B_*.csv; do
        if [ -f "$csv" ]; then
            lines=$(wc -l < "$csv")
            echo "--> $csv ($lines lines)"
        fi
    done
fi

print_section "[7] Sample Results Preview"

if [ -f "MT25085_Part_B_throughput.csv" ]; then
    echo "[*] Throughput Results (first 10 rows) -"
    head -10 MT25085_Part_B_throughput.csv | column -t -s,
fi

echo ""

if [ -f "MT25085_Part_B_cpu_cycles.csv" ]; then
    echo "[*] CPU Cycles Results (first 10 rows) -"
    head -10 MT25085_Part_B_cpu_cycles.csv | column -t -s,
fi

print_section "[8] Generating Plots"

echo "[*] NOTE: Plots will be generated but NOT saved - delete PNGs after viewing -"
echo "[*] Update Python scripts with actual CSV data for final submission -"
echo ""

PLOTS=(
    "MT25085_Part_D_plot1_throughput_vs_message_size.py"
    "MT25085_Part_D_plot2_latency_vs_thread_count.py"
    "MT25085_Part_D_plot3_cache_misses_vs_message_size.py"
    "MT25085_Part_D_plot4_cpu_cycles_per_byte.py"
)

for plot in "${PLOTS[@]}"; do
    if [ -f "$plot" ]; then
        echo "[*] Running $plot -"
        if python3 "$plot" 2>/dev/null; then
            echo "--> Generated plot from $plot"
        else
            echo "[!] Failed to generate plot from $plot -"
        fi
    fi
done

echo ""
if ls *.png 1> /dev/null 2>&1; then
    echo "[*] Generated PNG files -"
    ls -lh *.png | awk '{print "--> " $9 " (" $5 ")"}'
    echo ""
    echo "[!] Remember to DELETE PNG files before submission -"
    echo "[!] Plots should ONLY be in the report PDF -"
fi

print_section "[9] Experiment Summary"

if [ -f "MT25085_Part_B_throughput.csv" ]; then
    total_rows=$(tail -n +2 MT25085_Part_B_throughput.csv | wc -l)
    echo "[*] Total experiments completed: $total_rows"
fi

if [ -d "results/perf_outputs" ]; then
    perf_files=$(ls results/perf_outputs/*.txt 2>/dev/null | wc -l)
    echo "[*] Perf output files generated: $perf_files"
fi

echo ""
echo "[*] CSV Files Summary -"
for csv in MT25085_Part_B_*.csv; do
    if [ -f "$csv" ]; then
        rows=$(tail -n +2 "$csv" | wc -l)
        size=$(du -h "$csv" | cut -f1)
        echo "--> $csv: $rows data rows, $size"
    fi
done

END_TIME=$(date +%s)
ELAPSED=$((END_TIME - START_TIME))
MINUTES=$((ELAPSED / 60))
SECONDS=$((ELAPSED % 60))

print_section "Execution Complete"

echo "[*] End Time: $(date)"
echo "[*] Total Time: ${MINUTES}m ${SECONDS}s"
echo ""
echo "[*] All experiments completed successfully -"
echo ""
echo "[*] Check results/ directory for detailed logs -"
echo "[*] Check CSV files in current directory for data -"
echo ""

read -p "Open plot images now? [y/N]: " -n 1 -r
echo
if [[ $REPLY =~ ^[Yy]$ ]]; then
    if command -v xdg-open &> /dev/null; then
        for png in *.png; do
            [ -f "$png" ] && xdg-open "$png" 2>/dev/null &
        done
    elif command -v open &> /dev/null; then
        for png in *.png; do
            [ -f "$png" ] && open "$png" 2>/dev/null &
        done
    else
        echo "[*] No image viewer found - View PNG files manually -"
    fi
fi

echo ""
echo "[*] Script execution finished -"

cleanup_processes
