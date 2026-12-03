#ifndef SCHEDULER_HPP
#define SCHEDULER_HPP

#include <string>
#include <vector>

// Information about one process
struct Process {
    int id;
    int arrival_time;     // when it arrives
    int burst_time;       // total CPU time needed
    int priority;         // smaller number = higher priority
    int remaining_time;   // remaining time (used by Round Robin and preemptive Priority)
    int completion_time;  // time at which it finishes
    int waiting_time;     // time spent waiting in the queue
    int turnaround_time;  // total time from arrival to completion
};

// One block of the Gantt chart: "P<pid> ran on the CPU from start to end" (pid 0 = IDLE)
struct GanttEntry {
    int pid;
    int start;
    int end;
};

// Result of one algorithm. The UI and the comparison code use ONLY this.
struct ScheduleResult {
    std::string algorithm_name;          // example: "SJF", "Round Robin (q=2)"
    std::vector<Process> processes;      // waiting/turnaround filled in, sorted by id
    std::vector<GanttEntry> gantt;       // execution order
    double avg_waiting_time = 0;
    double avg_turnaround_time = 0;
};

// Algorithms: take a process list and return the result (they do not print anything)
ScheduleResult run_fcfs(std::vector<Process> processes);
ScheduleResult run_sjf(std::vector<Process> processes);                  // non-preemptive
ScheduleResult run_priority(std::vector<Process> processes);             // non-preemptive
ScheduleResult run_round_robin(std::vector<Process> processes, int quantum);
ScheduleResult run_priority_preemptive(std::vector<Process> processes);  // Priority preemptive

#endif
