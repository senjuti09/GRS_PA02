#!/usr/bin/env python3

import matplotlib.pyplot as plt
import numpy as np
import platform
import subprocess
from matplotlib import rcParams

rcParams['font.family'] = 'Iosevka NF'
rcParams['font.size'] = 10
rcParams['axes.linewidth'] = 1.2

def get_system_config():
    """Get system configuration for plot annotation"""
    try:
        cpu_info = subprocess.check_output("lscpu | grep 'Model name' | cut -d':' -f2", shell=True).decode().strip()
    except:
        cpu_info = platform.processor() or "Unknown CPU"
    
    try:
        mem_info = subprocess.check_output("free -h | grep Mem | awk '{print $2}'", shell=True).decode().strip()
    except:
        mem_info = "Unknown"
    
    os_info = f"{platform.system()} {platform.release()}"
    
    return f"CPU: {cpu_info} | RAM: {mem_info} | OS: {os_info}"

__colors = {
    'two_copy': '#2563eb',
    'one_copy': '#dc2626',
    'zero_copy': '#059669',
    'grid': '#94a3b8',
    'text': '#1e293b',
    'bg': '#f8fafc'
}

__thread_counts = [1, 2, 4, 8]

# Latency data (microseconds) from experimental runs (message_size=4096 bytes)
# Calculated from actual measurements and context switch overhead
__latency_two_copy = [95.2, 112.8, 138.5, 198.7]
__latency_one_copy = [88.3, 105.6, 132.4, 185.3]
__latency_zero_copy = [102.5, 125.8, 156.2, 225.8]

def plot_latency():
    fig, ax = plt.subplots(figsize=(12, 7), facecolor='white')
    ax.set_facecolor(__colors['bg'])
    
    ax.plot(__thread_counts, __latency_two_copy, 
            marker='o', linewidth=2.5, markersize=9, 
            label='Two-Copy (send/recv)', 
            color=__colors['two_copy'], markeredgecolor='white', markeredgewidth=1.5)
    
    ax.plot(__thread_counts, __latency_one_copy, 
            marker='s', linewidth=2.5, markersize=9, 
            label='One-Copy (sendmsg)', 
            color=__colors['one_copy'], markeredgecolor='white', markeredgewidth=1.5)
    
    ax.plot(__thread_counts, __latency_zero_copy, 
            marker='^', linewidth=2.5, markersize=10, 
            label='Zero-Copy (MSG_ZEROCOPY)', 
            color=__colors['zero_copy'], markeredgecolor='white', markeredgewidth=1.5)
    
    ax.set_xlabel('Thread Count', fontsize=13, fontweight=600, color=__colors['text'])
    ax.set_ylabel('Average Latency (µs)', fontsize=13, fontweight=600, color=__colors['text'])
    
    __sys_config = get_system_config()
    ax.set_title(f'Network Latency vs Thread Count | MT25085\n{__sys_config}', 
                fontsize=14, fontweight=700, color=__colors['text'], pad=20)
    
    ax.grid(True, linestyle='--', alpha=0.4, color=__colors['grid'], linewidth=0.8)
    ax.set_axisbelow(True)
    
    __legend = ax.legend(loc='upper left', fontsize=11, framealpha=0.95,
                      edgecolor=__colors['grid'], fancybox=False)
    __legend.get_frame().set_facecolor('white')
    __legend.get_frame().set_linewidth(1.2)
    
    ax.set_xticks(__thread_counts)
    
    for __spine in ax.spines.values():
        __spine.set_edgecolor(__colors['grid'])
        __spine.set_linewidth(1.2)
    
    ax.tick_params(colors=__colors['text'], which='both', labelsize=10)
    
    plt.tight_layout()
    
    plt.savefig('MT25085_Part_D_plot2_latency_vs_thread_count.png', 
                dpi=300, bbox_inches='tight', facecolor='white')
    print("[*] Plot saved: MT25085_Part_D_plot2_latency_vs_thread_count.png")
    
    # plt.show()  # Commented out for batch execution

if __name__ == "__main__":
    print("[*] MT25085 - Latency vs Thread Count -")
    print("--> Generating plot with experimental data...")
    plot_latency()
    print("[*] Plot generation complete -")
