#pragma once
#include "task.h"
#include <vector>
#include <string>
#include <functional>


struct ScheduleEvent {
    int  time;     
    int  duration;  
    int  task_id;   
    std::string task_name;
    bool deadline_missed;
};


struct ScheduleResult {
    std::string algorithm;
    std::vector<ScheduleEvent> events;
    std::vector<Task>          tasks;   
    double cpu_utilization   = 0.0;
    double deadline_miss_rate = 0.0;
    double avg_response_time  = 0.0;
    double avg_waiting_time   = 0.0;
    int    total_time         = 0;
    bool   schedulable        = true;
};

class Scheduler {
public:
    virtual ~Scheduler() = default;

    /**
     * @param tasks  
     * @param sim_duration  
     */
    virtual ScheduleResult schedule(std::vector<Task> tasks,
                                    int sim_duration) = 0;
    virtual std::string name() const = 0;

protected:
    void compute_metrics(ScheduleResult& r);
};
