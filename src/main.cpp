#include <iostream>
#include <fstream>
#include <vector>
#include <memory>
#include <cstdlib>
#include <filesystem>
#include <iomanip>
#include "task.h"
#include "algorithms.h"
#include "utils.h"

int main(int argc, char* argv[]) {
    int sim_duration = (argc > 1) ? std::atoi(argv[1]) : 100;

    std::cout << "╔══════════════════════════════════════════╗\n"
              << "║  Real-Time Task Scheduling Simulator     ║\n"
              << "║  Simulation Duration: " << sim_duration << " ms"
              << std::string(21 - std::to_string(sim_duration).size(), ' ')
              << "║\n"
              << "╚══════════════════════════════════════════╝\n\n";

   
    std::vector<Task> tasks = {
        Task(0, "T1", 20,  3,  1, 0),   
        Task(1, "T2", 50,  10, 2, 0),  
        Task(2, "T3", 100, 25, 3, 0),  
        Task(3, "T4", 40,  8,  4, 5),  
        Task(4, "T5", 80,  15, 5, 0),   
    };

    // Print task set
    std::cout << "Task Set:\n";
    std::cout << std::setw(4) << "ID"
              << std::setw(8) << "Name"
              << std::setw(10) << "Period"
              << std::setw(8)  << "WCET"
              << std::setw(10) << "Priority"
              << std::setw(10) << "Arrival\n";
    for (auto& t : tasks)
        std::cout << std::setw(4) << t.id
                  << std::setw(8) << t.name
                  << std::setw(10) << t.period
                  << std::setw(8)  << t.wcet
                  << std::setw(10) << t.priority
                  << std::setw(10) << t.arrival_time << "\n";

    double U = 0.0;
    for (auto& t : tasks) U += (double)t.wcet / t.period;
    std::cout << "\nTotal CPU Utilization (U) = "
              << std::fixed << std::setprecision(4) << U << "\n\n";

    
    std::vector<std::unique_ptr<Scheduler>> schedulers;
    schedulers.push_back(std::make_unique<RMScheduler>());
    schedulers.push_back(std::make_unique<EDFScheduler>());
    schedulers.push_back(std::make_unique<LLFScheduler>());
    schedulers.push_back(std::make_unique<FPPScheduler>());
    schedulers.push_back(std::make_unique<RRScheduler>(2));  
    schedulers.push_back(std::make_unique<FCFSScheduler>());
    schedulers.push_back(std::make_unique<SJFScheduler>());
    schedulers.push_back(std::make_unique<SRTFScheduler>());
    schedulers.push_back(std::make_unique<HRRNScheduler>());

 
    namespace fs = std::filesystem;
    std::string out_dir = "data";
    if (const char* env_dir = std::getenv("RTS_DATA_DIR"); env_dir && *env_dir) {
        out_dir = env_dir;
    } else if (fs::exists("data") && fs::is_directory("data")) {
        out_dir = "data";
    } else if (fs::exists("../data") && fs::is_directory("../data")) {
        out_dir = "../data";
    }
    std::error_code ec;
    fs::create_directories(out_dir, ec);
    if (ec) {
        std::cerr << "[WARN] Could not create output dir: " << out_dir << "\n";
    }

    std::vector<std::string> json_paths;
    bool first = true;
    for (auto& sched : schedulers) {
        auto result = sched->schedule(tasks, sim_duration);
        print_summary(result);

        
        std::string safe_name;
        for (char c : sched->name()) {
            if (std::isalnum((unsigned char)c))
                safe_name += (char)std::tolower((unsigned char)c);
            else if (!safe_name.empty() && safe_name.back() != '_')
                safe_name += '_';
        }
        while (!safe_name.empty() && safe_name.back() == '_')
            safe_name.pop_back();

        std::string json_path = out_dir + "/" + safe_name + ".json";
        export_json(result, json_path);
        json_paths.push_back(json_path);

    
        export_csv_row(result, out_dir + "/comparison.csv", first);
        first = false;
    }

    // Write a simple manifest for the HTML dashboard.
    {
        std::ofstream mf(out_dir + "/manifest.json");
        if (mf) {
            mf << "{\n  \"results\": [\n";
            for (size_t i = 0; i < json_paths.size(); ++i) {
                mf << "    \"" << json_paths[i].substr(out_dir.size() + 1) << "\"";
                if (i + 1 < json_paths.size()) mf << ",";
                mf << "\n";
            }
            mf << "  ]\n}\n";
        } else {
            std::cerr << "[WARN] Could not write manifest.json\n";
        }
    }

    std::cout << "\n[Done] Results written to data/\n"
              << "       Run  python/visualize.py  to see charts.\n\n";
    return 0;
}
