#include "ui_core.hpp"
#include <cstdio>
#include <sstream>

bool parse_processes(const std::string& text, std::vector<Process>& out, std::string& error) {
    out.clear();
    std::istringstream all(text);
    std::string line;
    int line_no = 0;
    while (std::getline(all, line)) {
        line_no++;
        // skip empty lines
        if (line.find_first_not_of(" \t\r\n") == std::string::npos) continue;

        std::istringstream ls(line);
        int at, bt, pr = 1;
        if (!(ls >> at >> bt)) {
            error = "Line " + std::to_string(line_no) + ": at least 2 numbers required (arrival burst [priority])";
            return false;
        }
        if (!(ls >> pr)) pr = 1;                 // priority defaults to 1
        if (at < 0) {
            error = "Line " + std::to_string(line_no) + ": arrival time cannot be negative";
            return false;
        }
        if (bt <= 0) {
            error = "Line " + std::to_string(line_no) + ": burst time must be 1 or greater";
            return false;
        }
        Process p = {(int)out.size() + 1, at, bt, pr, 0, 0, 0, 0};
        out.push_back(p);
    }
    if (out.empty()) {
        error = "Enter at least one process";
        return false;
    }
    return true;
}

std::string format_result(const ScheduleResult& r) {
    char buf[200];
    std::string s = "=== " + r.algorithm_name + " ===\r\n\r\n";
    s += "PID   Waiting   Turnaround\r\n";
    for (const auto& p : r.processes) {
        std::snprintf(buf, sizeof(buf), "P%-4d %-9d %d\r\n", p.id, p.waiting_time, p.turnaround_time);
        s += buf;
    }
    std::snprintf(buf, sizeof(buf), "\r\nAverage waiting time    : %.2f\r\nAverage turnaround time : %.2f\r\n",
                  r.avg_waiting_time, r.avg_turnaround_time);
    s += buf;

    s += "\r\nExecution order:\r\n";
    for (const auto& g : r.gantt) {
        std::string name = (g.pid == 0) ? std::string("IDLE") : "P" + std::to_string(g.pid);
        std::snprintf(buf, sizeof(buf), "  %-5s %d - %d\r\n", name.c_str(), g.start, g.end);
        s += buf;
    }
    return s;
}

std::string format_comparison(const std::vector<ScheduleResult>& results) {
    char buf[200];
    std::string s = "=== Comparison ===\r\n\r\n";
    std::snprintf(buf, sizeof(buf), "%-24s %-10s %s\r\n", "Algorithm", "Waiting", "Turnaround");
    s += buf;
    s += "-----------------------------------------------\r\n";
    for (const auto& r : results) {
        std::snprintf(buf, sizeof(buf), "%-24s %-10.2f %.2f\r\n",
                      r.algorithm_name.c_str(), r.avg_waiting_time, r.avg_turnaround_time);
        s += buf;
    }
    return s;
}
