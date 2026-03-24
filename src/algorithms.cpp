#include "algorithms.h"
#include <algorithm>
#include <vector>
#include <queue>
#include <limits>
#include <cmath>


static std::vector<Task> generate_jobs(const std::vector<Task>& base,
                                       int sim_duration) {
    std::vector<Task> jobs;
    int job_id = 0;
    for (const auto& t : base) {
        for (int rel = t.arrival_time; rel < sim_duration; rel += t.period) {
            Task j        = t;
            j.id          = job_id++;
            j.arrival_time = rel;
            j.deadline    = rel + t.period;
            j.remaining   = t.wcet;
            j.state       = TaskState::READY;
            j.start_time  = -1;
            j.finish_time = -1;
            jobs.push_back(j);
        }
    }
    return jobs;
}


ScheduleResult RMScheduler::schedule(std::vector<Task> base, int sim_duration) {
    ScheduleResult result;
    result.algorithm  = name();
    result.total_time = sim_duration;

   
    std::sort(base.begin(), base.end(),
              [](const Task& a, const Task& b){ return a.period < b.period; });
    for (int i = 0; i < (int)base.size(); ++i) base[i].priority = i;

  
    double U = 0.0;
    for (auto& t : base) U += (double)t.wcet / t.period;
    double bound = base.size() * (std::pow(2.0, 1.0/base.size()) - 1.0);
    result.schedulable = (U <= bound);

    auto jobs = generate_jobs(base, sim_duration);

    int  current_job = -1;
    bool running     = false;

    for (int t = 0; t < sim_duration; ++t) {
       
        for (auto& j : jobs) {
            if (j.state == TaskState::READY && j.deadline <= t && j.arrival_time <= t) {
                j.state       = TaskState::MISSED_DEADLINE;
                j.deadline_met = false;
            }
        }

        
        int best = -1;
        for (int i = 0; i < (int)jobs.size(); ++i) {
            if (jobs[i].state == TaskState::READY && jobs[i].arrival_time <= t) {
                if (best == -1 || jobs[i].priority < jobs[best].priority)
                    best = i;
            }
        }

  
        if (running && current_job != -1 && best != -1 &&
            jobs[best].priority < jobs[current_job].priority) {
            jobs[current_job].state = TaskState::PREEMPTED;
            running = false;
        }
        if (!running && best != -1 &&
            (current_job == -1 || jobs[best].priority <= jobs[current_job].priority)) {
            if (current_job == -1 || jobs[current_job].state != TaskState::RUNNING)
                current_job = best;
        }

        current_job = best;

        ScheduleEvent ev;
        ev.time     = t;
        ev.duration = 1;

        if (current_job != -1 && jobs[current_job].state != TaskState::MISSED_DEADLINE) {
            auto& j = jobs[current_job];
            if (j.start_time == -1) j.start_time = t;
            j.state = TaskState::RUNNING;
            j.remaining--;
            ev.task_id   = j.id;
            ev.task_name = j.name;
            ev.deadline_missed = false;

            if (j.remaining == 0) {
                j.state        = TaskState::COMPLETED;
                j.finish_time  = t + 1;
                j.deadline_met = (j.finish_time <= j.deadline);
                current_job    = -1;
                running        = false;
            }
        } else {
            ev.task_id         = -1;
            ev.task_name       = "Idle";
            ev.deadline_missed = false;
            current_job        = -1;
        }
        result.events.push_back(ev);
    }

    result.tasks = jobs;
    compute_metrics(result);
    return result;
}


ScheduleResult EDFScheduler::schedule(std::vector<Task> base, int sim_duration) {
    ScheduleResult result;
    result.algorithm  = name();
    result.total_time = sim_duration;

    double U = 0.0;
    for (auto& t : base) U += (double)t.wcet / t.period;
    result.schedulable = (U <= 1.0);

    auto jobs = generate_jobs(base, sim_duration);

    for (int t = 0; t < sim_duration; ++t) {
        
        for (auto& j : jobs)
            if (j.state == TaskState::READY && j.deadline <= t && j.arrival_time <= t) {
                j.state = TaskState::MISSED_DEADLINE;
                j.deadline_met = false;
            }

      
        int best = -1;
        for (int i = 0; i < (int)jobs.size(); ++i) {
            if ((jobs[i].state == TaskState::READY ||
                 jobs[i].state == TaskState::RUNNING ||
                 jobs[i].state == TaskState::PREEMPTED)
                && jobs[i].arrival_time <= t) {
                if (best == -1 || jobs[i].deadline < jobs[best].deadline)
                    best = i;
            }
        }

       
        for (int i = 0; i < (int)jobs.size(); ++i)
            if (i != best && jobs[i].state == TaskState::RUNNING)
                jobs[i].state = TaskState::PREEMPTED;

        ScheduleEvent ev;
        ev.time     = t;
        ev.duration = 1;

        if (best != -1) {
            auto& j = jobs[best];
            if (j.start_time == -1) j.start_time = t;
            j.state = TaskState::RUNNING;
            j.remaining--;
            ev.task_id   = j.id;
            ev.task_name = j.name;
            ev.deadline_missed = false;

            if (j.remaining == 0) {
                j.state       = TaskState::COMPLETED;
                j.finish_time = t + 1;
                j.deadline_met = (j.finish_time <= j.deadline);
            }
        } else {
            ev.task_id         = -1;
            ev.task_name       = "Idle";
            ev.deadline_missed = false;
        }
        result.events.push_back(ev);
    }

    result.tasks = jobs;
    compute_metrics(result);
    return result;
}


ScheduleResult LLFScheduler::schedule(std::vector<Task> base, int sim_duration) {
    ScheduleResult result;
    result.algorithm  = name();
    result.total_time = sim_duration;

    double U = 0.0;
    for (auto& t : base) U += (double)t.wcet / t.period;
    result.schedulable = (U <= 1.0);

    auto jobs = generate_jobs(base, sim_duration);

    for (int t = 0; t < sim_duration; ++t) {
        for (auto& j : jobs)
            if ((j.state == TaskState::READY || j.state == TaskState::PREEMPTED)
                && j.arrival_time <= t && j.deadline <= t) {
                j.state        = TaskState::MISSED_DEADLINE;
                j.deadline_met = false;
            }

        // LLF: laxity = deadline − t − remaining
        int best   = -1;
        int minLax = std::numeric_limits<int>::max();
        for (int i = 0; i < (int)jobs.size(); ++i) {
            auto& j = jobs[i];
            if ((j.state == TaskState::READY ||
                 j.state == TaskState::RUNNING ||
                 j.state == TaskState::PREEMPTED)
                && j.arrival_time <= t) {
                int lax = j.deadline - t - j.remaining;
                if (lax < minLax) { minLax = lax; best = i; }
            }
        }

        for (int i = 0; i < (int)jobs.size(); ++i)
            if (i != best && jobs[i].state == TaskState::RUNNING)
                jobs[i].state = TaskState::PREEMPTED;

        ScheduleEvent ev;
        ev.time     = t;
        ev.duration = 1;

        if (best != -1) {
            auto& j = jobs[best];
            if (j.start_time == -1) j.start_time = t;
            j.state = TaskState::RUNNING;
            j.remaining--;
            ev.task_id         = j.id;
            ev.task_name       = j.name;
            ev.deadline_missed = (minLax < 0);

            if (j.remaining == 0) {
                j.state        = TaskState::COMPLETED;
                j.finish_time  = t + 1;
                j.deadline_met = (j.finish_time <= j.deadline);
            }
        } else {
            ev.task_id         = -1;
            ev.task_name       = "Idle";
            ev.deadline_missed = false;
        }
        result.events.push_back(ev);
    }

    result.tasks = jobs;
    compute_metrics(result);
    return result;
}


ScheduleResult FPPScheduler::schedule(std::vector<Task> base, int sim_duration) {

    ScheduleResult result;
    result.algorithm  = name();
    result.total_time = sim_duration;
    result.schedulable = true;  

    auto jobs = generate_jobs(base, sim_duration);

    for (int t = 0; t < sim_duration; ++t) {
        for (auto& j : jobs)
            if ((j.state == TaskState::READY || j.state == TaskState::PREEMPTED)
                && j.arrival_time <= t && j.deadline <= t) {
                j.state        = TaskState::MISSED_DEADLINE;
                j.deadline_met = false;
            }

        int best = -1;
        for (int i = 0; i < (int)jobs.size(); ++i) {
            auto& j = jobs[i];
            if ((j.state == TaskState::READY ||
                 j.state == TaskState::RUNNING ||
                 j.state == TaskState::PREEMPTED)
                && j.arrival_time <= t) {
                if (best == -1 || j.priority < jobs[best].priority)
                    best = i;
            }
        }

        for (int i = 0; i < (int)jobs.size(); ++i)
            if (i != best && jobs[i].state == TaskState::RUNNING)
                jobs[i].state = TaskState::PREEMPTED;

        ScheduleEvent ev;
        ev.time     = t;
        ev.duration = 1;

        if (best != -1) {
            auto& j = jobs[best];
            if (j.start_time == -1) j.start_time = t;
            j.state = TaskState::RUNNING;
            j.remaining--;
            ev.task_id         = j.id;
            ev.task_name       = j.name;
            ev.deadline_missed = false;

            if (j.remaining == 0) {
                j.state        = TaskState::COMPLETED;
                j.finish_time  = t + 1;
                j.deadline_met = (j.finish_time <= j.deadline);
            }
        } else {
            ev.task_id         = -1;
            ev.task_name       = "Idle";
            ev.deadline_missed = false;
        }
        result.events.push_back(ev);
    }

    result.tasks = jobs;
    compute_metrics(result);
    return result;
}


ScheduleResult RRScheduler::schedule(std::vector<Task> base, int sim_duration) {
    ScheduleResult result;
    result.algorithm  = name();
    result.total_time = sim_duration;
    result.schedulable = false; 

    auto jobs = generate_jobs(base, sim_duration);
    std::queue<int> rq;  
    int q_remaining = quantum_;
    int current     = -1;

    auto enqueue_arrived = [&](int t) {
        for (int i = 0; i < (int)jobs.size(); ++i) {
            auto& j = jobs[i];
            if (j.arrival_time == t && j.state == TaskState::READY)
                rq.push(i);
        }
    };

    enqueue_arrived(0);

    for (int t = 0; t < sim_duration; ++t) {
        enqueue_arrived(t);

        
        if (current != -1 && q_remaining == 0) {
            if (jobs[current].state == TaskState::RUNNING) {
                jobs[current].state = TaskState::PREEMPTED;
                rq.push(current);
            }
            current = -1;
        }

        if (current == -1 && !rq.empty()) {
            current     = rq.front(); rq.pop();
            q_remaining = quantum_;
        }

        ScheduleEvent ev;
        ev.time     = t;
        ev.duration = 1;

        if (current != -1) {
            auto& j = jobs[current];
            if (j.start_time == -1) j.start_time = t;
            j.state = TaskState::RUNNING;
            j.remaining--;
            q_remaining--;
            ev.task_id         = j.id;
            ev.task_name       = j.name;
            ev.deadline_missed = (t + 1 > j.deadline);

            if (j.remaining == 0) {
                j.state        = TaskState::COMPLETED;
                j.finish_time  = t + 1;
                j.deadline_met = (j.finish_time <= j.deadline);
                current        = -1;
                q_remaining    = 0;
            }
        } else {
            ev.task_id         = -1;
            ev.task_name       = "Idle";
            ev.deadline_missed = false;
        }
        result.events.push_back(ev);
    }

    result.tasks = jobs;
    compute_metrics(result);
    return result;
}
