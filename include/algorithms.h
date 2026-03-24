#pragma once
#include "scheduler.h"

class RMScheduler : public Scheduler {
public:
    ScheduleResult schedule(std::vector<Task> tasks, int sim_duration) override;
    std::string name() const override { return "Rate Monotonic (RM)"; }
};


class EDFScheduler : public Scheduler {
public:
    ScheduleResult schedule(std::vector<Task> tasks, int sim_duration) override;
    std::string name() const override { return "Earliest Deadline First (EDF)"; }
};

class LLFScheduler : public Scheduler {
public:
    ScheduleResult schedule(std::vector<Task> tasks, int sim_duration) override;
    std::string name() const override { return "Least Laxity First (LLF)"; }
};


class FPPScheduler : public Scheduler {
public:
    ScheduleResult schedule(std::vector<Task> tasks, int sim_duration) override;
    std::string name() const override { return "Fixed-Priority Preemptive (FPP)"; }
};


class RRScheduler : public Scheduler {
public:
    explicit RRScheduler(int quantum = 1) : quantum_(quantum) {}
    ScheduleResult schedule(std::vector<Task> tasks, int sim_duration) override;
    std::string name() const override { return "Round Robin (RR)"; }
private:
    int quantum_;
};

class FCFSScheduler : public Scheduler {
public:
    ScheduleResult schedule(std::vector<Task> tasks, int sim_duration) override;
    std::string name() const override { return "First Come First Served (FCFS)"; }
};

class SJFScheduler : public Scheduler {
public:
    ScheduleResult schedule(std::vector<Task> tasks, int sim_duration) override;
    std::string name() const override { return "Shortest Job First (SJF)"; }
};

class SRTFScheduler : public Scheduler {
public:
    ScheduleResult schedule(std::vector<Task> tasks, int sim_duration) override;
    std::string name() const override { return "Shortest Remaining Time First (SRTF)"; }
};

class HRRNScheduler : public Scheduler {
public:
    ScheduleResult schedule(std::vector<Task> tasks, int sim_duration) override;
    std::string name() const override { return "Highest Response Ratio Next (HRRN)"; }
};
