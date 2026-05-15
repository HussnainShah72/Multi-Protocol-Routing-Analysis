# 🌐 CampusNet: Multi-Protocol Network Simulation & Performance Analysis

[![OMNeT++](https://img.shields.io/badge/Simulator-OMNeT%2B%2B%206.0-blue?style=for-the-badge&logo=cplusplus)](https://omnetpp.org/)
[![INET Framework](https://img.shields.io/badge/Framework-INET%204.x-orange?style=for-the-badge)](https://inet.omnetpp.org/)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg?style=for-the-badge)](https://opensource.org/licenses/MIT)

A comprehensive simulation study of a large-scale campus network, evaluating the efficiency, convergence, and fault tolerance of **Static Routing**, **RIP**, and **OSPF** protocols under various traffic conditions.

---

## 📖 Project Overview

This project simulates a hierarchical campus network topology using **OMNeT++** and the **INET Framework**. The goal is to analyze how different routing protocols handle real-world scenarios, including high-bandwidth traffic and sudden link failures.

### Key Objectives:
*   **Custom Implementation**: Design and implement a C++ based Static Router with Longest Prefix Match (LPM).
*   **Protocol Comparison**: Benchmark **RIP (Distance-Vector)** vs. **OSPF (Link-State)**.
*   **Resilience Testing**: Observe network behavior during backbone link failures.
*   **Traffic Modeling**: Simulate realistic data flows using Constant Bit Rate (CBR) and Bursty traffic profiles.

---

## 🏗️ Network Architecture

The topology represents a modern university campus with a centralized core and distributed departments.

### 🏛️ Topology Components
-   **Core Layer**: 1 High-capacity Core Router connecting all departments and servers.
-   **Department Layer**: 4 Dedicated Routers for **SE**, **EE**, **BBA**, and **Admin**.
-   **Service Layer**: DNS and Application Servers hosted at the core.
-   **Access Layer**: 12 End-Hosts (3 per department) generating diverse traffic.

### ⚡ Link Specifications
| Link Type | Datarate | Delay | Packet Error Rate (PER) |
| :--- | :--- | :--- | :--- |
| **Backbone** | 100 Mbps | 2 ms | 0.1% |
| **Access** | 10 Mbps | 1 ms | 0% |
| **Server** | 100 Mbps | 1 ms | 0% |

---

## 🛣️ Routing Protocols

### 1. Custom Static Routing
A manual routing implementation featuring:
-   **XML-based Configuration**: Routes are defined in `ipv4config.xml`.
-   **LPM Algorithm**: Custom C++ logic to determine the best path based on the longest subnet mask.
-   **Deterministic Paths**: Zero protocol overhead, but no automatic recovery.

### 2. Routing Information Protocol (RIPv2)
-   **Algorithm**: Bellman-Ford (Distance-Vector).
-   **Metric**: Hop count.
-   **Behavior**: Periodic updates and slow convergence during link failures.

### 3. Open Shortest Path First (OSPFv2)
-   **Algorithm**: Dijkstra (Link-State).
-   **Metric**: Link cost (bandwidth-based).
-   **Behavior**: Rapid convergence and robust handling of topology changes.

---

## 📊 Simulation Scenarios

### 🚦 Traffic Profiles
-   **CBR (Constant Bit Rate)**: Steady stream of UDP packets to simulate VOIP or streaming.
-   **Bursty Traffic**: High-volume spikes to simulate large file transfers or web browsing.

### ⚠️ Fault Tolerance (Link Failure)
At **t=60s**, the backbone link between the SE Department and the Core Router is programmatically severed.
-   **Static Routing**: Packets are dropped; no recovery.
-   **RIP**: Recovers after several update cycles (slow).
-   **OSPF**: Near-instantaneous rerouting through alternative paths.

---

## 🚀 Getting Started

### Prerequisites
-   **OMNeT++ 6.0+**
-   **INET Framework 4.4+**
-   (Optional) Python 3.x (for documentation utilities)

### Installation
1.  **Clone the Repository**:
    ```bash
    git clone https://github.com/YourUsername/CampusNet.git
    cd CampusNet
    ```
2.  **Import to OMNeT++**:
    -   Open OMNeT++ IDE.
    -   File -> Import -> Existing Projects into Workspace.
    -   Select the `campus` folder.
3.  **Link INET**:
    -   Right-click `CnetCampus` -> Properties -> Project References.
    -   Check `inet`.

### Running Simulations
1.  Navigate to `simulations/omnetpp.ini`.
2.  Right-click -> **Run As -> OMNeT++ Simulation**.
3.  Choose a configuration: `Static`, `RIP`, or `OSPF`.

---

## 📂 Project Structure

```text
├── campus/
│   ├── src/
│   │   └── cnet/campus/
│   │       ├── traffic/            # Custom Traffic Generators/Sinks
│   │       ├── StaticRouter.cc     # Custom Router Logic
│   │       ├── CampusNetwork.ned   # Main Topology Definition
│   │       └── ...
│   └── simulations/
│       ├── omnetpp.ini             # Simulation Configs
│       └── ipv4config.xml          # IP & Routing Tables
├── extract_pdf_text.py              # PDF Documentation Utility
└── README.md                       # You are here!
```

---

## 👥 Contributors

-   **Member 1**: Custom Static Routing, Setup & Documentation.
-   **Member 2**: RIP Implementation & Traffic Analysis.
-   **Member 3**: OSPF Configuration & Performance Comparison.

---

## 📜 License
This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

---
<p align="center">
  <i>Developed for CS3001 Computer Networks - Spring 2026</i>
</p>
