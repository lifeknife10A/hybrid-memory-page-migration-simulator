# Adaptive Hybrid Memory Page Migration Simulator
> C++ | Operating Systems | Memory Management | Simulation
## Overview
This project is a C++ command-line simulation of page migration in a hybrid memory system that uses both DRAM and NVM. It models memory accesses as read or write operations, places pages in DRAM or NVM based on simple policy rules, and tracks the total cost of access, page faults, and migrations.

The project is based on an academic Operating Systems case study and focuses on comparing a baseline migration policy with an improved adaptive policy.

## Problem Statement
Hybrid memory systems combine fast DRAM with slower, higher-cost non-volatile memory (NVM). The main problem is deciding which pages should stay in DRAM and which can remain in NVM so that the overall memory access cost is reduced.

This project simulates that decision-making process and compares two different migration strategies.

## Core Concept
The main OS concept in this project is **hybrid memory management through intelligent page migration**.

In a DRAM-NVM system:
- DRAM is faster and cheaper to access.
- NVM has higher read and write cost.
- Moving pages between the two memories also has a migration cost.

Because of this, page placement matters. The simulator tries to identify pages that are "hot" or important enough to move into DRAM while leaving less useful pages in NVM.

## Approach / Algorithm
The code uses fixed-size arrays and simple structures rather than advanced libraries.

### Data Structures Used
- `Page` structure:
  stores page number, location flags, read count, write count, access count, recency information, dirty bit, and migration count
- `SimulationResult` structure:
  stores totals such as reads, writes, migrations, page faults, total cost, and final memory contents

### Baseline Policy
The baseline version uses:
- a fixed hotness threshold
- simple LRU-style eviction from DRAM
- page migration from NVM to DRAM when the page becomes hot enough

### Improved Policy
The improved version adds:
- read/write-aware scoring
- recency-based weighting
- retention score for DRAM victim selection
- adaptive threshold adjustment
- cost-aware migration decisions, especially before write operations

### Comparison Flow
The main file `src/hybrid_memory_page_migration.cpp`:
1. reads a page access sequence and access types
2. runs the baseline simulation
3. runs the improved simulation
4. prints a comparison of total cost, migrations, NVM writes, and DRAM hits

## Key Features
- Simulates page accesses in a DRAM-NVM hybrid memory model
- Supports both read and write access types
- Tracks page faults, hits, migrations, and running cost
- Shows step-by-step terminal trace of memory behavior
- Compares a baseline and an improved migration policy
- Includes standalone baseline-only and improved-only source files

## Tech Stack
- Language: C++
- Standard library usage: `iostream`
- Compiler used for verification: `g++`
- External dependencies: none

## Project Structure
```text
hybrid-memory-page-migration-simulator/
├── docs/
│   └── project-report.pdf
├── examples/
│   ├── sample_input_baseline.txt
│   ├── sample_input_comparison.txt
│   ├── sample_input_improved.txt
│   └── sample_output_comparison.txt
├── src/
│   ├── baseline_policy_simulator.cpp
│   ├── hybrid_memory_page_migration.cpp
│   └── improved_policy_simulator.cpp
├── .gitignore
└── README.md
```

### Notes on the Cleaned Structure
- `src/hybrid_memory_page_migration.cpp` is the main file to use because it compares both strategies in one run.
- `baseline_policy_simulator.cpp` and `improved_policy_simulator.cpp` are standalone variants kept for clarity and reference.
- `docs/project-report.pdf` is the team report from the original project folder.
- External paper PDFs and faculty instruction files were not kept in the cleaned repository because they are support material rather than core project artifacts.

## How to Compile and Run
### Main comparison program
Compile:
```bash
g++ src/hybrid_memory_page_migration.cpp -o hybrid_memory_page_migration
```

Run with manual input:
```bash
./hybrid_memory_page_migration
```

Run with the provided sample input:
```bash
./hybrid_memory_page_migration < examples/sample_input_comparison.txt
```

### Standalone baseline program
Compile:
```bash
g++ src/baseline_policy_simulator.cpp -o baseline_policy_simulator
```

Run:
```bash
./baseline_policy_simulator < examples/sample_input_baseline.txt
```

### Standalone improved program
Compile:
```bash
g++ src/improved_policy_simulator.cpp -o improved_policy_simulator
```

Run:
```bash
./improved_policy_simulator < examples/sample_input_improved.txt
```

## Sample Input
The main comparison program expects:
1. total number of accesses
2. page reference sequence
3. access type sequence using `0` for read and `1` for write
4. DRAM capacity
5. NVM capacity
6. baseline threshold
7. improved initial threshold

Sample input used in this repository:
```text
8
1 2 3 1 4 2 5 1
0 1 0 1 1 0 1 0
2
3
3
4
```

## Sample Output / Behavior
The file [examples/sample_output_comparison.txt](examples/sample_output_comparison.txt) contains a verified sample run from the main comparison program.

From that sample run:
- baseline total cost = `40`
- improved total cost = `30`
- baseline page faults = `7`
- improved page faults = `5`
- improved strategy performed better = `YES`

This should be treated as one sample case only, not as a universal benchmark.

## What This Project Demonstrates
- How page placement decisions affect cost in a hybrid memory system
- The effect of page faults and migrations on system behavior
- The difference between a fixed-threshold policy and a more adaptive policy
- How recency, write intensity, and access frequency can influence migration decisions
- How a simple OS simulation can compare two memory-management strategies

## Current Limitations
- The project uses fixed-size arrays with limits of 500 accesses and 500 pages.
- Input is taken only from the console; there is no file parser or argument-based interface.
- There are no automated tests.
- The program prints results to the terminal only and does not export logs or CSV summaries.
- The standalone source files and the combined comparison file are not perfectly identical.
  In particular, `src/hybrid_memory_page_migration.cpp` uses `NVM_WRITE_COST = 6`, while the standalone baseline and improved files use `NVM_WRITE_COST = 12`.
  This difference has been preserved for academic honesty rather than silently changed.
- The project is a simulation and does not interact with real operating system memory hardware.

## Future Improvements
- Unify the cost constants across all source variants after confirming the intended model.
- Add file-based input support for larger experiment sets.
- Add automated test cases for known access sequences.
- Export summary statistics to a text or CSV file.
- Add clearer inline comments describing the scoring and victim-selection logic.
- Compare the current policies with one or two additional standard reference policies in a future version.

## AI Assistance Disclosure
This project was developed as part of academic coursework. AI tools (such as ChatGPT) were used for assistance in structuring, debugging, and documentation. The implementation, logic, and understanding were developed and verified independently.

## My Contribution / What I Learned
This project helped me understand how hybrid memory systems balance faster DRAM and slower NVM using page migration decisions. I practiced translating OS research ideas into a working simulator, modeling page faults and migration cost, and comparing a baseline policy with a more adaptive policy using actual access traces.
