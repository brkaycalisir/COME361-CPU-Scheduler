#include <iostream>
#include <iomanip>
#include <string>
#include <algorithm>
#include <vector>
#include "scheduler.hpp"
// Gantt chart'i terminalde cubuk olarak cizer. Ornek: | P1 | P2 | IDLE |
void print_gantt_bar(const std::vector<GanttEntry>& gantt) {
    if (gantt.empty()) return;
    std::cout << "\nGantt Chart:\n";
    std::string bar = "|", times = std::to_string(gantt.front().start);
    for (const auto& g : gantt) {
        std::string label = (g.pid == 0 ? std::string("IDLE") : "P" + std::to_string(g.pid));
        int width = std::max((int)label.size() + 2, (g.end - g.start) * 2);
        int left = (width - (int)label.size()) / 2;
        bar += std::string(left, ' ') + label + std::string(width - left - label.size(), ' ') + "|";
        std::string end = std::to_string(g.end);
        int pad = width + 1 - (int)end.size();
        times += std::string(pad > 0 ? pad : 1, ' ') + end;
    }
    std::cout << bar << "\n" << times << "\n";
}
void print_result(const ScheduleResult& r) { // Prints the detailed performance report for a single scheduling algorithm
    std::cout << "\n=== " << r.algorithm_name << " ===\n"; // Print the header with the algorithm name
    for (const auto& g : r.gantt) // Print the Gantt chart timeline (shows execution blocks, handles IDLE time if PID is 0)
        std::cout << (g.pid == 0 ? std::string("IDLE") : "P" + std::to_string(g.pid)) << " | Start: " << g.start << " | End: " << g.end << "\n";
    std::cout << "\nPID | Waiting | Turnaround\n"; // Print per-process metrics table header
    for (const auto& p : r.processes) // Print individual waiting time and turnaround time for each process
        std::cout << " P" << p.id << " |   " << p.waiting_time << "     |    " << p.turnaround_time << "\n";
    std::cout << "Average Waiting Time    : " << r.avg_waiting_time << "\n"; // Print overall summary averages for the algorithm
    std::cout << "Average Turnaround Time : " << r.avg_turnaround_time << "\n";
    print_gantt_bar(r.gantt);
}
void print_comparison(const std::vector<ScheduleResult>& results) { // Prints a concise summary comparing all selected scheduling algorithms side-by-side
  std::cout << "\n==============================================================\n";
    std::cout << "                     ALGORITHM COMPARISON                     \n";
    std::cout << "==============================================================\n";
    
    // Set up column headers with fixed widths
    std::cout << std::left << std::setw(25) << "Algorithm" 
              << std::setw(20) << "Avg Waiting Time" 
              << std::setw(20) << "Avg Turnaround Time" << "\n";
    std::cout << "--------------------------------------------------------------\n";

    // Print each algorithm's metrics in the table rows
    for (const auto& r : results) {
        std::cout << std::left << std::setw(25) << r.algorithm_name
                  << std::setw(20) << std::fixed << std::setprecision(2) << r.avg_waiting_time
                  << std::setw(20) << std::fixed << std::setprecision(2) << r.avg_turnaround_time
                  << "\n";
    }
    std::cout << "==============================================================\n";
}
std::vector<Process> read_processes() {// Safely reads process configurations (count, arrival time, burst time, priority) from the user
    int n = 0; // Prompt until a valid, positive number of processes is entered
    while (n <= 0) { std::cout << "Process sayisi: "; if (!(std::cin >> n)) { std::cin.clear(); std::cin.ignore(1000, '\n'); n = 0; } }
    std::vector<Process> list;
    for (int i = 1; i <= n; i++) { // Loop through and gather details for each process (P1, P2, etc.)
        Process p = {i, 0, 0, 0, 0, 0, 0, 0};// Initialize process struct with default/zero values
        std::cout << "\nP" << i << " icin\n";
        std::cout << "  Arrival time (0 veya daha buyuk): "; // Read and validate Arrival Time (must be >= 0)
        while (!(std::cin >> p.arrival_time) || p.arrival_time < 0) { std::cin.clear(); std::cin.ignore(1000, '\n'); std::cout << "  Gecersiz, tekrar gir: "; }
        std::cout << "  Burst time (1 veya daha buyuk): "; // Read and validate Burst Time (must be >= 1)
        while (!(std::cin >> p.burst_time) || p.burst_time <= 0) { std::cin.clear(); std::cin.ignore(1000, '\n'); std::cout << "  Gecersiz, tekrar gir: "; }
        std::cout << "  Priority (kucuk sayi = yuksek oncelik): "; // Read and validate Priority (smaller number indicates higher priority)
        while (!(std::cin >> p.priority)) { std::cin.clear(); std::cin.ignore(1000, '\n'); std::cout << "  Gecersiz, tekrar gir: "; }
        list.push_back(p); // Add the configured process to our list
    }
    return list;
}
int read_quantum() { int q = 0; std::cout << "Quantum: "; while (!(std::cin >> q) || q <= 0) { std::cin.clear(); std::cin.ignore(1000, '\n'); std::cout << "Gecersiz, tekrar gir: "; } return q; }
int main() { //  Load the list of processes (e.g., from a file or user input)
    std::vector<Process> process_list = read_processes();
    int choice = 0; // Display the scheduling algorithm menu options to the user
    std::cout << "\n1) FCFS\n2) SJF\n3) Round Robin\n4) Priority\n5) Hepsini karsilastir\n6) SJF Preemptive (SRTF)\n7) Priority Preemptive\nSecim: ";
    std::cin >> choice; // Handle user choice using conditional statements
    if (choice == 1) print_result(run_fcfs(process_list)); // Run First-Come, First-Served (FCFS) and print its result
    else if (choice == 2) print_result(run_sjf(process_list)); // Run Shortest Job First (SJF) and print its result
    else if (choice == 3) print_result(run_round_robin(process_list, read_quantum()));// Run Round Robin: prompts for quantum via read_quantum() and prints the result
    else if (choice == 4) print_result(run_priority(process_list)); // Run Priority scheduling and print its result
    else if (choice == 5) { // Run all algorithms at once for comparison
        std::vector<ScheduleResult> results = { run_fcfs(process_list), run_sjf(process_list), run_round_robin(process_list, read_quantum()), run_priority(process_list), run_srtf(process_list), run_priority_preemptive(process_list) };
        for (const auto& r : results) print_result(r); // Print individual results for each algorithm
        print_comparison(results);
    } else if (choice == 6) print_result(run_srtf(process_list)); // SJF Preemptive (kesmeli)
    else if (choice == 7) print_result(run_priority_preemptive(process_list)); // Priority Preemptive (kesmeli)
    else std::cout << "Gecersiz secim\n"; // Print the final side-by-side comparison summary table
    return 0;
}
