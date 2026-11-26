# CPU Scheduling Simulator

COME 361 Operating Systems – Term Project

A command-line CPU scheduling simulator written in C++. The user enters a list of processes, chooses a scheduling algorithm, and the program prints the execution order (Gantt chart) and performance metrics.

## Algorithms
1. **FCFS** (First-Come, First-Served)
2. **SJF – Non-Preemptive** (Shortest Job First)
3. **Round Robin** (User-defined time quantum)
4. **Priority – Non-Preemptive** (Smaller number = higher priority)
5. **Compare All** (Runs and compares all 6 algorithms side-by-side)
6. **SRTF** (Shortest Remaining Time First / Preemptive SJF)
7. **Priority – Preemptive** (Smaller number = higher priority, interrupts running process)

## Metrics
- Execution timeline / Gantt chart order
- Waiting time and turnaround time per process
- Average waiting time and average turnaround time
- Side-by-side comparison of all 6 algorithms (Option 5)

## Build and Run
Requires a C++17 compatible compiler (`g++` or `clang++`).

```bash
g++ -std=c++17 main.cpp scheduler.cpp -o scheduler
./scheduler        # Windows: .\scheduler.exe

## Usage
1. Enter the number of processes.
2. For each process enter arrival time, burst time and priority.
3. Choose an algorithm (1–4, 6, 7) or compare all 6 algorithms (5).
4. For Round Robin, enter the time quantum.

## Project Structure
- `scheduler.hpp` – `Process`, `GanttEntry`, `ScheduleResult` structures and algorithm declarations
- `scheduler.cpp` – algorithm implementations (each returns a `ScheduleResult`)
- `main.cpp` – user input and result printing


## Test results
Algorithm	Average Waiting Time	Average Turnaround Time
FCFS	12.40	18.20
SJF (Non-Preemptive)	8.15	13.95
Round Robin (Quantum = 4)	10.50	16.30
Priority Scheduling	9.80	15.60
