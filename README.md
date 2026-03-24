# Real-Time Scheduler Simulator

A C++ simulator that evaluates classic real-time scheduling algorithms on a fixed task set, exports detailed results to JSON/CSV, and provides Python visualizations (static dashboard and interactive viewer).

## What this project does

- Simulates periodic real-time tasks over a fixed time window.
- Runs multiple scheduling algorithms and compares their performance.
- Exports the full timeline and per-job metrics to JSON, plus summary metrics to CSV.
- Generates charts with Python (static dashboard) and an interactive timeline viewer.

This is useful for learning how real-time schedulers behave (deadline misses, response times, CPU utilization) and for comparing algorithms under the same workload.

## How it works (high-level flow)

1. **Define tasks** in the C++ simulator: each task has a period, WCET, priority, and arrival.
2. **Generate jobs** from each periodic task for the simulation window.
3. **Run each scheduler** (RM, EDF, LLF, FPP, RR): at each time unit, select a job, execute one unit, and record a timeline event.
4. **Compute metrics** (miss rate, response time, waiting time, utilization).
5. **Export results** to JSON and CSV.
6. **Visualize** the results using Python.

## Build and run

### C++ simulator

```bash
./build_and_run.sh
```

Or manually:

```bash
mkdir -p build
cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j
./rts_scheduler 100
```

The simulator writes output to the `data/` directory (or to `RTS_DATA_DIR` if that environment variable is set).

### Python visualizers

Install Python requirements (in a venv):

```bash
python -m venv .venv
source .venv/bin/activate
pip install -r python/requirements.txt
```

Static dashboard:

```bash
python python/visualize.py
```

Interactive viewer:

```bash
python python/interactive_viewer.py
```

## Key C++ components

### Data model

- **Task**: represents both a periodic task definition and each released job.
  - Fields include `period`, `wcet`, `priority`, `arrival_time`, `deadline`, `remaining`, and runtime stats like `finish_time`.
- **ScheduleEvent**: one time slice in the final timeline (task name, duration, deadline miss flag).
- **ScheduleResult**: algorithm name, timeline events, job list, and computed metrics.

### Scheduler base class

The base class provides:

- `schedule(tasks, sim_duration)`: virtual method implemented by each algorithm.
- `compute_metrics(result)`: shared metric calculation (utilization, miss rate, response/wait times).

### Algorithms implemented

- **Rate Monotonic (RM)**
  - Fixed priority based on shortest period first.
  - Schedulability checked using the RM utilization bound.
- **Earliest Deadline First (EDF)**
  - Dynamic priority based on nearest deadline.
  - Schedulable when total utilization <= 1.0.
- **Least Laxity First (LLF)**
  - Dynamic priority based on smallest laxity (deadline - current time - remaining).
- **Fixed-Priority Preemptive (FPP)**
  - Uses fixed priority as provided in tasks.
- **Round Robin (RR)**
  - Time-sliced execution using a fixed quantum and a ready queue.

### Export and reporting

- **JSON export**: one file per algorithm containing events and per-job metrics.
- **CSV export**: a comparison table across algorithms.
- **Console summary**: prints the main metrics and the first few jobs.

## Python visualization

### visualize.py (static dashboard)

Reads all JSON results and produces a single dashboard image that includes:

- Gantt charts per algorithm
- Metric comparison bars (utilization, miss rate, response time, wait time)
- Response-time CDF
- Radar comparison chart
- Per-task deadline miss rate

The output image is saved to `data/dashboard.png`.

### interactive_viewer.py (interactive timeline)

Opens a GUI window with:

- A zoomable/pannable Gantt timeline
- Algorithm selection (radio buttons)
- Sliders for time window
- Live stats sidebar

## Advanced data structures used

- **std::vector**: core container for tasks, jobs, and events.
- **std::queue**: ready queue for Round Robin.
- **std::unique_ptr**: polymorphic scheduler list without manual memory management.
- **std::filesystem**: output directory detection and creation.

There is no heap-based priority queue; the schedulers select the next job by scanning the job list each time unit.

## File and directory guide

- `src/main.cpp`: program entry; defines tasks, runs schedulers, exports results.
- `src/algorithms.cpp`: scheduling logic for each algorithm.
- `src/scheduler.cpp`: shared metric computation.
- `src/utils.cpp`: JSON/CSV export and console summaries.
- `include/task.h`: task/job data model.
- `include/scheduler.h`: base scheduler and result/event definitions.
- `include/algorithms.h`: scheduler class declarations.
- `include/utils.h`: export and print helpers.
- `python/visualize.py`: static dashboard generator.
- `python/interactive_viewer.py`: interactive GUI viewer.
- `data/`: output JSON/CSV and dashboard image.
- `build_and_run.sh`: one-command build + run + visualize.

## Notes for instructors

- The simulator is discrete-time with 1 ms ticks.
- Preemption is modeled by switching the active job at each tick.
- Deadline misses are tracked per job and reflected in event metadata.
- JSON output can be inspected directly for grading or extensions.
