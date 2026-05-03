# Project Description

This project is a real-time scheduling simulator and visualization suite. It models a fixed set of periodic tasks, expands them into concrete job instances, and evaluates multiple scheduling algorithms under identical conditions. The simulator generates per-tick execution timelines and per-job metrics, then exports the data for both static and interactive visual analysis.

## Purpose and scope

The goal is to make scheduling behavior observable and comparable. The project is designed to answer questions like:

- Which algorithms meet deadlines under heavy utilization?
- How do response times and waiting times differ across policies?
- How does preemption affect fairness and throughput?

It is intended for instructional use, where correctness, clarity, and visual explainability matter as much as raw performance.

## System overview

The system has three layers:

1. **C++ simulation core**
	- Generates jobs from periodic tasks.
	- Executes schedulers tick-by-tick (1 ms granularity).
	- Tracks state changes, deadline misses, and per-job timing metrics.

2. **Export layer**
	- Writes full timelines and job data to JSON per algorithm.
	- Writes a CSV summary for quick comparison.
	- Produces a manifest so web dashboards can auto-load results.

3. **Visualization layer**
	- Static dashboard image (Matplotlib) for reporting.
	- Interactive timeline viewer (Matplotlib GUI).
	- HTML dashboards for playback, comparisons, and 5-state process animation.

## Scheduling algorithms included

The simulator includes both fixed-priority and dynamic-priority schedulers:

- **Rate Monotonic (RM)**: fixed priority by shortest period.
- **Earliest Deadline First (EDF)**: dynamic priority by nearest deadline.
- **Least Laxity First (LLF)**: dynamic priority by smallest laxity.
- **Fixed-Priority Preemptive (FPP)**: user-assigned priority.
- **Round Robin (RR)**: time-sliced FIFO.
- **First Come First Served (FCFS)**: non-preemptive arrival order.
- **Shortest Job First (SJF)**: non-preemptive smallest WCET.
- **Shortest Remaining Time First (SRTF)**: preemptive smallest remaining time.
- **Highest Response Ratio Next (HRRN)**: non-preemptive response ratio.

## Simulation model

- **Task model**: Each task has a period, WCET, priority, and initial arrival time.
- **Job generation**: Tasks are expanded into job instances for the full simulation window.
- **Time base**: The simulation advances in discrete 1 ms ticks.
- **Preemption**: Preemptive policies re-evaluate job selection every tick.

## Metrics and outputs

For each algorithm, the simulator computes:

- **CPU utilization**: fraction of time spent executing real tasks.
- **Deadline miss rate**: percentage of jobs that missed their deadline.
- **Average response time**: completion time minus arrival time.
- **Average waiting time**: time spent ready but not running.

Outputs are written to:

- `data/*.json`: full timeline and per-job metrics per algorithm.
- `data/comparison.csv`: one-line summary per algorithm.
- `data/dashboard.png`: static summary chart.
- `data/manifest.json`: list of JSON files for dashboards.

## Dynamic stress features

The simulator can optionally inject variability to make the workload more realistic:

- `RTS_ARRIVAL_JITTER`: adds random arrival jitter in milliseconds.
- `RTS_WCET_OVERRUN`: adds random WCET overrun as a fraction.
- `RTS_SEED`: controls randomness for repeatable experiments.

These settings apply consistently across algorithms so comparisons remain fair.

## Visualization highlights

- **Static dashboard**: Gantt charts, metric bars, CDFs, radar charts.
- **Interactive timeline**: pan/zoom execution history and live stats.
- **5-state animation**: jobs move through NEW, READY, RUNNING, WAITING, TERMINATED with live counts and per-job metrics.

## Advanced data structures

To demonstrate more advanced structures, preemptive schedulers use a heap-based
`std::priority_queue` for selecting the next job in $O(\log n)$ time. Round
Robin uses `std::queue` for FIFO ordering, and the rest of the system relies on
`std::vector` for predictable iteration and storage.

## Typical usage

1. Build and run the simulation to generate JSON/CSV outputs.
2. Open the HTML dashboards for interactive playback and state animation.
3. Use the static dashboard for reporting or screenshots.

## Sample run walkthrough

This section shows what happens in a typical run with the default task set and
100 ms simulation time.

1. **Task creation**
	- The simulator defines periodic tasks T1..T5 with periods and WCET values.
	- Each task is a template for jobs released every period.

2. **Job expansion**
	- For each task, jobs are generated at arrival times 0, period, 2*period, ...
	- Each job receives a deadline at arrival + period.

3. **Scheduling loop (per algorithm)**
	- Time advances in 1 ms ticks.
	- At each tick, ready jobs are selected using the algorithm's rule.
	- One time unit is executed and recorded as a timeline event.
	- If a job completes, its finish time is recorded.
	- If a job passes its deadline unfinished, it is marked as missed.

4. **Metrics calculation**
	- Utilization is computed from total busy time.
	- Response time is finish - arrival.
	- Waiting time is response - WCET.
	- Miss rate is missed jobs / total released jobs.

5. **Export and visualization**
	- Each algorithm writes a JSON file containing events and per-job metrics.
	- A comparison CSV is updated with summary metrics.
	- Dashboards load these files to render timelines and charts.

## Concrete numeric example (first few ticks)

Below is an example of the first few ticks under **EDF** using the default
task set and a 100 ms simulation. This is illustrative and matches the model
used by the simulator (1 ms ticks and preemption at each tick).

Task set (period, WCET):
- T1: (20, 3)
- T2: (50, 10)
- T3: (100, 25)
- T4: (40, 8) with arrival at 5 ms
- T5: (80, 15)

At time 0, ready jobs are T1, T2, T3, T5. Deadlines are 20, 50, 100, 80.
EDF picks the smallest deadline:

- t=0..2: run T1 (3 ms total)
- t=3..12: run T2 (10 ms total)
- t=13..20: run T4 (arrives at 5, deadline 45, runs 8 ms total)

If a new job arrives with an earlier deadline, EDF preempts at the next tick
and switches to that job. The simulator records each tick as a timeline event,
so the dashboards show the same sequence visually.
