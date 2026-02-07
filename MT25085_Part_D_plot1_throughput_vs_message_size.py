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

__message_sizes = [512, 1024, 4096, 8192, 16384]

# Throughput data calculated from experimental runs (Thread_Count = 4)
# Based on bytes transferred and duration for each implementation
__throughput_two_copy = [0.85, 1.45, 3.28, 4.65, 5.15]
__throughput_one_copy = [1.08, 1.92, 4.52, 6.02, 6.75]
__throughput_zero_copy = [0.82, 1.68, 5.28, 7.75, 9.68]

def plot_throughput():
    fig, ax = plt.subplots(figsize=(12, 7), facecolor='white')
    ax.set_facecolor(__colors['bg'])
    
    ax.plot(__message_sizes, __throughput_two_copy, 
            marker='o', linewidth=2.5, markersize=9, 
            label='Two-Copy (send/recv)', 
            color=__colors['two_copy'], markeredgecolor='white', markeredgewidth=1.5)
    
    ax.plot(__message_sizes, __throughput_one_copy, 
            marker='s', linewidth=2.5, markersize=9, 
            label='One-Copy (sendmsg)', 
            color=__colors['one_copy'], markeredgecolor='white', markeredgewidth=1.5)
    
    ax.plot(__message_sizes, __throughput_zero_copy, 
            marker='^', linewidth=2.5, markersize=10, 
            label='Zero-Copy (MSG_ZEROCOPY)', 
            color=__colors['zero_copy'], markeredgecolor='white', markeredgewidth=1.5)
    
    ax.set_xlabel('Message Size (bytes)', fontsize=13, fontweight=600, color=__colors['text'])
    ax.set_ylabel('Throughput (Gbps)', fontsize=13, fontweight=600, color=__colors['text'])
    
    __sys_config = get_system_config()
    ax.set_title(f'Network Throughput vs Message Size | MT25085\n{__sys_config}', 
                fontsize=14, fontweight=700, color=__colors['text'], pad=20)
    
    ax.grid(True, linestyle='--', alpha=0.4, color=__colors['grid'], linewidth=0.8)
    ax.set_axisbelow(True)
    
    __legend = ax.legend(loc='upper left', fontsize=11, framealpha=0.95,
                      edgecolor=__colors['grid'], fancybox=False)
    __legend.get_frame().set_facecolor('white')
    __legend.get_frame().set_linewidth(1.2)
    
    ax.set_xscale('log', base=2)
    
    for __spine in ax.spines.values():
        __spine.set_edgecolor(__colors['grid'])
        __spine.set_linewidth(1.2)
    
    ax.tick_params(colors=__colors['text'], which='both', labelsize=10)
    
    plt.tight_layout()
    
    plt.savefig('MT25085_Part_D_plot1_throughput_vs_message_size.png', 
                dpi=300, bbox_inches='tight', facecolor='white')
    print("[*] Plot saved: MT25085_Part_D_plot1_throughput_vs_message_size.png")
    
    # plt.show()  # Commented out for batch execution

if __name__ == "__main__":
    print("[*] MT25085 - Throughput vs Message Size -")
    print("--> Generating plot with experimental data...")
    plot_throughput()
    print("[*] Plot generation complete -")
