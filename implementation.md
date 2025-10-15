CS342 Assignment 3 - Complete Implementation Guide
Problems 1, 3, and 4

📋 Table of Contents

Prerequisites
Installation
Problem 1: Reliable Data Transfer (ABP & GBN)
Problem 3: HTTP Web Proxy Server
Problem 4: Distance Vector Routing
Generating Graphs
Report Guidelines


Prerequisites
System Requirements

Operating System: Linux (Ubuntu 20.04+ recommended) or macOS
Compiler: g++ with C++11 support
Python: Python 3.6+ (for graph generation)
Disk Space: ~2 GB for NS-3 installation

Required Tools
bash# Ubuntu/Debian
sudo apt update
sudo apt install g++ python3 python3-pip git wget tar

# Install Python libraries
pip3 install matplotlib numpy pandas

Installation
Step 1: Install NS-3
bash# Navigate to home directory
cd ~

# Download NS-3 (version 3.36)
wget https://www.nsnam.org/releases/ns-allinone-3.36.tar.bz2

# Extract
tar xjf ns-allinone-3.36.tar.bz2

# Navigate to NS-3 directory
cd ns-allinone-3.36/ns-3.36/

# Configure NS-3
./waf configure --enable-examples --enable-tests

# Build NS-3 (this may take 10-15 minutes)
./waf build
Step 2: Copy Source Files
bash# Assuming your files are in ~/assignment3/

# Copy NS-3 simulation files to scratch directory
cp ~/assignment3/abp.cc ~/ns-allinone-3.36/ns-3.36/scratch/
cp ~/assignment3/gbn.cc ~/ns-allinone-3.36/ns-3.36/scratch/
cp ~/assignment3/http-proxy.cc ~/ns-allinone-3.36/ns-3.36/scratch/

# Copy standalone C++ file
cp ~/assignment3/distance-vector.cpp ~/assignment3/

Problem 1: Reliable Data Transfer
Part A: Alternating Bit Protocol (ABP)
Basic Compilation and Execution
bashcd ~/ns-allinone-3.36/ns-3.36/

# Compile and run with default parameters
./waf --run scratch/abp
Running Experiments with Different Error Rates
bash# Create results directory
mkdir -p ~/assignment3/results

# Error Rate: 5%
./waf --run "scratch/abp --errorRate=0.05 --outputFile=../../../assignment3/results/abp_error_005.csv"

# Error Rate: 10%
./waf --run "scratch/abp --errorRate=0.1 --outputFile=../../../assignment3/results/abp_error_01.csv"

# Error Rate: 15%
./waf --run "scratch/abp --errorRate=0.15 --outputFile=../../../assignment3/results/abp_error_015.csv"

# Error Rate: 20%
./waf --run "scratch/abp --errorRate=0.2 --outputFile=../../../assignment3/results/abp_error_02.csv"
Testing with Different Parameters
bash# Different packet sizes
./waf --run "scratch/abp --errorRate=0.1 --packetSize=512 --nPackets=200"

# More packets
./waf --run "scratch/abp --errorRate=0.1 --packetSize=1024 --nPackets=500"
Expected Output
=== ABP Performance Statistics ===
Error Rate: 0.1
Packets Sent: 100
Packets Received: 100
Retransmissions: 15
Flow 1 (10.1.1.1 -> 10.1.1.2)
  Tx Packets: 230
  Rx Packets: 215
  Throughput: 88.5 Kbps
  Mean Delay: 0.0125 s

Part B: Go-Back-N Protocol (GBN)
Basic Compilation and Execution
bashcd ~/ns-allinone-3.36/ns-3.36/

# Compile and run with default parameters
./waf --run scratch/gbn
Running Experiments with Different Window Sizes
bash# Window Size: 2
./waf --run "scratch/gbn --windowSize=2 --errorRate=0.1 --outputFile=../../../assignment3/results/gbn_window_2.csv"

# Window Size: 4 (default)
./waf --run "scratch/gbn --windowSize=4 --errorRate=0.1 --outputFile=../../../assignment3/results/gbn_window_4.csv"

# Window Size: 8
./waf --run "scratch/gbn --windowSize=8 --errorRate=0.1 --outputFile=../../../assignment3/results/gbn_window_8.csv"

# Window Size: 16
./waf --run "scratch/gbn --windowSize=16 --errorRate=0.1 --outputFile=../../../assignment3/results/gbn_window_16.csv"
Testing with Different Error Rates
bash# Low error rate
./waf --run "scratch/gbn --errorRate=0.05 --windowSize=4 --outputFile=../../../assignment3/results/gbn_error_005.csv"

# Medium error rate
./waf --run "scratch/gbn --errorRate=0.1 --windowSize=4 --outputFile=../../../assignment3/results/gbn_error_01.csv"

# High error rate
./waf --run "scratch/gbn --errorRate=0.2 --windowSize=4 --outputFile=../../../assignment3/results/gbn_error_02.csv"
Expected Output
=== GBN Performance Statistics ===
Window Size: 4
Error Rate: 0.1
Packets Received: 100
Retransmissions: 12
Total Goodput: 102400 bytes
Goodput Rate: 40.96 Kbps
Flow 1 (10.1.1.1 -> 10.1.1.2)
  Tx Packets: 224
  Rx Packets: 212
  Throughput: 86.8 Kbps

Problem 3: HTTP Web Proxy Server
Compilation and Execution
bashcd ~/ns-allinone-3.36/ns-3.36/

# Basic run with default parameters (5 clients)
./waf --run scratch/http-proxy
Running Experiments with Different Client Counts
bash# 1 Client
./waf --run "scratch/http-proxy --nClients=1 --outputFile=../../../assignment3/results/proxy_clients_1.csv"

# 5 Clients (default)
./waf --run "scratch/http-proxy --nClients=5 --outputFile=../../../assignment3/results/proxy_clients_5.csv"

# 10 Clients
./waf --run "scratch/http-proxy --nClients=10 --outputFile=../../../assignment3/results/proxy_clients_10.csv"

# 20 Clients (stress test)
./waf --run "scratch/http-proxy --nClients=20 --outputFile=../../../assignment3/results/proxy_clients_20.csv"
Expected Output
=== HTTP Proxy Performance Statistics ===
Number of Clients: 5
Total Requests: 35
Cache Hits: 10
Cache Misses: 25
Cache Hit Ratio: 28.57%

Average Throughput: 125.4 Kbps
Average Delay: 0.0523 s
Understanding the Results

Cache Hits: Requests served from cache (faster)
Cache Misses: Requests fetched from server (slower)
Cache Hit Ratio: Percentage of requests served from cache
As more clients make repeated requests, cache hit ratio increases


Problem 4: Distance Vector Routing
Compilation
bashcd ~/assignment3/

# Compile the standalone C++ program
g++ -o distance-vector distance-vector.cpp -std=c++11

# Make it executable
chmod +x distance-vector
Execution
bash# Run the interactive program
./distance-vector
Menu Options
=== MENU ===
1. Run Basic Count-to-Infinity Demonstration
2. Run No Mitigation Technique
3. Run Split Horizon Technique
4. Run Poison Reverse Technique
5. Compare All Three Techniques
6. View Summary and Analysis
7. Generate Analysis Report
8. Exit
Running All Experiments
Option 1: Interactive Mode
bash./distance-vector
# Select option 5 to compare all techniques
# Press Enter to step through each experiment
Option 2: Automated (using echo)
bash# Run all experiments automatically
echo -e "5\n\n\n\n7\n8\n" | ./distance-vector > distance_vector_output.txt
Generated Output Files
The program generates CSV files containing routing table evolution:

no_mitigation.csv - Without any mitigation
split_horizon.csv - With Split Horizon
poison_reverse.csv - With Poison Reverse
count_to_infinity_demo.csv - Simple demonstration
distance_vector_report.txt - Analysis summary

CSV Format
csvRound,Router,Destination,Cost,NextHop
0,A,A,0,A
0,A,B,1,B
0,A,C,3,C
0,A,D,9999,- 
...
Expected Console Output
### Initial Converged State ###
============================================================

Router A Routing Table:
┌────────────┬──────────┬─────────────┐
│ Destination│   Cost   │  Next Hop   │
├────────────┼──────────┼─────────────┤
│     A      │ 0        │   A         │
│     B      │ 1        │   B         │
│     C      │ 3        │   C         │
│     D      │ 2        │   B         │
└────────────┴──────────┴─────────────┘

...

### SIMULATING LINK FAILURE: B <-> D ###
============================================================

### After Failure - Round 1 ###
[Shows routing tables with updated costs]

Converged after 8 rounds post-failure.

Generating Graphs
Create Python Script for Visualization
Create generate_graphs.py:
pythonimport matplotlib.pyplot as plt
import pandas as pd
import numpy as np

plt.style.use('seaborn-v0_8')

# Problem 1: ABP - Retransmissions vs Time
def plot_abp_retransmissions():
    files = ['results/abp_error_005.csv', 'results/abp_error_01.csv', 
             'results/abp_error_015.csv', 'results/abp_error_02.csv']
    labels = ['Error Rate 0.05', 'Error Rate 0.10', 'Error Rate 0.15', 'Error Rate 0.20']
    
    plt.figure(figsize=(10, 6))
    for file, label in zip(files, labels):
        try:
            df = pd.read_csv(file)
            plt.plot(df['Time'], df['Retransmissions'], marker='o', label=label, markersize=3)
        except:
            print(f"Warning: {file} not found")
    
    plt.xlabel('Time (seconds)', fontsize=12)
    plt.ylabel('Number of Retransmissions', fontsize=12)
    plt.title('ABP: Retransmissions vs Time', fontsize=14, fontweight='bold')
    plt.legend()
    plt.grid(True, alpha=0.3)
    plt.tight_layout()
    plt.savefig('abp_retransmissions.png', dpi=300)
    print("Generated: abp_retransmissions.png")

# Problem 1: ABP - Throughput vs Time
def plot_abp_throughput():
    files = ['results/abp_error_005.csv', 'results/abp_error_01.csv', 
             'results/abp_error_015.csv', 'results/abp_error_02.csv']
    labels = ['Error Rate 0.05', 'Error Rate 0.10', 'Error Rate 0.15', 'Error Rate 0.20']
    
    plt.figure(figsize=(10, 6))
    for file, label in zip(files, labels):
        try:
            df = pd.read_csv(file)
            plt.plot(df['Time'], df['Throughput'], label=label)
        except:
            print(f"Warning: {file} not found")
    
    plt.xlabel('Time (seconds)', fontsize=12)
    plt.ylabel('Throughput (Kbps)', fontsize=12)
    plt.title('ABP: Throughput vs Time', fontsize=14, fontweight='bold')
    plt.legend()
    plt.grid(True, alpha=0.3)
    plt.tight_layout()
    plt.savefig('abp_throughput.png', dpi=300)
    print("Generated: abp_throughput.png")

# Problem 1: GBN - Window Utilization
def plot_gbn_window_utilization():
    files = ['results/gbn_window_2.csv', 'results/gbn_window_4.csv', 
             'results/gbn_window_8.csv', 'results/gbn_window_16.csv']
    labels = ['Window Size 2', 'Window Size 4', 'Window Size 8', 'Window Size 16']
    
    plt.figure(figsize=(10, 6))
    for file, label in zip(files, labels):
        try:
            df = pd.read_csv(file)
            plt.plot(df['Time'], df['WindowUtil'], label=label)
        except:
            print(f"Warning: {file} not found")
    
    plt.xlabel('Time (seconds)', fontsize=12)
    plt.ylabel('Window Utilization', fontsize=12)
    plt.title('GBN: Window Utilization vs Time', fontsize=14, fontweight='bold')
    plt.legend()
    plt.grid(True, alpha=0.3)
    plt.tight_layout()
    plt.savefig('gbn_window_utilization.png', dpi=300)
    print("Generated: gbn_window_utilization.png")

# Problem 1: GBN - Goodput
def plot_gbn_goodput():
    files = ['results/gbn_window_2.csv', 'results/gbn_window_4.csv', 
             'results/gbn_window_8.csv']
    labels = ['Window Size 2', 'Window Size 4', 'Window Size 8']
    
    plt.figure(figsize=(10, 6))
    for file, label in zip(files, labels):
        try:
            df = pd.read_csv(file)
            plt.plot(df['Time'], df['Goodput'], label=label)
        except:
            print(f"Warning: {file} not found")
    
    plt.xlabel('Time (seconds)', fontsize=12)
    plt.ylabel('Goodput (Kbps)', fontsize=12)
    plt.title('GBN: Goodput vs Time', fontsize=14, fontweight='bold')
    plt.legend()
    plt.grid(True, alpha=0.3)
    plt.tight_layout()
    plt.savefig('gbn_goodput.png', dpi=300)
    print("Generated: gbn_goodput.png")

# Problem 3: Proxy - Cache Hit Ratio
def plot_proxy_cache_ratio():
    files = ['results/proxy_clients_1.csv', 'results/proxy_clients_5.csv', 
             'results/proxy_clients_10.csv']
    
    plt.figure(figsize=(10, 6))
    for file in files:
        try:
            df = pd.read_csv(file)
            plt.plot(df['RequestNum'], df['HitRatio'], marker='o', markersize=4,
                    label=file.split('_')[-1].replace('.csv', ' clients'))
        except:
            print(f"Warning: {file} not found")
    
    plt.xlabel('Request Number', fontsize=12)
    plt.ylabel('Cache Hit Ratio (%)', fontsize=12)
    plt.title('HTTP Proxy: Cache Hit Ratio vs Requests', fontsize=14, fontweight='bold')
    plt.legend()
    plt.grid(True, alpha=0.3)
    plt.tight_layout()
    plt.savefig('proxy_cache_hit_ratio.png', dpi=300)
    print("Generated: proxy_cache_hit_ratio.png")

# Problem 3: Proxy - Response Time
def plot_proxy_response_time():
    files = ['results/proxy_clients_1.csv', 'results/proxy_clients_5.csv', 
             'results/proxy_clients_10.csv']
    
    avg_times = []
    n_clients = [1, 5, 10]
    
    for file in files:
        try:
            df = pd.read_csv(file)
            avg_times.append(df['ResponseTime'].mean())
        except:
            avg_times.append(0)
    
    plt.figure(figsize=(10, 6))
    plt.plot(n_clients, avg_times, marker='s', markersize=10, linewidth=2)
    plt.xlabel('Number of Clients', fontsize=12)
    plt.ylabel('Average Response Time (s)', fontsize=12)
    plt.title('HTTP Proxy: Response Time vs Number of Clients', fontsize=14, fontweight='bold')
    plt.grid(True, alpha=0.3)
    plt.tight_layout()
    plt.savefig('proxy_response_time.png', dpi=300)
    print("Generated: proxy_response_time.png")

# Problem 4: Distance Vector - Convergence Comparison
def plot_dv_convergence():
    techniques = ['No Mitigation', 'Split Horizon', 'Poison Reverse']
    rounds_to_converge = []
    
    files = ['no_mitigation.csv', 'split_horizon.csv', 'poison_reverse.csv']
    
    for file in files:
        try:
            df = pd.read_csv(file)
            # Count rounds after failure (round > 100)
            post_failure = df[df['Round'] > 100]
            max_round = post_failure['Round'].max() - 100 if len(post_failure) > 0 else 0
            rounds_to_converge.append(max_round)
        except:
            rounds_to_converge.append(0)
    
    plt.figure(figsize=(10, 6))
    bars = plt.bar(techniques, rounds_to_converge, color=['#e74c3c', '#3498db', '#2ecc71'], alpha=0.7)
    plt.ylabel('Rounds to Converge After Failure', fontsize=12)
    plt.title('Distance Vector: Convergence Speed Comparison', fontsize=14, fontweight='bold')
    plt.ylim(0, max(rounds_to_converge) * 1.2 if rounds_to_converge else 10)
    
    # Add value labels on bars
    for bar, val in zip(bars, rounds_to_converge):
        height = bar.get_height()
        plt.text(bar.get_x() + bar.get_width()/2., height,
                f'{int(val)}' if val < 50 else 'Did not converge',
                ha='center', va='bottom', fontsize=10)
    
    plt.grid(True, alpha=0.3, axis='y')
    plt.tight_layout()
    plt.savefig('dv_convergence_comparison.png', dpi=300)
    print("Generated: dv_convergence_comparison.png")

# Main execution
if __name__ == "__main__":
    print("=" * 60)
    print("Generating Graphs for CS342 Assignment 3")
    print("=" * 60)
    
    print("\n[Problem 1: ABP]")
    plot_abp_retransmissions()
    plot_abp_throughput()
    
    print("\n[Problem 1: GBN]")
    plot_gbn_window_utilization()
    plot_gbn_goodput()
    
    print("\n[Problem 3: HTTP Proxy]")
    plot_proxy_cache_ratio()
    plot_proxy_response_time()
    
    print("\n[Problem 4: Distance Vector]")
    plot_dv_convergence()
    
    print("\n" + "=" * 60)
    print("All graphs generated successfully!")
    print("=" * 60)
Run the Graph Generation Script
bashcd ~/assignment3/
python3 generate_graphs.py
Generated Graphs
The script will create:

abp_retransmissions.png - ABP retransmissions over time
abp_throughput.png - ABP throughput comparison
gbn_window_utilization.png - GBN window utilization
gbn_goodput.png - GBN goodput analysis
proxy_cache_hit_ratio.png - Proxy cache performance
proxy_response_time.png - Response time vs clients
dv_convergence_comparison.png - Distance vector convergence


Report Guidelines
Report Structure
Your report should include the following sections:
1. Problem 1: Reliable Data Transfer
Part A: Alternating Bit Protocol

FSM Diagram: Draw sender and receiver finite state machines

Sender states: WAIT_FOR_CALL_0, WAIT_FOR_ACK_0, WAIT_FOR_CALL_1, WAIT_FOR_ACK_1
Receiver states: WAIT_FOR_0, WAIT_FOR_1
Show transitions with conditions


Packet Format:

  +----------+----------+--------+-----------+
  | SeqNum   | AckNum   | IsAck  | Checksum  |
  | (4 bytes)| (4 bytes)| (1 byte)| (4 bytes)|
  +----------+----------+--------+-----------+

SeqNum: Alternates between 0 and 1
AckNum: Acknowledges received sequence number
IsAck: Boolean flag (0=data, 1=ack)
Checksum: Simple XOR checksum for error detection
Graphs: Include all generated graphs for ABP
Discussion:

Explain how error rate affects retransmissions
Analyze throughput degradation with increasing packet loss
Discuss timeout mechanism and its impact



Part B: Go-Back-N Protocol

FSM Diagram: Draw sender and receiver state machines

Sender: Track base, nextseqnum, window size
Receiver: Track expected sequence number


Packet Format: Same as ABP but used differently

Cumulative acknowledgments
Window management


Graphs: Include window utilization, goodput, packet loss graphs
Comparison: ABP vs GBN:

Throughput comparison
Efficiency with different window sizes
Behavior under varying error rates
Trade-offs (complexity vs performance)



2. Problem 3: HTTP Web Proxy Server
Architecture Description:

Proxy server design
Client-server communication flow
Caching mechanism

Implementation Details:

How requests are parsed
Cache storage (map structure)
Cache hit/miss logic

Graphs: Include all proxy graphs
Performance Analysis:

How caching improves performance
Effect of multiple concurrent clients
Cache hit ratio trends
Response time analysis

3. Problem 4: Distance Vector Routing
Initial Routing Tables (Before Failure):

Show converged routing tables for all routers A, B, C, D
Explain the shortest paths

Link Failure Simulation:

Document B-D link failure
Show routing table evolution round by round
Highlight when Count-to-Infinity occurs

Mitigation Techniques:

No Mitigation:

Number of rounds to convergence (or non-convergence)
Explain why Count-to-Infinity happens


Split Horizon:

How it prevents simple loops
Convergence speed improvement
Limitations


Poison Reverse:

How it breaks loops faster
Comparison with Split Horizon
Trade-offs



Analysis:

Table comparing all three techniques
Explanation of why Count-to-Infinity occurs
How each mitigation technique works


Complete Workflow Summary
Step-by-Step Execution
bash# 1. Setup
cd ~
mkdir -p assignment3/results
cd assignment3

# 2. Run Problem 1 experiments
cd ~/ns-allinone-3.36/ns-3.36/

# ABP experiments
for rate in 0.05 0.1 0.15 0.2; do
    ./waf --run "scratch/abp --errorRate=$rate --outputFile=../../../assignment3/results/abp_error_${rate//./}.csv"
done

# GBN experiments
for window in 2 4 8 16; do
    ./waf --run "scratch/gbn --windowSize=$window --outputFile=../../../assignment3/results/gbn_window_$window.csv"
done

# 3. Run Problem 3 experiments
for clients in 1 5 10 20; do
    ./waf --run "scratch/http-proxy --nClients=$clients --outputFile=../../../assignment3/results/proxy_clients_$clients.csv"
done

# 4. Run Problem 4
cd ~/assignment3/
g++ -o distance-vector distance-vector.cpp -std=c++11
echo -e "5\n\n\n\n7\n8\n" | ./distance-vector

# 5. Generate graphs
python3 generate_graphs.py

# 6. Create submission package
cd ~/assignment3/
zip -r Group_X.zip *.cc *.cpp *.py results/ *.png *.csv report.pdf

Troubleshooting
Common Issues
NS-3 Build Errors:
bash# Clean and rebuild
cd ~/ns-allinone-3.36/ns-3.36/
./waf clean
./waf configure
./waf build
Missing Python Libraries:
bashpip3 install --upgrade matplotlib pandas numpy
Compilation Errors in C++ Code:
bash# Check g++ version (should be 7+)
g++ --version

# Compile with verbose output
g++ -o distance-vector distance-vector.cpp -std=c++11 -v
NS-3 Runtime Errors:
bash# Enable logging for debugging
export NS_LOG=AlternatingBitProtocol:GoBackNProtocol:HttpProxyServer
./waf --run scratch/abp

File Checklist for Submission
Your submission ZIP should contain:
Source Code:

 abp.cc - ABP implementation
 gbn.cc - GBN implementation
 http-proxy.cc - Proxy server implementation
 distance-vector.cpp - Distance vector routing

Data Files:

 All CSV files from experiments
 Distance vector output files

Graphs (PNG format, 300 DPI):

 abp_retransmissions.png
 abp_throughput.png
 gbn_window_utilization.png
 gbn_goodput.png
 proxy_cache_hit_ratio.png
 proxy_response_time.png
 dv_convergence_comparison.png

Report:

 report.pdf containing:

FSM diagrams
Packet format explanations
All graphs with captions
Analysis and discussion
Answers to all questions



Scripts:

 generate_graphs.py - Graph generation script
 Any other helper scripts used


Tips for Success

Test Incrementally: Run small tests before full experiments
Save Outputs: Redirect console output to text files for reference
Document Assumptions: Note any implementation decisions in comments
Validate Results: Ensure graphs and numbers make logical sense
Start Early: Allow time for debugging and reruns
Backup Regularly: Keep copies of working code and results


Additional Resources

NS-3 Documentation: https://www.nsnam.org/docs/
NS-3 Tutorial: https://www.nsnam.org/docs/tutorial/html/
Flow Monitor Guide: https://www.nsnam.org/docs/models/html/flow-monitor.html
C++ Reference: https://en.cppreference.com/


Contact Information
If you encounter issues, refer to:

NS-3 official documentation
Course instructor office hours
Assignment guidelines provided in class

Good luck with your assignment!