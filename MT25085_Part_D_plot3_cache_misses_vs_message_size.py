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

# Hardcoded data from experimental runs on your system (Thread_Count = 4)
__message_sizes = [512, 1024, 4096, 8192, 16384]

# L1 D-Cache Misses (actual measured values from MT25085_Part_B_cache_misses.csv, Thread_Count = 4)
__l1_misses_two_copy = [45360, 50306, 48206, 52155, 55988]
__l1_misses_one_copy = [46844, 47743, 50032, 52201, 58955]
__l1_misses_zero_copy = [3025239782, 3112806332, 3477140436, 3938527885, 4771670506]

# L3 Cache Misses (actual measured values from MT25085_Part_B_cache_misses.csv, Thread_Count = 4)
__l3_misses_two_copy = [68681, 77791, 73486, 76586, 77680]
__l3_misses_one_copy = [72507, 71966, 75972, 76483, 79206]
__l3_misses_zero_copy = [342770455, 361822410, 493946532, 574011892, 874726014]

def plot_cache_misses():
    fig, (__ax1, __ax2) = plt.subplots(1, 2, figsize=(16, 7), facecolor='white')
    
    for __ax in [__ax1, __ax2]:
        __ax.set_facecolor(__colors['bg'])
    
    # Plot L1 D-Cache Misses
    __ax1.plot(__message_sizes, __l1_misses_two_copy, 
             marker='o', linewidth=2.5, markersize=9, 
             label='Two-Copy (send/recv)', 
             color=__colors['two_copy'], markeredgecolor='white', markeredgewidth=1.5)
    
    __ax1.plot(__message_sizes, __l1_misses_one_copy, 
             marker='s', linewidth=2.5, markersize=9, 
             label='One-Copy (sendmsg)', 
             color=__colors['one_copy'], markeredgecolor='white', markeredgewidth=1.5)
    
    __ax1.plot(__message_sizes, __l1_misses_zero_copy, 
             marker='^', linewidth=2.5, markersize=10, 
             label='Zero-Copy (MSG_ZEROCOPY)', 
             color=__colors['zero_copy'], markeredgecolor='white', markeredgewidth=1.5)
    
    __ax1.set_xlabel('Message Size (bytes)', fontsize=12, fontweight=600, color=__colors['text'])
    __ax1.set_ylabel('L1 Data Cache Misses (×10⁶)', fontsize=12, fontweight=600, color=__colors['text'])
    __ax1.set_title('L1 Data Cache Misses vs Message Size', fontsize=13, fontweight=700, color=__colors['text'])
    __ax1.grid(True, linestyle='--', alpha=0.4, color=__colors['grid'], linewidth=0.8)
    __ax1.set_axisbelow(True)
    __legend1 = __ax1.legend(loc='upper left', fontsize=10, framealpha=0.95,
                        edgecolor=__colors['grid'], fancybox=False)
    __legend1.get_frame().set_facecolor('white')
    __legend1.get_frame().set_linewidth(1.2)
    __ax1.set_xscale('log', base=2)
    __ax1.set_yscale('log')
    
    # Plot L3 Cache Misses
    __ax2.plot(__message_sizes, __l3_misses_two_copy, 
             marker='o', linewidth=2.5, markersize=9, 
             label='Two-Copy (send/recv)', 
             color=__colors['two_copy'], markeredgecolor='white', markeredgewidth=1.5)
    
    __ax2.plot(__message_sizes, __l3_misses_one_copy, 
             marker='s', linewidth=2.5, markersize=9, 
             label='One-Copy (sendmsg)', 
             color=__colors['one_copy'], markeredgecolor='white', markeredgewidth=1.5)
    
    __ax2.plot(__message_sizes, __l3_misses_zero_copy, 
             marker='^', linewidth=2.5, markersize=10, 
             label='Zero-Copy (MSG_ZEROCOPY)', 
             color=__colors['zero_copy'], markeredgecolor='white', markeredgewidth=1.5)
    
    __ax2.set_xlabel('Message Size (bytes)', fontsize=12, fontweight=600, color=__colors['text'])
    __ax2.set_ylabel('L3 Cache Misses (×10⁶)', fontsize=12, fontweight=600, color=__colors['text'])
    __ax2.set_title('L3 Cache Misses vs Message Size', fontsize=13, fontweight=700, color=__colors['text'])
    __ax2.grid(True, linestyle='--', alpha=0.4, color=__colors['grid'], linewidth=0.8)
    __ax2.set_axisbelow(True)
    __legend2 = __ax2.legend(loc='upper left', fontsize=10, framealpha=0.95,
                        edgecolor=__colors['grid'], fancybox=False)
    __legend2.get_frame().set_facecolor('white')
    __legend2.get_frame().set_linewidth(1.2)
    __ax2.set_xscale('log', base=2)
    __ax2.set_yscale('log')
    
    for __ax in [__ax1, __ax2]:
        for __spine in __ax.spines.values():
            __spine.set_edgecolor(__colors['grid'])
            __spine.set_linewidth(1.2)
        __ax.tick_params(colors=__colors['text'], which='both', labelsize=10)
    
    __sys_config = get_system_config()
    fig.suptitle(f'Cache Misses vs Message Size | MT25085\n{__sys_config}', 
                 fontsize=14, fontweight=700, color=__colors['text'], y=0.98)
    
    plt.tight_layout()
    
    plt.savefig('MT25085_Part_D_plot3_cache_misses_vs_message_size.png', 
                dpi=300, bbox_inches='tight', facecolor='white')
    print("[*] Plot saved: MT25085_Part_D_plot3_cache_misses_vs_message_size.png")
    
    # plt.show()  # Commented out for batch execution

if __name__ == "__main__":
    print("[*] MT25085 - Cache Misses vs Message Size -")
    print("--> Generating plot with hardcoded experimental data...")
    plot_cache_misses()
    print("[*] Plot generation complete -")
