# Preemptive Process Scheduler with Binomial Heap

This project implements a CPU Scheduling simulation using a **Binomial Heap** data structure in C. It optimizes the Average Waiting Time (AWT) by analyzing different Time Quantum values.

## Key Features
* **Priority Queue via Binomial Heap:** Efficiently manages process execution order.
* **Context Switching Simulation:** Unlike standard models, this project accounts for real-world **overhead** by applying a `0.1` unit delay during process switching.
* **Dynamic Priority Algorithm:** Priorities are recalculated based on execution time and arrival time decay formulas.

## Technical Stack
* **Language:** C (Pointers, Dynamic Memory Management)
* **Concepts:** Data Structures, Operating Systems, Algorithm Analysis

## How to Run
Compile the source code:
```bash
gcc main.c -o main
./main