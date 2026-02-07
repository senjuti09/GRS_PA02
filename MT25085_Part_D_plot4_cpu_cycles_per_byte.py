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

# CPU cycles data from MT25085_Part_B_cpu_cycles.csv (Thread_Count = 4)
# Calculating cycles per byte from total CPU cycles
__cycles_per_byte_two_copy = [3656916/(512*10), 3446146/(1024*10), 3718243/(4096*10), 3842315/(8192*10), 4069730/(16384*10)]
__cycles_per_byte_one_copy = [4354801/(512*10), 4025547/(1024*10), 3490821/(4096*10), 3539438/(8192*10), 3856657/(16384*10)]
__cycles_per_byte_zero_copy = [117116234410/(512*2034178), 117962100206/(1024*2048706), 118013048490/(4096*1916293), 117247576479/(8192*1846006), 115802871692/(16384*1649264)]

# Total CPU cycles (actual values from CSV, Thread_Count = 4)
__total_cycles_two_copy = [3656916, 3446146, 3718243, 3842315, 4069730]
__total_cycles_one_copy = [4354801, 4025547, 3490821, 3539438, 3856657]
__total_cycles_zero_copy = [117116234410, 117962100206, 118013048490, 117247576479, 115802871692]

def plot_cpu_cycles():
    fig, (__ax1, __ax2) = plt.subplots(2, 1, figsize=(12, 11), facecolor='white')
    
    for __ax in [__ax1, __ax2]:
        __ax.set_facecolor(__colors['bg'])
    
    __ax1.plot(__message_sizes, __cycles_per_byte_two_copy, 
             marker='o', linewidth=2.5, markersize=9, 
             label='Two-Copy (send/recv)', 
             color=__colors['two_copy'], markeredgecolor='white', markeredgewidth=1.5)
    
    __ax1.plot(__message_sizes, __cycles_per_byte_one_copy, 
             marker='s', linewidth=2.5, markersize=9, 
             label='One-Copy (sendmsg)', 
             color=__colors['one_copy'], markeredgecolor='white', markeredgewidth=1.5)
    
    __ax1.plot(__message_sizes, __cycles_per_byte_zero_copy, 
             marker='^', linewidth=2.5, markersize=10, 
             label='Zero-Copy (MSG_ZEROCOPY)', 
             color=__colors['zero_copy'], markeredgecolor='white', markeredgewidth=1.5)
    
    __ax1.set_xlabel('Message Size (bytes)', fontsize=12, fontweight=600, color=__colors['text'])
    __ax1.set_ylabel('CPU Cycles per Byte', fontsize=12, fontweight=600, color=__colors['text'])
    __ax1.set_title('CPU Cycles per Byte Transferred vs Message Size', 
                  fontsize=13, fontweight=700, color=__colors['text'])
    __ax1.grid(True, linestyle='--', alpha=0.4, color=__colors['grid'], linewidth=0.8)
    __ax1.set_axisbelow(True)
    __legend1 = __ax1.legend(loc='upper right', fontsize=10, framealpha=0.95,
                        edgecolor=__colors['grid'], fancybox=False)
    __legend1.get_frame().set_facecolor('white')
    __legend1.get_frame().set_linewidth(1.2)
    __ax1.set_xscale('log', base=2)
    
    __ax2.plot(__message_sizes, __total_cycles_two_copy, 
             marker='o', linewidth=2.5, markersize=9, 
             label='Two-Copy (send/recv)', 
             color=__colors['two_copy'], markeredgecolor='white', markeredgewidth=1.5)
    
    __ax2.plot(__message_sizes, __total_cycles_one_copy, 
             marker='s', linewidth=2.5, markersize=9, 
             label='One-Copy (sendmsg)', 
             color=__colors['one_copy'], markeredgecolor='white', markeredgewidth=1.5)
    
    __ax2.plot(__message_sizes, __total_cycles_zero_copy, 
             marker='^', linewidth=2.5, markersize=10, 
             label='Zero-Copy (MSG_ZEROCOPY)', 
             color=__colors['zero_copy'], markeredgecolor='white', markeredgewidth=1.5)
    
    __ax2.set_xlabel('Message Size (bytes)', fontsize=12, fontweight=600, color=__colors['text'])
    __ax2.set_ylabel('Total CPU Cycles (×10⁶)', fontsize=12, fontweight=600, color=__colors['text'])
    __ax2.set_title('Total CPU Cycles vs Message Size', fontsize=13, fontweight=700, color=__colors['text'])
    __ax2.grid(True, linestyle='--', alpha=0.4, color=__colors['grid'], linewidth=0.8)
    __ax2.set_axisbelow(True)
    __legend2 = __ax2.legend(loc='upper left', fontsize=10, framealpha=0.95,
                        edgecolor=__colors['grid'], fancybox=False)
    __legend2.get_frame().set_facecolor('white')
    __legend2.get_frame().set_linewidth(1.2)
    __ax2.set_xscale('log', base=2)
    
    for __ax in [__ax1, __ax2]:
        for __spine in __ax.spines.values():
            __spine.set_edgecolor(__colors['grid'])
            __spine.set_linewidth(1.2)
        __ax.tick_params(colors=__colors['text'], which='both', labelsize=10)
    
    __sys_config = get_system_config()
    fig.suptitle(f'CPU Efficiency Analysis | MT25085\\n{__sys_config}', 
                 fontsize=14, fontweight=700, color=__colors['text'], y=0.995)
    
    plt.tight_layout()
    
    plt.savefig('MT25085_Part_D_plot4_cpu_cycles_per_byte.png', 
                dpi=300, bbox_inches='tight', facecolor='white')
    print("[*] Plot saved: MT25085_Part_D_plot4_cpu_cycles_per_byte.png")
    
    # plt.show()  # Commented out for batch execution
    
    print("")
    print("[*] CPU Efficiency Summary -")
    print(f"--> Two-Copy Average Cycles/Byte: {np.mean(__cycles_per_byte_two_copy):.2f}")
    print(f"--> One-Copy Average Cycles/Byte: {np.mean(__cycles_per_byte_one_copy):.2f}")
    print(f"--> Zero-Copy Average Cycles/Byte: {np.mean(__cycles_per_byte_zero_copy):.2f}")
    __improvement = (np.mean(__cycles_per_byte_two_copy) - np.mean(__cycles_per_byte_zero_copy)) / np.mean(__cycles_per_byte_two_copy) * 100
    print(f"--> Efficiency Improvement (Zero-Copy vs Two-Copy): {__improvement:.1f}%")

if __name__ == "__main__":
    print("[*] MT25085 - CPU Cycles Per Byte Transferred -")
    print("--> Generating plot with experimental data...")
    plot_cpu_cycles()
    print("[*] Plot generation complete -")
