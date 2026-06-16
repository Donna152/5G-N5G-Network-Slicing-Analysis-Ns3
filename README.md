# 5G Network Slicing & QoS Analysis Framework — ns-3

> **An advanced 5G NR simulation framework built in ns-3 that evaluates Quality of Service (QoS) slice isolation under dynamic traffic load sweeps up to 450 Mbps.**

---

## Table of Contents

1. [Project Overview](#1-project-overview)
2. [Repository Structure](#2-repository-structure)
3. [Prerequisites](#3-prerequisites)
4. [Step-by-Step Execution Guide](#4-step-by-step-execution-guide)
5. [Engineering Utility: PCAP vs. Trace Files](#5-engineering-utility-pcap-vs-trace-files)
6. [Key Results Summary](#6-key-results-summary)

---

## 1. Project Overview

This repository contains a publication-ready **5G Network Slicing Simulation Framework** developed in **ns-3 (v3.46)**, implementing a dual-slice mmWave architecture operating at **28 GHz** using the **3GPP TR 38.901 Urban Micro (UMi)** channel model.

The framework evaluates the ability of a 5G New Radio (NR) base station (gNB) to simultaneously serve two fundamentally different traffic slices under progressively increasing offered load:

| Slice | QCI Class | Traffic Type | Latency Target |
|---|---|---|---|
| **Slice 1 — URLLC** | `NGBR_LOW_LAT_EMBB` | 100-byte critical control packets | < 1 ms |
| **Slice 2 — eMBB/Voice** | `GBR_CONV_VOICE` | 1252-byte best-effort data packets | Best effort |

### Core Architecture

The simulation deploys:
- **1 gNB** with a **4×8 antenna array** operating across **two dedicated Bandwidth Parts (BWPs)**
- **2 stationary UEs** — one per slice — each served on an isolated BWP to enforce hard radio-layer separation
- A **100 Gbps remote data server** connected via a Point-to-Point backhaul link
- **FlowMonitor**, **ASCII trace**, and **PCAP capture** instrumentation running simultaneously

### Engineering Findings

The parameter sweep drives offered traffic from **~10 Mbps to ~450 Mbps** across multiple simulation runs. The key findings are:

- **System throughput saturates at ~230.74 Mbps** — revealing the absolute physical capacity ceiling of the configured gNB
- **Best-Effort (eMBB) latency spikes exponentially to ~81.24 ms** at saturation, forming a classic *knee curve* that marks the network's breaking point
- **URLLC slice latency remains locked near 0.6 ms** across the entire load range — directly validating that the dual-BWP mixed-numerology architecture successfully enforces hard QoS isolation
- The system loading curve identifies a clear **sweet spot** at the top-left of the Delay vs. Throughput profile where maximum throughput is delivered at minimum latency cost

---

## 2. Repository Structure

```
~/GitHub/5G-N5G-Network-Slicing-Analysis-Ns3/
│
├── Results/                                  # Final rendered vector PDF plots
│   ├── capacity_saturation_profile.pdf       # Plot 1: Offered vs. Carried Traffic
│   ├── network_breaking_point.pdf            # Plot 2: Offered Traffic vs. E2E Delay
│   ├── throughput_vs_delay_curve.pdf         # Plot 3: Carried Traffic vs. Delay
│   ├── qos_slicing_validation.pdf            # Plot 4: URLLC vs. eMBB Delay Profiles
│   ├── system_loading_profile.pdf            # Plot 5: Mean Delay vs. Throughput
│   ├── tracemetrics_screenshot.png           # TraceAnalyzer GUI processing log stream
│   └── wireshark_screenshot.png              # Micro-packet capture header analysis
│
├── src/                                      # All simulation source and automation scripts
│   ├── 5g-network-slicing-simulation.cc      # Main ns-3 C++ simulation file
│   ├── run_experiment.sh                     # Automated parameter sweep runner
│   ├── plot_results.sh                       # Master Gnuplot rendering script
│   ├── master_sweep.dat                      # Aggregated data matrix from all sweep runs
│   ├── simulation_data.dat                   # Per-flow raw output from a single run
│   ├── plot1_capacity_saturation.plt         # Gnuplot script — Saturation Curve
│   ├── plot2_breaking_point.plt              # Gnuplot script — Knee Curve
│   ├── plot3_throughput_vs_delay.plt         # Gnuplot script — Hook/Stress Curve
│   ├── plot4_qos_validation.plt              # Gnuplot script — QoS Slicing Proof
│   └── plot5_system_loading.plt              # Gnuplot script — System Loading Curve
│
└── traces/
    └── 5g_raw_logs.zip                       # Compressed ASCII trace and PCAP captures
```

---

## 3. Prerequisites

Ensure all of the following tools are installed and available on your system before running the framework.

| Tool | Version | Purpose |
|---|---|---|
| **OS** | Ubuntu Linux (22.04 LTS or later) | Required host environment |
| **ns-3** | v3.46 (preferred) | Discrete-event network simulation core |
| **Gnuplot** | 5.4+ with `pdfcairo` terminal | Vector PDF plot rendering engine |
| **TraceMetrics** | Latest (Java-based UI) | ASCII `.tr` trace file macro-analysis |
| **Wireshark** | 3.x or later | Deep packet inspection of `.pcap` captures |
| **Java JRE** | 8 or later | Required to launch TraceMetrics `.jar` |

### Quick Installation Check

```bash
# Verify ns-3 build system
cd ~/ns-3.46 && ./ns3 --version

# Verify Gnuplot with PDF support
gnuplot -e "set terminal pdfcairo; quit" && echo "pdfcairo OK"

# Verify Wireshark
wireshark --version

# Verify Java for TraceMetrics
java -version
```

---

## 4. Step-by-Step Execution Guide

### Step 1 — Workspace Setup

Navigate to the ns-3 scratch directory. This is the designated folder where ns-3 discovers and compiles user simulation scripts.

```bash
cd ~/ns-3.46/scratch
```

---

### Step 2 — Pipeline Placement

Copy the simulation source file and all automation scripts from the `src/` folder into the scratch directory:

```bash
cp ~/GitHub/5G-N5G-Network-Slicing-Analysis-Ns3/src/* ~/ns-3.46/scratch/
```

Your scratch directory should now contain:
- `5g-network-slicing-simulation.cc`
- `run_experiment.sh`
- `plot_results.sh`
- All five `.plt` Gnuplot scripts

---

### Step 3 — Execution Phase 1: Automated Parameter Sweep

Run the master sweep script. This script executes the ns-3 simulation **multiple times in sequence**, each time increasing the `lambdaUll` and `lambdaBe` parameters to drive offered traffic from light load to full saturation. Each run appends one data row to `master_sweep.dat`.

```bash
chmod +x run_experiment.sh
./run_experiment.sh
```

> **What happens internally:** The script calls `./ns3 run` with increasing lambda values (e.g., 1000 → 5000 → 10000 → 50000 → 100000 packets/sec). For each run, ns-3 compiles the simulation, executes the discrete-event scheduler, and writes flow statistics to `simulation_data.dat` and `master_sweep.dat`. PCAP and ASCII trace files are generated automatically on the first run.

---

### Step 4 — Execution Phase 2: Plot Rendering

Once the sweep is complete and `master_sweep.dat` is fully populated, run the master plotting script to render all five analysis graphs simultaneously:

```bash
chmod +x plot_results.sh
./plot_results.sh
```

> **Output:** Five vector-quality **PDF files** are instantly generated in the current directory and saved to the `Results/` folder:
> - `capacity_saturation_profile.pdf`
> - `network_breaking_point.pdf`
> - `throughput_vs_delay_curve.pdf`
> - `qos_slicing_validation.pdf`
> - `system_loading_profile.pdf`

You can also render any individual plot manually using Gnuplot:

```bash
gnuplot plot1_capacity_saturation.plt
gnuplot plot4_qos_validation.plt
```

---

### Step 5 — Advanced Trace Analysis with TraceMetrics

The ASCII trace file `5g_packet_level_traces.tr` (inside `traces/5g_raw_logs.zip`) logs every packet enqueue, dequeue, and drop event across all Point-to-Point interfaces throughout the simulation.

To analyze it, navigate to your TraceMetrics installation directory and launch the Java application:

```bash
java -jar tracemetrics.jar
```

Once the GUI opens:
1. Click **File → Open Trace File**
2. Navigate to and select `5g_packet_level_traces.tr`
3. TraceMetrics will parse the file and display aggregate metrics including packet delivery ratio, drop counts, hop-by-hop throughput, and timeline state transitions

---

### Step 6 — Deep Packet Inspection with Wireshark

The PCAP files (`5g_core_network_capture-*.pcap`) capture every raw packet frame exchanged over the S1 backhaul link between the gNB and the EPC core during the simulation.

Launch Wireshark from the terminal:

```bash
wireshark
```

Once open:
1. Click **File → Open**
2. Load any `.pcap` file from the `traces/` directory
3. Use display filters to isolate traffic by flow:
   - URLLC traffic: `udp.dstport == 1234`
   - Voice traffic: `udp.dstport == 1235`

---

## 5. Engineering Utility: PCAP vs. Trace Files

Both file types are generated automatically by the simulation and serve complementary but distinct purposes in a 5G performance evaluation workflow.

### Trace Files (`.tr`) — Macro-Level Performance Evaluation

ASCII trace files provide a **high-level, event-by-event log** of packet lifecycle events across the entire simulation. Each line records a timestamped action (transmit, receive, drop, enqueue) along with the node ID, interface, and packet metadata.

**Use trace files to:**
- Extract **aggregate end-to-end throughput** across the full simulation window
- Count **total packet drops** and identify which interface or buffer caused them
- Compute **hop-by-hop packet delivery ratios** across multi-node paths
- Observe **protocol state machine transitions** (RLC mode changes, bearer activations)
- Feed structured data into tools like **TraceMetrics** for automated KPI extraction

> Trace files give you the **"what happened at the network level"** view — ideal for performance benchmarking and KPI reporting.

---

### PCAP Files (`.pcap`) — Micro-Level Deep Packet Inspection (DPI)

PCAP files contain **raw binary captures of every packet frame** that passed through the monitored interfaces, including full protocol headers and payload metadata.

**Use PCAP files to:**
- Inspect the **exact structure of IP and UDP headers** for each captured frame
- Verify **precise MAC/RLC layer scheduling decisions** by analyzing inter-frame gaps
- Measure **sub-millisecond protocol handshake timing** between the gNB and EPC
- Debug **specific protocol layer interactions** such as bearer setup signaling
- Cross-validate FlowMonitor delay measurements with **Wireshark's own timing engine**

> PCAP files give you the **"what is inside each packet"** view — ideal for protocol debugging, compliance verification, and forensic-level performance analysis.

---

## 6. Key Results Summary

| Metric | Value |
|---|---|
| Peak System Throughput | ~230.74 Mbps |
| URLLC Mean Delay (at saturation) | ~0.6 ms |
| eMBB/Voice Mean Delay (at saturation) | ~81.24 ms |
| Operating Frequency | 28 GHz / 28.2 GHz (mmWave) |
| Channel Bandwidth per BWP | 50 MHz |
| gNB Antenna Configuration | 4 rows × 8 columns |
| Channel Model | 3GPP TR 38.901 UMi Street Canyon |
| Simulation Duration | 1000 ms (600 ms active traffic window) |

---

*Built with ns-3.46 · 3GPP TR 38.901 · 5G NR Mixed Numerology · Dual-BWP QoS Slicing*
