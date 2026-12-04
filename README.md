# CPU Scheduling Simulator

COME 361 Operating Systems – Term Project

A CPU scheduling simulator written in C++. The user enters a list of processes, chooses a scheduling algorithm, and the program shows the execution order (Gantt chart) and performance metrics. It can be used from the terminal or from a simple Windows GUI.

## Algorithms
1. **FCFS** (First-Come, First-Served)
2. **SJF** (Shortest Job First, non-preemptive)
3. **Round Robin** (user-defined time quantum)
4. **Priority – Non-Preemptive** (smaller number = higher priority)
5. **Priority – Preemptive** (a newly arrived process with a higher priority interrupts the running one)
6. **Compare All** (runs all algorithms and shows their averages side by side)

## Metrics
- Execution timeline / Gantt chart (IDLE is shown when the CPU has nothing to run)
- Waiting time and turnaround time per process
- Average waiting time and average turnaround time
- Side-by-side comparison of all algorithms

## Build and Run

Requires a C++17 compiler (`g++`, `clang++` or MSVC).

### Terminal version
```bash
g++ -std=c++17 main.cpp scheduler.cpp -o scheduler
./scheduler        # Windows: .\scheduler.exe
```

### GUI version (Windows)
Open the folder in Visual Studio (CMake is used), choose **scheduler_gui.exe** as the startup item and press Ctrl+F5.
Add processes with the **Arrival / Burst / Priority** boxes and the **Add** button; they appear in the process table (select a row and press **Remove selected** to delete it, or **Clear all**). Pick an algorithm, set the quantum if needed, and press **Run**. The result and a coloured Gantt chart are shown in the window.

## Usage (terminal)
1. Enter the number of processes.
2. For each process enter arrival time, burst time and priority.
3. Choose an algorithm from the menu (1–4, 6) or compare all (5).
4. For Round Robin, enter the time quantum.

## Project Structure
- `scheduler.hpp` – `Process`, `GanttEntry`, `ScheduleResult` structures and algorithm declarations
- `scheduler.cpp` – algorithm implementations (each returns a `ScheduleResult`)
- `main.cpp` – terminal menu, user input and result printing
- `ui_core.hpp / ui_core.cpp` – input parsing and result formatting used by the GUI
- `gui.cpp` – Windows (Win32) graphical interface
- `CMakeLists.txt` – builds both `scheduler` (terminal) and `scheduler_gui` (Windows)

## Test results
Input used (arrival, burst, priority): P1 (0, 5, 2), P2 (1, 3, 1), P3 (2, 8, 3), P4 (3, 2, 2). Round Robin quantum = 2.

| Algorithm | Average Waiting Time | Average Turnaround Time |
|---|---|---|
| FCFS | 5.75 | 10.25 |
| SJF (Non-Preemptive) | 4.00 | 8.50 |
| Round Robin (q = 2) | 7.25 | 11.75 |
| Priority (Non-Preemptive) | 4.25 | 8.75 |
| Priority (Preemptive) | 4.00 | 8.50 |

Edge cases tested: a single process, the CPU being idle at the start (first process arrives at time > 0), and a quantum larger than every burst time (Round Robin behaves like FCFS).

## Team
| Name | Task |
|---|---|
| Berkay Çalışır | Scheduling algorithms (SJF, Round Robin, Priority, Priority Preemptive) |
| Eren Onur | [UI] |
| Madiyar Muratbek| [Algorithm comparison] |
