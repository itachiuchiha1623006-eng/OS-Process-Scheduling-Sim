#pragma once
#include <string>
#include <cstdint>

enum class TaskState {
    READY,
    RUNNING,
    COMPLETED,
    PREEMPTED,
    MISSED_DEADLINE
};

struct Task {
    int      id;
    std::string name;
    int      period;       
    int      wcet;          
    int      priority;      
    int      arrival_time;  
    int      deadline;      
    int      remaining;     
    TaskState state;

    
    int      start_time     = -1;
    int      finish_time    = -1;
    int      response_time  = -1;
    bool     deadline_met   = false;
    int      waiting_time   = 0;

    Task() = default;
    Task(int id, std::string name, int period, int wcet, int priority, int arrival = 0)
        : id(id), name(std::move(name)), period(period), wcet(wcet),
          priority(priority), arrival_time(arrival),
          deadline(arrival + period), remaining(wcet),
          state(TaskState::READY) {}
};
