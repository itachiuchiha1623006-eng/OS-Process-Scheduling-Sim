#include "algorithms.h"
#include <algorithm>
#include <vector>
#include <queue>
#include <limits>
#include <cmath>
#include <random>
#include <cstdlib>


static int env_int(const char* name, int fallback) {
    if (const char* v = std::getenv(name); v && *v) {
        return std::atoi(v);
    }
    return fallback;
}

static double env_double(const char* name, double fallback) {
    if (const char* v = std::getenv(name); v && *v) {
        return std::atof(v);
    }
    return fallback;
}

static std::vector<Task> generate_jobs(const std::vector<Task>& base,
                                       int sim_duration) {
    std::vector<Task> jobs;
    int job_id = 0;
    const int jitter_ms = env_int("RTS_ARRIVAL_JITTER", 0);
    const double overrun_pct = env_double("RTS_WCET_OVERRUN", 0.0);
    const int seed = env_int("RTS_SEED", 42);
    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> jitter_dist(
        jitter_ms > 0 ? -jitter_ms : 0,
        jitter_ms > 0 ? jitter_ms : 0);
    std::uniform_real_distribution<double> overrun_dist(0.0, overrun_pct);

    for (const auto& t : base) {
        for (int rel = t.arrival_time; rel < sim_duration; rel += t.period) {
            Task j        = t;
            j.id          = job_id++;
            int arrival   = rel + (jitter_ms > 0 ? jitter_dist(rng) : 0);
            if (arrival < 0) arrival = 0;
            if (arrival >= sim_duration) continue;
            int wcet      = t.wcet;
            if (overrun_pct > 0.0) {
                int extra = static_cast<int>(std::ceil(wcet * overrun_dist(rng)));
                wcet += extra;
            }
            if (wcet < 1) wcet = 1;
            j.arrival_time = arrival;
            j.deadline    = arrival + t.period;
            j.wcet        = wcet;
            j.remaining   = wcet;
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


ScheduleResult FCFSScheduler::schedule(std::vector<Task> base, int sim_duration) {
    ScheduleResult result;
    result.algorithm  = name();
    result.total_time = sim_duration;
    result.schedulable = false;

    auto jobs = generate_jobs(base, sim_duration);
    int current = -1;

    for (int t = 0; t < sim_duration; ++t) {
        for (auto& j : jobs)
            if ((j.state == TaskState::READY || j.state == TaskState::PREEMPTED)
                && j.arrival_time <= t && j.deadline <= t) {
                j.state        = TaskState::MISSED_DEADLINE;
                j.deadline_met = false;
            }

        if (current == -1 || jobs[current].state != TaskState::RUNNING) {
            int best = -1;
            for (int i = 0; i < (int)jobs.size(); ++i) {
                if ((jobs[i].state == TaskState::READY ||
                     jobs[i].state == TaskState::PREEMPTED)
                    && jobs[i].arrival_time <= t) {
                    if (best == -1 ||
                        jobs[i].arrival_time < jobs[best].arrival_time ||
                        (jobs[i].arrival_time == jobs[best].arrival_time &&
                         jobs[i].id < jobs[best].id)) {
                        best = i;
                    }
                }
            }
            current = best;
        }

        ScheduleEvent ev{t, 1, -1, "Idle", false};
        if (current != -1 && jobs[current].state != TaskState::MISSED_DEADLINE) {
            auto& j = jobs[current];
            if (j.start_time == -1) j.start_time = t;
            j.state = TaskState::RUNNING;
            j.remaining--;
            ev.task_id   = j.id;
            ev.task_name = j.name;

            if (j.remaining == 0) {
                j.state        = TaskState::COMPLETED;
                j.finish_time  = t + 1;
                j.deadline_met = (j.finish_time <= j.deadline);
                current        = -1;
            }
        }
        result.events.push_back(ev);
    }

    result.tasks = jobs;
    compute_metrics(result);
    return result;
}


ScheduleResult SJFScheduler::schedule(std::vector<Task> base, int sim_duration) {
    ScheduleResult result;
    result.algorithm  = name();
    result.total_time = sim_duration;
    result.schedulable = false;

    auto jobs = generate_jobs(base, sim_duration);
    int current = -1;

    for (int t = 0; t < sim_duration; ++t) {
        for (auto& j : jobs)
            if ((j.state == TaskState::READY || j.state == TaskState::PREEMPTED)
                && j.arrival_time <= t && j.deadline <= t) {
                j.state        = TaskState::MISSED_DEADLINE;
                j.deadline_met = false;
            }

        if (current == -1 || jobs[current].state != TaskState::RUNNING) {
            int best = -1;
            for (int i = 0; i < (int)jobs.size(); ++i) {
                if ((jobs[i].state == TaskState::READY ||
                     jobs[i].state == TaskState::PREEMPTED)
                    && jobs[i].arrival_time <= t) {
                    if (best == -1 || jobs[i].wcet < jobs[best].wcet ||
                        (jobs[i].wcet == jobs[best].wcet &&
                         jobs[i].arrival_time < jobs[best].arrival_time)) {
                        best = i;
                    }
                }
            }
            current = best;
        }

        ScheduleEvent ev{t, 1, -1, "Idle", false};
        if (current != -1 && jobs[current].state != TaskState::MISSED_DEADLINE) {
            auto& j = jobs[current];
            if (j.start_time == -1) j.start_time = t;
            j.state = TaskState::RUNNING;
            j.remaining--;
            ev.task_id   = j.id;
            ev.task_name = j.name;

            if (j.remaining == 0) {
                j.state        = TaskState::COMPLETED;
                j.finish_time  = t + 1;
                j.deadline_met = (j.finish_time <= j.deadline);
                current        = -1;
            }
        }
        result.events.push_back(ev);
    }

    result.tasks = jobs;
    compute_metrics(result);
    return result;
}


ScheduleResult SRTFScheduler::schedule(std::vector<Task> base, int sim_duration) {
    ScheduleResult result;
    result.algorithm  = name();
    result.total_time = sim_duration;
    result.schedulable = false;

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
                if (best == -1 || j.remaining < jobs[best].remaining ||
                    (j.remaining == jobs[best].remaining &&
                     j.arrival_time < jobs[best].arrival_time)) {
                    best = i;
                }
            }
        }

        for (int i = 0; i < (int)jobs.size(); ++i)
            if (i != best && jobs[i].state == TaskState::RUNNING)
                jobs[i].state = TaskState::PREEMPTED;

        ScheduleEvent ev{t, 1, -1, "Idle", false};
        if (best != -1 && jobs[best].state != TaskState::MISSED_DEADLINE) {
            auto& j = jobs[best];
            if (j.start_time == -1) j.start_time = t;
            j.state = TaskState::RUNNING;
            j.remaining--;
            ev.task_id   = j.id;
            ev.task_name = j.name;

            if (j.remaining == 0) {
                j.state        = TaskState::COMPLETED;
                j.finish_time  = t + 1;
                j.deadline_met = (j.finish_time <= j.deadline);
            }
        }
        result.events.push_back(ev);
    }

    result.tasks = jobs;
    compute_metrics(result);
    return result;
}


ScheduleResult HRRNScheduler::schedule(std::vector<Task> base, int sim_duration) {
    ScheduleResult result;
    result.algorithm  = name();
    result.total_time = sim_duration;
    result.schedulable = false;

    auto jobs = generate_jobs(base, sim_duration);
    int current = -1;

    for (int t = 0; t < sim_duration; ++t) {
        for (auto& j : jobs)
            if ((j.state == TaskState::READY || j.state == TaskState::PREEMPTED)
                && j.arrival_time <= t && j.deadline <= t) {
                j.state        = TaskState::MISSED_DEADLINE;
                j.deadline_met = false;
            }

        if (current == -1 || jobs[current].state != TaskState::RUNNING) {
            int best = -1;
            double best_rr = -1.0;
            for (int i = 0; i < (int)jobs.size(); ++i) {
                auto& j = jobs[i];
                if ((j.state == TaskState::READY || j.state == TaskState::PREEMPTED)
                    && j.arrival_time <= t) {
                    int wait = t - j.arrival_time;
                    double rr = (wait + j.wcet) / (double)j.wcet;
                    if (best == -1 || rr > best_rr) {
                        best = i;
                        best_rr = rr;
                    }
                }
            }
            current = best;
        }

        ScheduleEvent ev{t, 1, -1, "Idle", false};
        if (current != -1 && jobs[current].state != TaskState::MISSED_DEADLINE) {
            auto& j = jobs[current];
            if (j.start_time == -1) j.start_time = t;
            j.state = TaskState::RUNNING;
            j.remaining--;
            ev.task_id   = j.id;
            ev.task_name = j.name;

            if (j.remaining == 0) {
                j.state        = TaskState::COMPLETED;
                j.finish_time  = t + 1;
                j.deadline_met = (j.finish_time <= j.deadline);
                current        = -1;
            }
        }
        result.events.push_back(ev);
    }

    result.tasks = jobs;
    compute_metrics(result);
    return result;
}
