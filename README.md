# CPU Scheduler Simulator

## Overview
This is a C-based simulator that models the behavior of standard CPU scheduling algorithms. This mini-project originated as an assignment for my Operating Systems course at Bar Ilan University. I decided to expand on the original requirements and refactor the code into a modular architecture to gain a deeper, hands-on understanding of how different CPU scheduling algorithms manage execution, handle asynchronous signals, and execute preemptive multitasking.

The simulator reads process data (arrival time, burst time, priority) from a CSV file and processes them through four distinct scheduling engines, calculating wait times and turnaround times.

## Algorithms Implemented
* **First-Come, First-Served (FCFS):** Non-preemptive, sequential execution.
* **Shortest Job First (SJF):** Non-preemptive, prioritizes shortest burst times.
* **Priority Scheduling:** Non-preemptive, strictly priority-based.
* **Round Robin (RR):** Preemptive scheduling using asynchronous POSIX signals (`SIGALRM`, `SIGSTOP`, `SIGCONT`) and a configurable time quantum.

## Build Instructions
This project uses CMake for building. To compile the code, open your terminal in the project's root directory and run the following commands:

```bash
# Create a dedicated build directory
mkdir build
cd build

# Generate the build files
cmake ..

# Compile the executable
make
```

Run the program with the following command:
```bash
./scheduler CPU-Scheduler <path_to_csv> <time_quantum>
```

Running example with the processes.csv that is in the folder:

```bash
./scheduler CPU-Scheduler ../processes.csv 2
```
```bash
══════════════════════════════════════════════
>> Scheduler Mode : FCFS
>> Engine Status  : Initialized
──────────────────────────────────────────────

0 → 3: Idle.
3 → 7: P1 Running Kernel Task A.
7 → 9: P2 Running Kernel Task B.
9 → 11: P3 Running User Interface Thread.
11 → 12: P4 Running Disk Writer I/O.
12 → 15: Idle.
15 → 18: P5 Running Network Daemon.

──────────────────────────────────────────────
>> Engine Status  : Completed
>> Summary        :
   └─ Average Waiting Time : 3.20 time units
>> End of Report
══════════════════════════════════════════════

══════════════════════════════════════════════
>> Scheduler Mode : SJF
>> Engine Status  : Initialized
──────────────────────────────────────────────

0 → 3: Idle.
3 → 5: P2 Running Kernel Task B.
5 → 6: P4 Running Disk Writer I/O.
6 → 8: P3 Running User Interface Thread.
8 → 12: P1 Running Kernel Task A.
12 → 15: Idle.
15 → 18: P5 Running Network Daemon.

──────────────────────────────────────────────
>> Engine Status  : Completed
>> Summary        :
   └─ Average Waiting Time : 1.60 time units
>> End of Report
══════════════════════════════════════════════

══════════════════════════════════════════════
>> Scheduler Mode : Priority
>> Engine Status  : Initialized
──────────────────────────────────────────────

0 → 3: Idle.
3 → 5: P2 Running Kernel Task B.
5 → 6: P4 Running Disk Writer I/O.
6 → 10: P1 Running Kernel Task A.
10 → 12: P3 Running User Interface Thread.
12 → 15: Idle.
15 → 18: P5 Running Network Daemon.

──────────────────────────────────────────────
>> Engine Status  : Completed
>> Summary        :
   └─ Average Waiting Time : 2.00 time units
>> End of Report
══════════════════════════════════════════════

══════════════════════════════════════════════
>> Scheduler Mode : Round Robin
>> Engine Status  : Initialized
──────────────────────────────────────────────

0 → 3: Idle.
3 → 5: P1 Running Kernel Task A.
5 → 7: P2 Running Kernel Task B.
7 → 9: P3 Running User Interface Thread.
9 → 10: P4 Running Disk Writer I/O.
10 → 12: P1 Running Kernel Task A.
12 → 15: Idle.
15 → 17: P5 Running Network Daemon.
17 → 18: P5 Running Network Daemon.

──────────────────────────────────────────────
>> Engine Status  : Completed
>> Summary        :
   └─ Total Turnaround Time : 18 time units
>> End of Report
══════════════════════════════════════════════
```
