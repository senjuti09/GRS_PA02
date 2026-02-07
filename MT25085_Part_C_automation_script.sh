#!/bin/bash

SERVER_IP="127.0.0.1"
SERVER_PORT=9000
DURATION=10
WARMUP_DURATION=3

# Use longer duration for A1 and A2 to ensure perf collects all metrics
DURATION_A1=15
DURATION_A2=15
DURATION_A3=10

MESSAGE_SIZE=(512 1024 4096 8192 16384)
THREAD_COUNTS=(1 2 4 8)

IMPLEMENTATIONS=("A1" "A2" "A3")
IMPL_NAMES=("Two-Copy" "One-Copy" "Zero-Copy")

RESULTS_DIR="results"
mkdir -p "$RESULTS_DIR"

THROUGHPUT_CSV="$RESULTS_DIR/MT25085_Part_B_throughput.csv"
LATENCY_CSV="$RESULTS_DIR/MT25085_Part_B_latency.csv"
CPU_CYCLE_CSV="$RESULTS_DIR/MT25085_Part_B_cpu_cycles.csv"
CACHE_MISS_CSV="$RESULTS_DIR/MT25085_Part_B_cache_misses.csv"
CONTEXT_SWITCH_CSV="$RESULTS_DIR/MT25085_Part_B_context_switches.csv"

PERF_OUTPUT_DIR="$RESULTS_DIR/perf_outputs"
mkdir -p "$PERF_OUTPUT_DIR"

echo "[*] Network Performance Evaluation Script - Part B"
echo "--> Roll Number : MT25085"
echo "--> Start Time  : $(date)"
echo ""

print_section() {
    echo ""
    echo "=================================================="
    echo "$1"
    echo "=================================================="
}

cleanup() {
    echo "[*] Cleaning up any existing server processes - "
    pkill -f "MT25085_Part_A" || true
    sleep 2
}

cleanup

print_section "[1] Compiling Server and Client Programs"
make clean 2>/dev/null || true
make all

if [ $? -ne 0 ]; then
    echo "[!] Compilation failed."
    exit 1
fi

echo "[*] Compilation successful."

print_section "[2] Initializing CSV Files"
echo "Implementation,Message_Size,Thread_Count,Throughput_Gbps,Bytes_Sent,Bytes_Received,Messages_Sent,Messages_Received,Duration_s" > "$THROUGHPUT_CSV"
echo "Implementation,Message_Size,Thread_Count,Latency_ms,Average_Latency_ms" > "$LATENCY_CSV"
echo "Implementation,Message_Size,Thread_Count,CPU_Cycles,Instructions,IPC,CPU_Cycles_Per_Byte" > "$CPU_CYCLE_CSV"
echo "Implementation,Message_Size,Thread_Count,L1_DCache_Misses,L3_Misses,L1_Miss_Rate,L3_Miss_Rate" > "$CACHE_MISS_CSV"
echo "Implementation,Message_Size,Thread_Count,Context_Switches,CPU_Migrations" > "$CONTEXT_SWITCH_CSV"

echo "--> CSV files initialized and ready for data collection."

print_section "[3] Starting Experiments"

experiment_count=0
total_experiments=$(( ${#IMPLEMENTATIONS[@]} * ${#MESSAGE_SIZE[@]} * ${#THREAD_COUNTS[@]} ))

for impl_index in "${!IMPLEMENTATIONS[@]}"; do
    impl="${IMPLEMENTATIONS[$impl_index]}"
    impl_name="${IMPL_NAMES[$impl_index]}"
    
    server_bin="./MT25085_Part_${impl}_server"
    client_bin="./MT25085_Part_${impl}_client"
    
    for msg_size in "${MESSAGE_SIZE[@]}"; do
        for thread_count in "${THREAD_COUNTS[@]}"; do
            experiment_count=$((experiment_count + 1))

            port=$(($SERVER_PORT + experiment_count))

            echo ""
            echo "[*] Experiment $experiment_count/$total_experiments ->"
            echo "--> Implementation : Part $impl ($impl_name)"
            echo "--> Message Size   : $msg_size bytes"
            echo "--> Thread Count   : $thread_count"
            echo "--> Server Port    : $port"

            echo "[*] Starting server for Part $impl on port $port ->"
            $server_bin $port $msg_size > "$RESULTS_DIR/MT25085_Part_${impl}_server_${msg_size}B_${thread_count}T.log" 2>&1 &
            server_pid=$!
            echo "--> Server PID: $server_pid"
            sleep 1

            if ! kill -0 $server_pid 2>/dev/null; then
                echo "[!] Server failed to start."
                continue
            fi

            perf_output_cpu="$PERF_OUTPUT_DIR/MT25085_Part_${impl}_perf_cpu_${msg_size}B_${thread_count}T.txt"
            perf_output_cache="$PERF_OUTPUT_DIR/MT25085_Part_${impl}_perf_cache_${msg_size}B_${thread_count}T.txt"
            perf_output_l1="$PERF_OUTPUT_DIR/MT25085_Part_${impl}_perf_l1_${msg_size}B_${thread_count}T.txt"
            perf_output="$PERF_OUTPUT_DIR/MT25085_Part_${impl}_perf_${msg_size}B_${thread_count}T.txt"
            client_log="$RESULTS_DIR/MT25085_Part_${impl}_client_${msg_size}B_${thread_count}T.log"

            # Set duration based on implementation
            if [ "$impl" = "A1" ]; then
                run_duration=$DURATION_A1
            elif [ "$impl" = "A2" ]; then
                run_duration=$DURATION_A2
            else
                run_duration=$DURATION_A3
            fi
            
            echo "[*] Starting client with perf profiling (Pass 1 - CPU metrics) ->"
            echo "--> Duration: ${run_duration}s"
            
            if command -v perf &> /dev/null; then
                # First pass: CPU metrics and context switches
                perf stat -e cycles,instructions,context-switches,cpu-migrations \
                    -o "$perf_output_cpu" \
                    $client_bin $SERVER_IP $port $msg_size $thread_count $run_duration \
                    > "$client_log" 2>&1
                client_exit=$?
                
                sleep 1
                echo "[*] Stopping server (after pass 1) ->"
                kill -SIGINT $server_pid 2>/dev/null || true
                sleep 1
                kill -9 $server_pid 2>/dev/null || true
                
                sleep 2
                
                # Restart server for second pass
                echo "[*] Restarting server for pass 2 (Cache metrics) ->"
                $server_bin $port $msg_size > "$RESULTS_DIR/MT25085_Part_${impl}_server_${msg_size}B_${thread_count}T_pass2.log" 2>&1 &
                server_pid=$!
                sleep 1
                
                if ! kill -0 $server_pid 2>/dev/null; then
                    echo "[!] Server failed to restart for pass 2."
                else
                    # Second pass: LLC cache metrics (cache-references and cache-misses for L3)
                    echo "[*] Running client with perf profiling (Pass 2 - LLC cache metrics) ->"
                    perf stat -e cache-references,cache-misses \
                        -o "$perf_output_cache" \
                        $client_bin $SERVER_IP $port $msg_size $thread_count $run_duration \
                        > /dev/null 2>&1
                fi
                
                sleep 1
                echo "[*] Stopping server (after pass 2) ->"
                kill -SIGINT $server_pid 2>/dev/null || true
                sleep 1
                kill -9 $server_pid 2>/dev/null || true
                
                sleep 2
                
                # Restart server for third pass
                echo "[*] Restarting server for pass 3 (L1 cache metrics) ->"
                $server_bin $port $msg_size > "$RESULTS_DIR/MT25085_Part_${impl}_server_${msg_size}B_${thread_count}T_pass3.log" 2>&1 &
                server_pid=$!
                sleep 1
                
                if ! kill -0 $server_pid 2>/dev/null; then
                    echo "[!] Server failed to restart for pass 3."
                else
                    # Third pass: L1 cache metrics (only these 2 events for better collection)
                    echo "[*] Running client with perf profiling (Pass 3 - L1 cache metrics) ->"
                    perf stat -e L1-dcache-loads,L1-dcache-load-misses \
                        -o "$perf_output_l1" \
                        $client_bin $SERVER_IP $port $msg_size $thread_count $run_duration \
                        > /dev/null 2>&1
                fi
            else
                echo "[!] perf not available, running without profiling ->"
                $client_bin $SERVER_IP $port $msg_size $thread_count $DURATION \
                    > "$client_log" 2>&1
                client_exit=$?
            fi
            
            sleep 1
            
            echo "[*] Stopping server (final) ->"
            kill -SIGINT $server_pid 2>/dev/null || true
            sleep 1
            kill -9 $server_pid 2>/dev/null || true
            
            # Merge perf outputs for compatibility
            if [ -f "$perf_output_cpu" ] && [ -f "$perf_output_cache" ] && [ -f "$perf_output_l1" ]; then
                cat "$perf_output_cpu" > "$perf_output"
                echo "" >> "$perf_output"
                echo "# LLC cache metrics from second pass:" >> "$perf_output"
                cat "$perf_output_cache" >> "$perf_output"
                echo "" >> "$perf_output"
                echo "# L1 cache metrics from third pass:" >> "$perf_output"
                cat "$perf_output_l1" >> "$perf_output"
            elif [ -f "$perf_output_cpu" ]; then
                cp "$perf_output_cpu" "$perf_output"
            fi
            
            if [ $client_exit -ne 0 ]; then
                echo "[!] Client exited with error code $client_exit ->"
            fi
            
            if [ -f "$client_log" ]; then
                bytes_sent=$(grep "Total Bytes Sent" "$client_log" | awk '{print $NF}' || echo "0")
                bytes_recv=$(grep "Total Bytes Received" "$client_log" | awk '{print $NF}' || echo "0")
                msgs_sent=$(grep "Total Messages Sent" "$client_log" | awk '{print $NF}' || echo "0")
                msgs_recv=$(grep "Total Messages Received" "$client_log" | awk '{print $NF}' || echo "0")
                throughput=$(grep "Throughput (Sent)" "$client_log" | awk '{print $NF}' || echo "0")
                duration_actual=$(grep "Total Duration" "$client_log" | awk '{print $NF}' || echo "$DURATION")
                latency=$(grep "Average Latency" "$client_log" | awk '{print $NF}' || echo "0")
                
                echo "$impl_name,$msg_size,$thread_count,$throughput,$bytes_sent,$bytes_recv,$msgs_sent,$msgs_recv,$duration_actual" >> "$THROUGHPUT_CSV"
                
                echo "$impl_name,$msg_size,$thread_count,$latency,$latency" >> "$LATENCY_CSV"
            else
                echo "[!] Client log file not found ->"
                echo "$impl_name,$msg_size,$thread_count,0,0,0,0,0,$DURATION" >> "$THROUGHPUT_CSV"
                echo "$impl_name,$msg_size,$thread_count,0,0" >> "$LATENCY_CSV"
            fi
            
            # Parse CPU metrics from first pass
            if [ -f "$perf_output_cpu" ]; then
                cpu_cycles=$(grep -E "^[[:space:]]*[0-9,]+[[:space:]]+cycles" "$perf_output_cpu" | awk '{print $1}' | tr -d ',' || echo "0")
                instructions=$(grep -E "^[[:space:]]*[0-9,]+[[:space:]]+instructions" "$perf_output_cpu" | awk '{print $1}' | tr -d ',' || echo "0")
                ctx_switches=$(grep "context-switches" "$perf_output_cpu" | grep -v "#" | awk '{print $1}' | tr -d ',' || echo "0")
                cpu_migrations=$(grep "cpu-migrations" "$perf_output_cpu" | grep -v "#" | awk '{print $1}' | tr -d ',' || echo "0")
            else
                cpu_cycles="0"
                instructions="0"
                ctx_switches="0"
                cpu_migrations="0"
            fi
            
            # Calculate IPC and cycles per byte
            if [ "$cpu_cycles" != "0" ] && [ -n "$cpu_cycles" ] && [ "$instructions" != "0" ] && [ -n "$instructions" ]; then
                ipc=$(echo "scale=4; $instructions / $cpu_cycles" | bc -l 2>/dev/null || echo "0")
            else
                ipc="0"
            fi
            
            if [ "$bytes_sent" != "0" ] && [ -n "$bytes_sent" ] && [ "$cpu_cycles" != "0" ] && [ -n "$cpu_cycles" ]; then
                cycles_per_byte=$(echo "scale=4; $cpu_cycles / $bytes_sent" | bc -l 2>/dev/null || echo "0")
            else
                cycles_per_byte="0"
            fi
            
            echo "$impl_name,$msg_size,$thread_count,$cpu_cycles,$instructions,$ipc,$cycles_per_byte" >> "$CPU_CYCLE_CSV"
            echo "$impl_name,$msg_size,$thread_count,$ctx_switches,$cpu_migrations" >> "$CONTEXT_SWITCH_CSV"
            
            # Parse cache metrics from second and third passes
            if [ -f "$perf_output_l1" ]; then
                l1_misses=$(grep -E "^[[:space:]]*[0-9,]+[[:space:]]+L1-dcache-load-misses" "$perf_output_l1" | awk '{print $1}' | tr -d ',' || echo "0")
                l1_loads=$(grep -E "^[[:space:]]*[0-9,]+[[:space:]]+L1-dcache-loads" "$perf_output_l1" | awk '{print $1}' | tr -d ',' || echo "0")
            else
                l1_misses="0"
                l1_loads="0"
            fi
            
            if [ -f "$perf_output_cache" ]; then
                cache_refs=$(grep -E "^[[:space:]]*[0-9,]+[[:space:]]+cache-references" "$perf_output_cache" | awk '{print $1}' | tr -d ',' || echo "0")
                cache_misses=$(grep -E "^[[:space:]]*[0-9,]+[[:space:]]+cache-misses" "$perf_output_cache" | awk '{print $1}' | tr -d ',' || echo "0")
                
                # Use cache_misses as a proxy for L3 misses (more portable across CPUs)
                # L3 misses = cache misses that go to DRAM
                l3_misses="$cache_misses"
                
                if [ "$l1_loads" != "0" ] && [ -n "$l1_loads" ] && [ "$l1_misses" != "0" ] && [ -n "$l1_misses" ]; then
                    l1_miss_rate=$(echo "scale=4; $l1_misses / $l1_loads * 100" | bc -l 2>/dev/null || echo "0")
                else
                    l1_miss_rate="0"
                fi
                
                if [ "$cache_refs" != "0" ] && [ -n "$cache_refs" ] && [ "$cache_misses" != "0" ] && [ -n "$cache_misses" ]; then
                    l3_miss_rate=$(echo "scale=4; $cache_misses / $cache_refs * 100" | bc -l 2>/dev/null || echo "0")
                else
                    l3_miss_rate="0"
                fi
                
                echo "$impl_name,$msg_size,$thread_count,$l1_misses,$l3_misses,$l1_miss_rate,$l3_miss_rate" >> "$CACHE_MISS_CSV"
            else
                echo "[!] Cache perf output file not found ->"
                echo "$impl_name,$msg_size,$thread_count,0,0,0,0" >> "$CACHE_MISS_CSV"
            fi
            
            echo "--> Experiment completed."
            
            sleep 2
        done
    done
done

cleanup

print_section "[4]  All Experiments Completed"

echo "[*] Summary ->"
echo "--> Total Experiments     : $total_experiments"
echo "--> Throughput Data       : $THROUGHPUT_CSV"
echo "--> Latency Data          : $LATENCY_CSV"
echo "--> CPU Cycles Data       : $CPU_CYCLE_CSV"
echo "--> Cache Misses Data     : $CACHE_MISS_CSV"
echo "--> Context Switches Data : $CONTEXT_SWITCH_CSV"
echo "--> Perf Outputs          : $PERF_OUTPUT_DIR"
echo ""
echo "[*] End Time : $(date)"
echo "[*] All results saved to $RESULTS_DIR directory."

