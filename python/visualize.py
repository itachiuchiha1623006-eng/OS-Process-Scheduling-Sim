#!/usr/bin/env python3
"""
Real-Time Scheduler Visualizer
================================
Reads JSON files from ../data/ produced by the C++ scheduler
and generates a full dashboard: Gantt charts, metric comparisons,
deadline analysis, response-time CDF, and a CPU utilization radar.
"""

import json
import os
import sys
import glob
import numpy as np
import pandas as pd
import matplotlib
matplotlib.use("Agg")            # headless / no-display backend
import matplotlib.pyplot as plt
import matplotlib.patches as mpatches
from matplotlib.gridspec import GridSpec
from matplotlib.ticker import MaxNLocator

# ─── Paths ────────────────────────────────────────────────────────────────────
SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
DATA_DIR   = os.path.join(SCRIPT_DIR, "..", "data")

# ─── Color palette per task name ─────────────────────────────────────────────
TASK_COLORS = {
    "T1":   "#4CAF50",
    "T2":   "#2196F3",
    "T3":   "#FF9800",
    "T4":   "#E91E63",
    "T5":   "#9C27B0",
    "Idle": "#ECEFF1",
}

ALGO_COLORS = {
    "Rate Monotonic (RM)":          "#1565C0",
    "Earliest Deadline First (EDF)":"#2E7D32",
    "Least Laxity First (LLF)":     "#E65100",
    "Fixed-Priority Preemptive (FPP)":"#6A1B9A",
    "Round Robin (RR)":             "#00838F",
}

def task_color(name: str) -> str:
    for key in TASK_COLORS:
        if key in name:
            return TASK_COLORS[key]
    return "#78909C"

# ─── Load helpers ─────────────────────────────────────────────────────────────
def load_results(data_dir: str) -> list[dict]:
    results = []
    for path in sorted(glob.glob(os.path.join(data_dir, "*.json"))):
        with open(path) as f:
            data = json.load(f)
        # Skip non-result JSON files like manifest.json.
        if "algorithm" not in data:
            continue
        results.append(data)
    return results

def algo_color(algo: str) -> str:
    for k, v in ALGO_COLORS.items():
        if k in algo or algo in k:
            return v
    return "#546E7A"

# ─── Gantt chart for one result ───────────────────────────────────────────────
def plot_gantt(ax, result: dict, max_t: int = 100):
    algo      = result["algorithm"]
    events    = result["events"]
    total_t   = min(result["total_time"], max_t)

    ax.set_title(algo, fontsize=11, fontweight="bold", pad=4)
    ax.set_xlim(0, total_t)
    ax.set_ylim(0, 1)
    ax.set_xlabel("Time (ms)", fontsize=8)
    ax.set_yticks([])
    ax.spines[["top","right","left"]].set_visible(False)

    for ev in events:
        t  = ev["time"]
        dt = ev["duration"]
        if t >= total_t:
            break
        dt = min(dt, total_t - t)
        name   = ev["task_name"]
        color  = task_color(name)
        missed = ev.get("deadline_missed", False)
        rect = mpatches.FancyBboxPatch(
            (t, 0.05), dt, 0.9,
            boxstyle="round,pad=0.01",
            facecolor=color,
            edgecolor="#B71C1C" if missed else "white",
            linewidth=0.8 if missed else 0.3,
            alpha=0.92
        )
        ax.add_patch(rect)
        if dt >= 3 and name != "Idle":
            ax.text(t + dt/2, 0.5, name,
                    ha="center", va="center",
                    fontsize=6.5, color="white", fontweight="bold")

    # Deadline miss markers
    miss_times = [ev["time"] for ev in events
                  if ev.get("deadline_missed") and ev["time"] < total_t]
    for mt in miss_times:
        ax.axvline(mt, color="#B71C1C", linewidth=0.6, alpha=0.5, linestyle="--")

    ax.set_facecolor("#F8F9FA")

# ─── Metrics bar chart ────────────────────────────────────────────────────────
def plot_metrics(axes, results: list[dict]):
    algos  = [r["algorithm"].split("(")[0].strip() for r in results]
    colors = [algo_color(r["algorithm"]) for r in results]
    x      = np.arange(len(algos))
    w      = 0.6

    metrics = [
        ("cpu_utilization",    "CPU Utilization (%)",   "royalblue"),
        ("deadline_miss_rate", "Deadline Miss Rate (%)", "crimson"),
        ("avg_response_time",  "Avg Response Time (ms)", "darkorange"),
        ("avg_waiting_time",   "Avg Waiting Time (ms)",  "seagreen"),
    ]

    for ax, (key, label, color) in zip(axes, metrics):
        vals = [r[key] for r in results]
        bars = ax.bar(x, vals, width=w, color=colors, edgecolor="white",
                      linewidth=0.5, alpha=0.88)
        ax.set_title(label, fontsize=9, fontweight="bold")
        ax.set_xticks(x)
        ax.set_xticklabels(algos, rotation=22, ha="right", fontsize=7)
        ax.yaxis.set_major_locator(MaxNLocator(5))
        ax.spines[["top","right"]].set_visible(False)
        ax.set_facecolor("#FAFAFA")
        ax.tick_params(axis="y", labelsize=7)
        for bar, v in zip(bars, vals):
            ax.text(bar.get_x() + bar.get_width()/2,
                    bar.get_height() + max(vals)*0.01,
                    f"{v:.1f}", ha="center", fontsize=6.5)

# ─── Response-Time CDF ────────────────────────────────────────────────────────
def plot_cdf(ax, results: list[dict]):
    ax.set_title("Response-Time CDF", fontsize=10, fontweight="bold")
    ax.set_xlabel("Response Time (ms)", fontsize=8)
    ax.set_ylabel("CDF", fontsize=8)
    ax.spines[["top","right"]].set_visible(False)
    ax.set_facecolor("#FAFAFA")

    for r in results:
        rts = [t["response_time"] for t in r["tasks"]
               if t["response_time"] >= 0]
        if not rts:
            continue
        rts_s  = sorted(rts)
        cdf    = np.arange(1, len(rts_s)+1) / len(rts_s)
        label  = r["algorithm"].split("(")[0].strip()
        ax.step(rts_s, cdf, where="post",
                color=algo_color(r["algorithm"]), label=label, linewidth=1.5)

    ax.legend(fontsize=7, loc="lower right")
    ax.tick_params(labelsize=7)

# ─── Radar chart ──────────────────────────────────────────────────────────────
def plot_radar(ax, results: list[dict]):
    cats  = ["CPU\nUtil", "Miss\nRate", "Resp\nTime", "Wait\nTime"]
    N     = len(cats)
    angles = [n / N * 2 * np.pi for n in range(N)]
    angles += angles[:1]

    ax.set_theta_offset(np.pi / 2)
    ax.set_theta_direction(-1)
    ax.set_xticks(angles[:-1])
    ax.set_xticklabels(cats, fontsize=7)
    ax.set_facecolor("#F0F4F8")
    ax.set_title("Radar Comparison\n(normalised)", fontsize=9,
                 fontweight="bold", pad=12)

    # Normalise each metric to [0,1] across algorithms
    keys = ["cpu_utilization", "deadline_miss_rate",
            "avg_response_time", "avg_waiting_time"]
    raw  = {k: [r[k] for r in results] for k in keys}
    mxs  = {k: max(v) if max(v) > 0 else 1 for k, v in raw.items()}

    for r in results:
        vals = [r[k] / mxs[k] for k in keys]
        vals += vals[:1]
        color = algo_color(r["algorithm"])
        ax.plot(angles, vals, color=color, linewidth=1.2)
        ax.fill(angles, vals, color=color, alpha=0.12)

    # Legend
    handles = [mpatches.Patch(color=algo_color(r["algorithm"]),
               label=r["algorithm"].split("(")[0].strip())
               for r in results]
    ax.legend(handles=handles, loc="upper right",
              bbox_to_anchor=(1.45, 1.1), fontsize=7)

# ─── Per-task deadline summary bar ────────────────────────────────────────────
def plot_deadline_summary(ax, results: list[dict]):
    all_algos = [r["algorithm"].split("(")[0].strip() for r in results]
    task_names = sorted({t["name"] for r in results for t in r["tasks"]})

    x   = np.arange(len(all_algos))
    w   = 0.12
    offset = -(len(task_names)-1)/2 * w

    for idx, tname in enumerate(task_names):
        miss_rates = []
        for r in results:
            jobs = [t for t in r["tasks"] if t["name"] == tname]
            if jobs:
                missed = sum(1 for t in jobs if not t["deadline_met"])
                miss_rates.append(100.0 * missed / len(jobs))
            else:
                miss_rates.append(0.0)
        ax.bar(x + offset + idx*w, miss_rates,
               width=w, label=tname,
               color=task_color(tname), edgecolor="white",
               linewidth=0.4, alpha=0.88)

    ax.set_title("Per-Task Deadline Miss Rate (%)", fontsize=9, fontweight="bold")
    ax.set_xticks(x)
    ax.set_xticklabels(all_algos, rotation=20, ha="right", fontsize=7)
    ax.set_ylabel("Miss Rate (%)", fontsize=8)
    ax.legend(fontsize=7, ncol=len(task_names))
    ax.spines[["top","right"]].set_visible(False)
    ax.set_facecolor("#FAFAFA")
    ax.tick_params(labelsize=7)

# ─── Legend strip ─────────────────────────────────────────────────────────────
def draw_legend(ax):
    ax.axis("off")
    patches = [mpatches.Patch(color=v, label=k)
               for k, v in TASK_COLORS.items()]
    patches.append(mpatches.Patch(color="#B71C1C",
                                  label="Deadline missed (border)"))
    ax.legend(handles=patches, loc="center", ncol=4,
              fontsize=8, frameon=False,
              title="Task Colors", title_fontsize=9)

# ─── Main dashboard ───────────────────────────────────────────────────────────
def main():
    results = load_results(DATA_DIR)
    if not results:
        print(f"[ERROR] No JSON files found in {DATA_DIR}.\n"
              f"  → Build and run the C++ binary first:\n"
              f"       cd ../build && cmake .. && make && ./rts_scheduler")
        sys.exit(1)

    n = len(results)
    print(f"[INFO] Loaded {n} algorithm result(s): "
          + ", ".join(r["algorithm"] for r in results))

    # ── Figure layout ──────────────────────────────────────────────────────
    fig = plt.figure(figsize=(18, 22), facecolor="#FFFFFF")
    fig.suptitle("Real-Time Task Scheduling — Empirical Evaluation Dashboard",
                 fontsize=15, fontweight="bold", y=0.99)

    gs = GridSpec(
        nrows=5, ncols=4,
        figure=fig,
        hspace=0.55, wspace=0.4,
        height_ratios=[0.06, 1.0, 0.85, 0.85, 0.85]
    )

    # Row 0: legend strip
    ax_leg = fig.add_subplot(gs[0, :])
    draw_legend(ax_leg)

    # Row 1: Gantt charts (up to 5, side by side)
    gantt_axes = []
    for i, r in enumerate(results[:n]):
        col = i % 4
        row_offset = 1 + i // 4
        ax = fig.add_subplot(gs[row_offset, col] if n <= 4
                             else gs[1, min(i, 3)])
        gantt_axes.append(ax)
    # Re-do properly for any n
    gantt_axes = []
    gs_gantt = GridSpec(nrows=1, ncols=n,
                        figure=fig,
                        left=0.05, right=0.97,
                        top=0.92, bottom=0.72,
                        wspace=0.18)
    for i, r in enumerate(results):
        ax = fig.add_subplot(gs_gantt[0, i])
        plot_gantt(ax, r, max_t=min(100, r["total_time"]))
        gantt_axes.append(ax)

    # Row 2: four metric bars
    gs_bars = GridSpec(nrows=1, ncols=4,
                       figure=fig,
                       left=0.05, right=0.97,
                       top=0.68, bottom=0.50,
                       wspace=0.38)
    metric_axes = [fig.add_subplot(gs_bars[0, i]) for i in range(4)]
    plot_metrics(metric_axes, results)

    # Row 3: CDF + radar
    gs_bot = GridSpec(nrows=1, ncols=2,
                      figure=fig,
                      left=0.05, right=0.97,
                      top=0.45, bottom=0.28,
                      wspace=0.35)
    ax_cdf   = fig.add_subplot(gs_bot[0, 0])
    ax_radar = fig.add_subplot(gs_bot[0, 1], polar=True)
    plot_cdf(ax_cdf, results)
    plot_radar(ax_radar, results)

    # Row 4: per-task deadline miss
    gs_task = GridSpec(nrows=1, ncols=1,
                       figure=fig,
                       left=0.05, right=0.97,
                       top=0.24, bottom=0.06)
    ax_task = fig.add_subplot(gs_task[0, 0])
    plot_deadline_summary(ax_task, results)

    # ── Save + show ────────────────────────────────────────────────────────
    out_path = os.path.join(DATA_DIR, "dashboard.png")
    plt.savefig(out_path, dpi=150, bbox_inches="tight",
                facecolor=fig.get_facecolor())
    print(f"[INFO] Dashboard saved → {out_path}")
    plt.close(fig)

if __name__ == "__main__":
    main()
