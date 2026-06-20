# Global Vaccine Cold Chain Monitoring System

## Project Overview

The Global Vaccine Cold Chain Monitoring System is a DSA-based C++ application designed to monitor vaccine storage facilities and ensure vaccines remain within the safe temperature range (2°C – 8°C). The system processes sensor readings, identifies temperature violations, prioritizes facilities based on risk, retrieves vaccine batch information efficiently, optimizes redistribution routes, and checks network connectivity.

---

## Problem Statement

Vaccines are highly temperature-sensitive. If storage temperatures exceed safe limits, vaccine effectiveness can be compromised, leading to wastage and public health risks.

This project helps:

- Monitor vaccine storage conditions in real time.
- Detect temperature violations.
- Generate emergency alerts.
- Rank facilities based on risk severity.
- Locate vaccine batches quickly.
- Optimize redistribution routes during failures.
- Verify connectivity of the vaccine distribution network.

---

## Features

### 1. Sensor Data Processing (Queue)

- Processes temperature readings in FIFO order.
- Detects temperature violations.
- Generates alerts automatically.
- Implemented using Circular Queue.

**Complexity:**

- Enqueue → O(1)
- Dequeue → O(1)
- Process n readings → O(n)

---

### 2. Facility Risk Prioritization (Merge Sort)

Facilities are ranked according to a calculated risk score based on:

- Temperature deviation
- Vaccine quantity
- Exposure duration
- Importance level

**Complexity:**

- Best Case → O(n log n)
- Average Case → O(n log n)
- Worst Case → O(n log n)
- Space → O(n)

---

### 3. Vaccine Batch Retrieval (Binary Search)

Allows fast searching of vaccine batches by:

- Batch ID
- Vaccine Name

**Complexity:**

- Best Case → O(1)
- Average Case → O(log n)
- Worst Case → O(log n)

---

### 4. Route Optimization (Dijkstra's Algorithm)

Used to find the shortest route for vaccine redistribution when a facility becomes unavailable.

**Complexity:**

- O(E log V)

Where:

- V = Number of Facilities
- E = Number of Routes

---

### 5. Network Connectivity Check (BFS)

Verifies whether all facilities are connected in the distribution network.

**Complexity:**

- Time → O(V + E)
- Space → O(V)

---

## DSA Concepts Used

| Module | DSA Concept |
|----------|------------|
| Sensor Processing | Queue |
| Risk Ranking | Merge Sort |
| Batch Retrieval | Binary Search |
| Route Optimization | Dijkstra's Algorithm |
| Connectivity Analysis | BFS |
| Distribution Network | Graph |
| Data Storage | File Handling |
| Alert Management | Vector |

---

## Risk Score Formula

Risk Score =

(Temperature Deviation × 25)
+ (Vaccine Quantity ÷ 100)
+ (Exposure Duration × 10)
+ (Importance Level × 20)

Higher score indicates higher risk.

---

## Alert Severity Levels

| Severity | Condition |
|-----------|-----------|
| LOW | Deviation < 1.5°C |
| MEDIUM | 1.5°C – 3°C |
| HIGH | 3°C – 5°C |
| CRITICAL | > 5°C |

---

## File Structure

project/

├── vaccine_cold_chain.cpp

├── data/

│   ├── facilities.csv

│   ├── batches.csv

│   ├── sensors.csv

│   ├── network_nodes.csv

│   ├── network_edges.csv

│   └── alerts.csv

└── README.md

---

## How to Compile

```bash
g++ vaccine_cold_chain.cpp -o vaccine
```

## How to Run

```bash
./vaccine
```

---

## Main Menu

1. Sensor Data Processing
2. Facility Risk Prioritization
3. Vaccine Batch Retrieval
4. Route Optimization
5. Network Connectivity Check
6. Emergency Alert Dashboard
7. System Overview
8. Complete End-to-End Workflow
9. Data Management
0. Exit

---

## End-to-End Workflow

Temperature Sensors
↓
Queue Processing
↓
Temperature Violation Detection
↓
Alert Generation
↓
Risk Score Calculation
↓
Merge Sort Ranking
↓
Binary Search Batch Retrieval
↓
Dijkstra Route Optimization
↓
BFS Connectivity Check
↓
Emergency Dashboard

---

## Learning Outcomes

This project demonstrates practical implementation of:

- Arrays
- Vectors
- Queue
- Circular Queue
- Merge Sort
- Binary Search
- Graphs
- BFS
- Dijkstra's Algorithm
- File Handling
- Time Complexity Analysis
- Space Complexity Analysis

---

## Author

Ayush Kumar Singh

B.Tech Computer Science & Engineering

DSA Mini Project – Vaccine Cold Chain Monitoring System
