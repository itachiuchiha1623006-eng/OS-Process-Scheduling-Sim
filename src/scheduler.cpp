#include "scheduler.h"
#include <numeric>
#include <algorithm>

void Scheduler::compute_metrics(ScheduleResult& r) {
    int busy_time = 0;
    int total_rt  = 0;
    int total_wt  = 0;
    int missed    = 0;
    int count     = 0;

    for (auto& ev : r.events) {
        if (ev.task_id != -1) busy_time += ev.duration;
    }

    for (auto& t : r.tasks) {
        if (t.finish_time != -1) {
            t.response_time = t.finish_time - t.arrival_time;
            t.waiting_time  = t.response_time - t.wcet;
            if (t.waiting_time < 0) t.waiting_time = 0;
            total_rt += t.response_time;
            total_wt += t.waiting_time;
            ++count;
        }
        if (!t.deadline_met && t.state != TaskState::READY) ++missed;
    }

    r.cpu_utilization    = r.total_time > 0
                           ? 100.0 * busy_time / r.total_time : 0.0;
    r.deadline_miss_rate = count > 0
                           ? 100.0 * missed / (missed + count - missed) : 0.0;

    int total_released = static_cast<int>(r.tasks.size());
    r.deadline_miss_rate = total_released > 0
                           ? 100.0 * missed / total_released : 0.0;
    r.avg_response_time  = count > 0 ? (double)total_rt / count : 0.0;
    r.avg_waiting_time   = count > 0 ? (double)total_wt / count : 0.0;
    
}
