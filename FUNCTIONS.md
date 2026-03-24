# Function-by-Function Explanation

This document explains every function in the core project files under include/, src/, and python/.

## include/task.h

- Task::Task()
  - Default constructor for Task. Leaves fields at default values. Used when tasks/jobs are created and then assigned later.

- Task::Task(int id, std::string name, int period, int wcet, int priority, int arrival)
  - Creates a periodic task definition or a job template.
  - Sets identity and timing parameters.
  - Initializes `deadline` to arrival + period and `remaining` to wcet.
  - Marks the task state as READY.

## include/scheduler.h

- Scheduler::schedule(std::vector<Task> tasks, int sim_duration)
  - Pure virtual method implemented by each algorithm.
  - Runs the scheduling policy for `sim_duration` ms and returns a ScheduleResult.

- Scheduler::name() const
  - Pure virtual method returning the human-readable algorithm name.

- Scheduler::compute_metrics(ScheduleResult& r)
  - Implemented in src/scheduler.cpp.
  - Computes utilization, miss rate, and averages from event/job data.

## include/algorithms.h

Each class below implements a scheduling policy. All expose:
- schedule(...): run the simulation and return ScheduleResult.
- name(): return a display name used in JSON and output tables.

- RMScheduler
- EDFScheduler
- LLFScheduler
- FPPScheduler
- RRScheduler
- FCFSScheduler
- SJFScheduler
- SRTFScheduler
- HRRNScheduler

## include/utils.h

- export_json(const ScheduleResult& r, const std::string& path)
  - Implemented in src/utils.cpp.
  - Writes the full result (events + jobs + metrics) to JSON.

- export_csv_row(const ScheduleResult& r, const std::string& path, bool header)
  - Implemented in src/utils.cpp.
  - Appends one row of summary metrics to a CSV file. Writes header if requested.

- print_summary(const ScheduleResult& r)
  - Implemented in src/utils.cpp.
  - Prints the main metrics and a short job table to stdout.

## src/main.cpp

- main(int argc, char* argv[])
  - Program entry point.
  - Reads optional simulation duration from argv.
  - Defines the base periodic task set.
  - Constructs schedulers and runs them one by one.
  - Writes JSON/CSV outputs and a manifest for the HTML dashboard.
  - Prints completion instructions.

## src/scheduler.cpp

- Scheduler::compute_metrics(ScheduleResult& r)
  - Sums the total busy time from the event timeline to compute CPU utilization.
  - Derives response time and waiting time for each completed job.
  - Counts missed deadlines and computes miss rate.
  - Computes average response and waiting times across finished jobs.

## src/utils.cpp

- esc(const std::string& s)
  - Escapes quotes and backslashes so strings are JSON-safe.

- export_json(const ScheduleResult& r, const std::string& path)
  - Opens the output file and serializes the full result as JSON.
  - Writes:
    - top-level algorithm metrics
    - event list (timeline slices)
    - job list (per-job metrics)
  - Prints the path if successful; logs an error if the file cannot be opened.

- export_csv_row(const ScheduleResult& r, const std::string& path, bool header)
  - Writes a CSV header (if requested) then appends a single algorithm row.
  - Used to build the comparison.csv summary.

- print_summary(const ScheduleResult& r)
  - Prints a summary block with key metrics and the first 15 jobs.

## src/algorithms.cpp

- env_int(const char* name, int fallback)
  - Reads an integer environment variable, or returns `fallback` if not set.
  - Used to configure jitter and seed.

- env_double(const char* name, double fallback)
  - Reads a double environment variable, or returns `fallback` if not set.
  - Used to configure WCET overruns.

- generate_jobs(const std::vector<Task>& base, int sim_duration)
  - Expands periodic tasks into concrete jobs across the simulation window.
  - Applies optional arrival jitter and WCET overruns.
  - Initializes each job with READY state, remaining time, and per-job fields.

- RMScheduler::schedule(...)
  - Sorts tasks by period to set fixed priorities.
  - Uses the RM schedulability bound to set r.schedulable.
  - At each ms tick:
    - Marks jobs that missed deadlines.
    - Chooses the highest-priority ready job.
    - Preempts if a higher priority job arrives.
    - Emits one ScheduleEvent per tick.
  - Computes metrics and returns results.

- EDFScheduler::schedule(...)
  - Checks total utilization <= 1.0 for schedulability.
  - At each tick, selects the ready job with earliest deadline.
  - Preempts running jobs when a new earlier deadline appears.
  - Emits one ScheduleEvent per tick and computes metrics.

- LLFScheduler::schedule(...)
  - Checks total utilization <= 1.0 for schedulability.
  - Computes laxity = deadline - time - remaining for each job.
  - Chooses smallest laxity each tick, preempting if needed.
  - Marks missed deadlines and builds the event timeline.

- FPPScheduler::schedule(...)
  - Uses the pre-assigned fixed priority of each task.
  - Preemptive: picks the best priority job every tick.
  - Generates timeline events and metrics.

- RRScheduler::schedule(...)
  - Maintains a FIFO ready queue using std::queue.
  - Each job gets a fixed quantum; preempts when the quantum expires.
  - Emits one event per tick and tracks deadlines.

- FCFSScheduler::schedule(...)
  - Chooses the earliest-arriving ready job and runs it to completion.
  - Non-preemptive behavior by only choosing a new job when the current job ends.
  - Emits events and updates job completion metrics.

- SJFScheduler::schedule(...)
  - Chooses the shortest WCET job among ready jobs.
  - Non-preemptive: runs the chosen job to completion.
  - Emits events and updates job completion metrics.

- SRTFScheduler::schedule(...)
  - Preemptive version of SJF, choosing the smallest remaining time each tick.
  - Emits events and updates job completion metrics.

- HRRNScheduler::schedule(...)
  - Chooses the job with the highest response ratio:
    (waiting time + service time) / service time.
  - Non-preemptive behavior by only switching when a job completes.
  - Emits events and updates job completion metrics.

## python/visualize.py

- task_color(name: str) -> str
  - Returns a color code based on task name (T1..T5, Idle). Defaults to gray.

- load_results(data_dir: str) -> list[dict]
  - Loads all JSON results in data_dir.
  - Skips files without an "algorithm" key (e.g., manifest.json).

- algo_color(algo: str) -> str
  - Returns a consistent color for each algorithm label.

- plot_gantt(ax, result: dict, max_t: int = 100)
  - Draws a Gantt timeline of events for one algorithm.
  - Marks missed deadlines with red borders and vertical markers.

- plot_metrics(axes, results: list[dict])
  - Draws bar charts for utilization, miss rate, avg response, avg wait.

- plot_cdf(ax, results: list[dict])
  - Computes and plots response-time CDF per algorithm.

- plot_radar(ax, results: list[dict])
  - Builds a normalized radar chart comparing key metrics.

- plot_deadline_summary(ax, results: list[dict])
  - Shows per-task deadline miss rate by algorithm.

- draw_legend(ax)
  - Renders the task color legend.

- main()
  - Loads results, builds a multi-panel Matplotlib dashboard,
    saves it to data/dashboard.png, and exits.

## python/interactive_viewer.py

- task_color(name)
  - Same as visualize.py; returns a consistent task color.

- load_results()
  - Loads JSON files into a dict keyed by algorithm name.

- draw_gantt(ax, events, t_start, t_end, title)
  - Renders a zoomable Gantt strip for the selected algorithm and time window.

- draw_stats(ax, result)
  - Shows a side panel with current metrics and a small legend.

- main()
  - Loads JSON data and creates an interactive Matplotlib window.
  - Adds sliders for time window, radio buttons for algorithm selection,
    and a reset button.

## python/dashboard.html (embedded script)

The HTML page has a small JS app; the functions below are defined in the script:

- taskColor(name)
  - Returns a color for a task name.

- fmt(value, digits)
  - Formats numbers for display; returns "-" for missing values.

- buildLegend()
  - Builds the task color legend in the sidebar.

- renderMetrics(result)
  - Renders metric cards for the selected algorithm.

- renderJobs(result)
  - Renders the first 15 jobs table for the selected algorithm.

- renderComparison()
  - Renders the cross-algorithm comparison table.

- renderGantt(result)
  - Draws the timeline on a canvas based on the start/window sliders.

- updateUI()
  - Refreshes all UI sections for the currently selected algorithm.

- setupControls()
  - Initializes the algorithm dropdown and slider ranges.

- loadData()
  - Fetches data/manifest.json and then loads each JSON result.
  - Initializes the dashboard or shows an error message.

---

# Detailed C++ Walkthrough (src/)

This section expands the C++ source files with step-by-step behavior so it reads
like the inline explanation you asked for.

## src/main.cpp (detailed)

- Reads `sim_duration` from CLI or defaults to 100.
- Prints the simulation header and task table.
- Builds the base periodic task set (T1..T5).
- Computes total utilization $U = \sum (C_i / T_i)$ for display.
- Instantiates all schedulers and runs them sequentially.
- Creates/chooses the output directory (uses `RTS_DATA_DIR`, `data/`, or `../data`).
- For each scheduler:
  - Runs `schedule(...)` to obtain events and job metrics.
  - Prints a human-readable summary.
  - Writes the JSON file and CSV row.
- Writes `manifest.json` to list all JSON files for the HTML dashboard.

## src/algorithms.cpp (detailed)

- `env_int`, `env_double`
  - Pull optional runtime settings from environment variables.
  - This allows the same executable to run either deterministic or “stress” runs.

- `generate_jobs`
  - Expands each periodic task into concrete jobs for the whole simulation window.
  - Applies jitter to arrival times and WCET overruns if configured.
  - Initializes runtime fields (`remaining`, `state`, `start_time`, `finish_time`).
  - Returns a flat job list used by every scheduler.

- Common per-tick loop behavior (all schedulers)
  - Marks jobs as missed when their deadline passes and they are not completed.
  - Chooses a “best” job according to that algorithm’s rule.
  - Updates the selected job’s runtime state.
  - Emits a `ScheduleEvent` for each simulated millisecond.

- RM, EDF, LLF, FPP, RR, FCFS, SJF, SRTF, HRRN
  - Each algorithm has its own selection rule:
    - RM: shortest period (fixed priority).
    - EDF: earliest deadline.
    - LLF: smallest laxity.
    - FPP: fixed priority from task definition.
    - RR: FIFO queue with time quantum.
    - FCFS: earliest arrival, non-preemptive.
    - SJF: smallest WCET, non-preemptive.
    - SRTF: smallest remaining time, preemptive.
    - HRRN: highest response ratio, non-preemptive.
  - Each algorithm returns `ScheduleResult` and calls `compute_metrics`.

## src/scheduler.cpp (detailed)

- `compute_metrics`
  - Counts total busy time from event timeline to compute utilization.
  - For each completed job, calculates response and waiting times.
  - Counts missed deadlines to compute miss rate.
  - Computes averages for response and waiting time.

## src/utils.cpp (detailed)

- `esc`
  - Escapes quotes and backslashes for safe JSON strings.

- `export_json`
  - Writes all algorithm metadata and the full timeline/jobs to JSON.
  - This is the core artifact consumed by Python and HTML dashboards.

- `export_csv_row`
  - Appends summary metrics into `comparison.csv`.

- `print_summary`
  - Prints a compact view of metrics and first 15 jobs for quick CLI inspection.
