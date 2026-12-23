# Hospital Management System

### Emergency Triage Priority Engine: Real-Time Patient Queue & Bed Allocation

**Course:** Data Structures (209111)  
**Institute:** Institute of Space Technology  
**Department:** Computing  
**Section:** AI02  
**Semester:** Fall 2026  
**Instructor:** Hashim Ayub  
**Programming Language:** C++ (C++17)

## Project Overview

The Hospital Management System is designed to manage hospital patient records and emergency admissions. Its main focus is an Emergency Triage Priority Engine that prioritizes patients according to their medical severity and arrival time while supporting reversible operations through a custom LIFO undo stack.

The system supports patient registration, patient record searching, severity updates, deletion, emergency patient extraction, undo rollback, interactive CLI inspection, and automated scaling benchmarks.

## Data Structures

1. **Array + Stack** (`src/ArrayStore.h` + `src/UndoStack.h`) — Baseline unsorted dynamic array with doubling capacity and LIFO rollback
2. **Queue + Linked List** (`src/LinkedQueueStore.h` + `src/UndoStack.h`) — Five severity-level doubly linked queues with LIFO rollback
3. **Hash Table** (`src/HashStore.h` + `src/UndoStack.h`) — Separate-chaining hash table (multiplicative hashing, rehash at load factor $\le 0.75$) with LIFO rollback

## Dataset

100,000 synthetic emergency patient admission records generated reproducibly (`seed = 42`) via `data_scripts/generate_data.py` (`id`, `name`, `severity`, `arrival`, `department`, `bed`), benchmarked across `N = 10,000`, `25,000`, `50,000`, and `100,000`.

## Main Operations

- Admit / Insert Patient
- Search Patient by ID
- Update Patient Severity
- Delete Patient Record
- Extract Most Critical Patient (`popHighest` / Triage Scheduling)
- Undo Last Operation (`UndoStack`)
- Mixed Stress Workload & CSV Benchmarking
- Plot Generation (`benchmarks/plot.py`)

## Project Objective

To compare the efficiency of three distinct data structures under identical emergency triage workloads using execution time, memory instrumentation, checksum parity verification, and Big-O complexity analysis.

## Repository Structure

```text
DS_Triage_Project/
├── .gitignore
├── run_all.py
├── benchmarks/
│   ├── plot.py
│   ├── results.csv
│   └── plots/
├── data_scripts/
│   └── generate_data.py
└── src/
    ├── ArrayStore.h
    ├── Benchmark.h
    ├── HashStore.h
    ├── Hospital.h
    ├── LinkedQueueStore.h
    ├── Loader.h
    ├── Memory.h
    ├── Patient.h
    ├── PatientStore.h
    ├── UndoStack.h
    └── main.cpp
