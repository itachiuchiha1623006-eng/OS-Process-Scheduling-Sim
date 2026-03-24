#include "utils.h"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>


static std::string esc(const std::string& s) {
    std::string r;
    for (char c : s) {
        if (c == '"' || c == '\\') r += '\\';
        r += c;
    }
    return r;
}

void export_json(const ScheduleResult& r, const std::string& path) {
    std::ofstream f(path);
    if (!f) { std::cerr << "Cannot open " << path << "\n"; return; }

    f << "{\n";
    f << "  \"algorithm\": \"" << esc(r.algorithm) << "\",\n";
    f << "  \"total_time\": " << r.total_time << ",\n";
    f << "  \"schedulable\": " << (r.schedulable ? "true" : "false") << ",\n";
    f << "  \"cpu_utilization\": " << std::fixed << std::setprecision(2)
      << r.cpu_utilization << ",\n";
    f << "  \"deadline_miss_rate\": " << r.deadline_miss_rate << ",\n";
    f << "  \"avg_response_time\": " << r.avg_response_time << ",\n";
    f << "  \"avg_waiting_time\": " << r.avg_waiting_time << ",\n";


    f << "  \"events\": [\n";
    for (int i = 0; i < (int)r.events.size(); ++i) {
        const auto& ev = r.events[i];
        f << "    {\"time\":" << ev.time
          << ",\"duration\":" << ev.duration
          << ",\"task_id\":" << ev.task_id
          << ",\"task_name\":\"" << esc(ev.task_name) << "\""
          << ",\"deadline_missed\":" << (ev.deadline_missed ? "true" : "false")
          << "}";
        if (i + 1 < (int)r.events.size()) f << ",";
        f << "\n";
    }
    f << "  ],\n";

    
    f << "  \"tasks\": [\n";
    for (int i = 0; i < (int)r.tasks.size(); ++i) {
        const auto& t = r.tasks[i];
        f << "    {\"id\":" << t.id
          << ",\"name\":\"" << esc(t.name) << "\""
          << ",\"period\":" << t.period
          << ",\"wcet\":" << t.wcet
          << ",\"priority\":" << t.priority
          << ",\"arrival_time\":" << t.arrival_time
          << ",\"deadline\":" << t.deadline
          << ",\"start_time\":" << t.start_time
          << ",\"finish_time\":" << t.finish_time
          << ",\"response_time\":" << t.response_time
          << ",\"waiting_time\":" << t.waiting_time
          << ",\"deadline_met\":" << (t.deadline_met ? "true" : "false")
          << "}";
        if (i + 1 < (int)r.tasks.size()) f << ",";
        f << "\n";
    }
    f << "  ]\n}\n";

    std::cout << "[export] " << path << "\n";
}


void export_csv_row(const ScheduleResult& r,
                    const std::string& path, bool header) {
    std::ofstream f(path, header ? std::ios::out : std::ios::app);
    if (!f) return;
    if (header)
        f << "Algorithm,Schedulable,CPU_Utilization(%),DeadlineMissRate(%),"
             "AvgResponseTime(ms),AvgWaitingTime(ms)\n";
    f << "\"" << r.algorithm << "\","
      << (r.schedulable ? "Yes" : "No") << ","
      << std::fixed << std::setprecision(2)
      << r.cpu_utilization << ","
      << r.deadline_miss_rate << ","
      << r.avg_response_time << ","
      << r.avg_waiting_time << "\n";
}


void print_summary(const ScheduleResult& r) {
    std::cout << "\n════════════════════════════════════════\n";
    std::cout << "  " << r.algorithm << "\n";
    std::cout << "════════════════════════════════════════\n";
    std::cout << "  Schedulable        : " << (r.schedulable ? "YES" : "NO") << "\n";
    std::cout << "  CPU Utilization    : " << std::fixed << std::setprecision(2)
              << r.cpu_utilization << "%\n";
    std::cout << "  Deadline Miss Rate : " << r.deadline_miss_rate << "%\n";
    std::cout << "  Avg Response Time  : " << r.avg_response_time << " ms\n";
    std::cout << "  Avg Waiting Time   : " << r.avg_waiting_time  << " ms\n";
    std::cout << "  Simulation Length  : " << r.total_time << " ms\n";

   
    std::cout << "\n  Job Results (first 15):\n";
    std::cout << "  " << std::setw(5) << "ID"
              << std::setw(10) << "Name"
              << std::setw(8)  << "Arrive"
              << std::setw(8)  << "Finish"
              << std::setw(8)  << "RT(ms)"
              << std::setw(8)  << "Met?\n";
    int shown = 0;
    for (const auto& t : r.tasks) {
        if (shown++ >= 15) break;
        std::cout << "  " << std::setw(5) << t.id
                  << std::setw(10) << t.name
                  << std::setw(8)  << t.arrival_time
                  << std::setw(8)  << t.finish_time
                  << std::setw(8)  << t.response_time
                  << std::setw(8)  << (t.deadline_met ? "YES" : "NO") << "\n";
    }
    std::cout << "\n";
}
