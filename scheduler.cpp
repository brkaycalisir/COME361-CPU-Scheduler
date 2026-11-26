#include "scheduler.hpp"
#include <algorithm>
#include <queue>

// Ortak: id'ye gore sirala ve ortalamalari hesapla
static void finish_result(ScheduleResult& r) {
    std::sort(r.processes.begin(), r.processes.end(),
              [](const Process& a, const Process& b) { return a.id < b.id; });
    double tw = 0, tt = 0;
    for (const auto& p : r.processes) {
        tw += p.waiting_time;
        tt += p.turnaround_time;
    }
    r.avg_waiting_time = tw / r.processes.size();
    r.avg_turnaround_time = tt / r.processes.size();
}

// FCFS: ilk gelen ilk calisir
ScheduleResult run_fcfs(std::vector<Process> processes) {
    ScheduleResult r;
    r.algorithm_name = "FCFS";
    std::sort(processes.begin(), processes.end(),
              [](const Process& a, const Process& b) {
                  return a.arrival_time < b.arrival_time;
              });

    int time = 0;
    for (auto& p : processes) {
        if (time < p.arrival_time) {               // CPU bos kaldi
            r.gantt.push_back({0, time, p.arrival_time});
            time = p.arrival_time;
        }
        r.gantt.push_back({p.id, time, time + p.burst_time});
        p.waiting_time = time - p.arrival_time;
        p.turnaround_time = p.waiting_time + p.burst_time;
        p.completion_time = time + p.burst_time;
        time += p.burst_time;
    }
    r.processes = processes;
    finish_result(r);
    return r;
}

// SJF ve Priority ayni mantik: gelmis olanlar arasindan "en iyi" olani sec.
// SJF -> en kisa burst_time, Priority -> en kucuk priority sayisi
static ScheduleResult run_non_preemptive(std::vector<Process> processes, bool use_priority) {
    ScheduleResult r;
    int n = processes.size();
    std::vector<bool> done(n, false);
    int time = 0, finished = 0;

    while (finished < n) {
        int best = -1;
        for (int i = 0; i < n; i++) {
            if (done[i] || processes[i].arrival_time > time) continue;
            if (best == -1) { best = i; continue; }
            int a = use_priority ? processes[i].priority : processes[i].burst_time;
            int b = use_priority ? processes[best].priority : processes[best].burst_time;
            // esitlikte once gelen kazanir (o da esitse kucuk id)
            if (a < b || (a == b && (processes[i].arrival_time < processes[best].arrival_time ||
                (processes[i].arrival_time == processes[best].arrival_time && processes[i].id < processes[best].id)))) best = i;
        }
        if (best == -1) {                       // kimse gelmedi, CPU bos: siradaki gelise atla
            int nxt = -1;
            for (int i = 0; i < n; i++)
                if (!done[i] && (nxt == -1 || processes[i].arrival_time < nxt)) nxt = processes[i].arrival_time;
            r.gantt.push_back({0, time, nxt});
            time = nxt;
            continue;
        }

        Process& p = processes[best];
        r.gantt.push_back({p.id, time, time + p.burst_time});
        p.waiting_time = time - p.arrival_time;
        p.turnaround_time = p.waiting_time + p.burst_time;
        p.completion_time = time + p.burst_time;
        time += p.burst_time;
        done[best] = true;
        finished++;
    }
    r.processes = processes;
    finish_result(r);
    return r;
}

ScheduleResult run_sjf(std::vector<Process> processes) {
    ScheduleResult r = run_non_preemptive(processes, false);
    r.algorithm_name = "SJF";
    return r;
}

ScheduleResult run_priority(std::vector<Process> processes) {
    ScheduleResult r = run_non_preemptive(processes, true);
    r.algorithm_name = "Priority";
    return r;
}

// Round Robin: herkes en fazla 'quantum' kadar calisir, bitmediyse siranin sonuna gider
ScheduleResult run_round_robin(std::vector<Process> processes, int quantum) {
    ScheduleResult r;
    r.algorithm_name = "Round Robin (q=" + std::to_string(quantum) + ")";
    std::sort(processes.begin(), processes.end(),
              [](const Process& a, const Process& b) {
                  return a.arrival_time < b.arrival_time;
              });

    int n = processes.size();
    for (auto& p : processes) p.remaining_time = p.burst_time;

    std::queue<int> ready;   // siradaki process'lerin indeksleri
    int next = 0;            // henuz kuyruga girmemis ilk process
    int time = 0, finished = 0;

    while (finished < n) {
        while (next < n && processes[next].arrival_time <= time)
            ready.push(next++);

        if (ready.empty()) {   // kimse yok, siradaki gelene atla
            r.gantt.push_back({0, time, processes[next].arrival_time});
            time = processes[next].arrival_time;
            continue;
        }

        int i = ready.front();
        ready.pop();
        Process& p = processes[i];

        int run = std::min(quantum, p.remaining_time);
        r.gantt.push_back({p.id, time, time + run});
        time += run;
        p.remaining_time -= run;

        // Calisirken yeni gelenler, bitmeyen process'ten ONCE kuyruga girer
        while (next < n && processes[next].arrival_time <= time)
            ready.push(next++);

        if (p.remaining_time > 0) {
            ready.push(i);
        } else {
            p.completion_time = time;
            p.turnaround_time = p.completion_time - p.arrival_time;
            p.waiting_time = p.turnaround_time - p.burst_time;
            finished++;
        }
    }
    r.processes = processes;
    finish_result(r);
    return r;
}


// ---------------- KESMELI (PREEMPTIVE) ALGORITMALAR ----------------

// Gantt'a parca ekler. Ayni process arka arkaya devam ediyorsa parcalari birlestirir.
static void add_gantt(ScheduleResult& r, int pid, int start, int end) {
    if (!r.gantt.empty() && r.gantt.back().pid == pid && r.gantt.back().end == start)
        r.gantt.back().end = end;
    else
        r.gantt.push_back({pid, start, end});
}

// SRTF ve Preemptive Priority ayni mantik:
// Her 1 birim zamanda "gelmis ve bitmemis" process'ler arasindan en iyisini sec.
// Daha iyi biri gelirse calisan process KESILIR.
// SRTF -> en az kalan sure (remaining_time), Priority -> en kucuk priority sayisi
static ScheduleResult run_preemptive(std::vector<Process> processes, bool use_priority) {
    ScheduleResult r;
    int n = processes.size();
    for (auto& p : processes) p.remaining_time = p.burst_time;

    int time = 0, finished = 0;
    while (finished < n) {
        int best = -1;
        for (int i = 0; i < n; i++) {
            if (processes[i].remaining_time == 0 || processes[i].arrival_time > time) continue;
            if (best == -1) { best = i; continue; }
            int a = use_priority ? processes[i].priority : processes[i].remaining_time;
            int b = use_priority ? processes[best].priority : processes[best].remaining_time;
            // esitlikte once gelen kazanir (o da esitse kucuk id)
            if (a < b || (a == b && (processes[i].arrival_time < processes[best].arrival_time ||
                (processes[i].arrival_time == processes[best].arrival_time && processes[i].id < processes[best].id)))) best = i;
        }

        if (best == -1) {                 // kimse gelmedi, CPU bos: 1 birim IDLE
            add_gantt(r, 0, time, time + 1);
            time++;
            continue;
        }

        Process& p = processes[best];
        add_gantt(r, p.id, time, time + 1);   // 1 birim calistir
        p.remaining_time--;
        time++;

        if (p.remaining_time == 0) {          // bitti
            p.completion_time = time;
            p.turnaround_time = p.completion_time - p.arrival_time;
            p.waiting_time = p.turnaround_time - p.burst_time;
            finished++;
        }
    }
    r.processes = processes;
    finish_result(r);
    return r;
}

ScheduleResult run_srtf(std::vector<Process> processes) {
    ScheduleResult r = run_preemptive(processes, false);
    r.algorithm_name = "SJF Preemptive (SRTF)";
    return r;
}

ScheduleResult run_priority_preemptive(std::vector<Process> processes) {
    ScheduleResult r = run_preemptive(processes, true);
    r.algorithm_name = "Priority Preemptive";
    return r;
}
