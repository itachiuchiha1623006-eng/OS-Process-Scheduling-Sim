#!/usr/bin/env python3
"""
Interactive Timeline Viewer
============================
A separate Matplotlib window that lets you pan/zoom the Gantt timelines
for each algorithm, plus a live stats side-panel.
"""

import json
import os
import glob
import sys
import numpy as np
import matplotlib
matplotlib.use("TkAgg")
import matplotlib.pyplot as plt
import matplotlib.patches as mpatches
from matplotlib.figure import Figure
from matplotlib.widgets import Slider, Button, RadioButtons

# Allow common addaxes typo when running older scripts.
if not hasattr(Figure, "addaxes"):
    Figure.addaxes = Figure.add_axes

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
DATA_DIR   = os.path.join(SCRIPT_DIR, "..", "data")

TASK_COLORS = {
    "T1": "#4CAF50", "T2": "#2196F3", "T3": "#FF9800",
    "T4": "#E91E63", "T5": "#9C27B0", "Idle": "#ECEFF1",
}

def task_color(name):
    for k, v in TASK_COLORS.items():
        if k in name:
            return v
    return "#78909C"

def load_results():
    results = {}
    for path in sorted(glob.glob(os.path.join(DATA_DIR, "*.json"))):
        with open(path) as f:
            r = json.load(f)
        results[r["algorithm"]] = r
    return results

def draw_gantt(ax, events, t_start, t_end, title):
    ax.cla()
    ax.set_facecolor("#F5F7FA")
    ax.set_title(title, fontsize=11, fontweight="bold")
    ax.set_xlim(t_start, t_end)
    ax.set_ylim(0, 1)
    ax.set_xlabel("Time (ms)", fontsize=9)
    ax.set_yticks([])
    ax.spines[["top","right","left"]].set_visible(False)
    ax.axhline(0.5, color="#CFD8DC", linewidth=0.5, linestyle="--")

    for ev in events:
        t  = ev["time"]
        dt = ev["duration"]
        if t + dt < t_start or t >= t_end:
            continue
        clip_t  = max(t, t_start)
        clip_dt = min(t + dt, t_end) - clip_t
        name   = ev["task_name"]
        color  = task_color(name)
        missed = ev.get("deadline_missed", False)
        rect = mpatches.FancyBboxPatch(
            (clip_t, 0.08), clip_dt, 0.84,
            boxstyle="round,pad=0.01",
            facecolor=color,
            edgecolor="#B71C1C" if missed else "white",
            linewidth=1.0 if missed else 0.3,
            alpha=0.9
        )
        ax.add_patch(rect)
        if clip_dt > 3 and name != "Idle":
            ax.text(clip_t + clip_dt/2, 0.5, name,
                    ha="center", va="center",
                    fontsize=7.5, color="white", fontweight="bold")

def draw_stats(ax, result):
    ax.cla()
    ax.axis("off")
    r = result
    lines = [
        ("Algorithm",        r["algorithm"]),
        ("Schedulable",      "✔ YES" if r["schedulable"] else "✗ NO"),
        ("CPU Utilization",  f"{r['cpu_utilization']:.2f}%"),
        ("Miss Rate",        f"{r['deadline_miss_rate']:.2f}%"),
        ("Avg Response",     f"{r['avg_response_time']:.2f} ms"),
        ("Avg Waiting",      f"{r['avg_waiting_time']:.2f} ms"),
        ("Sim Duration",     f"{r['total_time']} ms"),
    ]
    y = 0.95
    ax.text(0.5, y + 0.04, "📊 Live Stats", transform=ax.transAxes,
            ha="center", fontsize=11, fontweight="bold", color="#37474F")
    for label, val in lines:
        color = "#1565C0" if "Algorithm" in label else \
                ("#B71C1C" if "NO" in str(val) else
                 "#2E7D32" if "YES" in str(val) else "#37474F")
        ax.text(0.05, y, f"{label}:", transform=ax.transAxes,
                fontsize=9, color="#78909C")
        ax.text(0.95, y, val, transform=ax.transAxes,
                ha="right", fontsize=9, fontweight="bold", color=color)
        y -= 0.12

    # Task colour legend
    y -= 0.05
    ax.text(0.5, y, "Tasks", transform=ax.transAxes,
            ha="center", fontsize=9, fontweight="bold", color="#37474F")
    y -= 0.08
    for name, col in list(TASK_COLORS.items())[:-1]:  # skip Idle
        ax.add_patch(mpatches.FancyBboxPatch(
            (0.05, y-0.035), 0.06, 0.06, transform=ax.transAxes,
            boxstyle="round,pad=0.01", facecolor=col, edgecolor="white"))
        ax.text(0.15, y, name, transform=ax.transAxes, fontsize=8, va="center")
        y -= 0.09
    ax.set_facecolor("#FFFFFF")

def main():
    results = load_results()
    if not results:
        print("[ERROR] No JSON files in ../data/. Run the C++ binary first.")
        sys.exit(1)

    algo_list = list(results.keys())
    current   = {"algo": algo_list[0]}

    fig = plt.figure(figsize=(15, 7), facecolor="#FFFFFF")
    fig.suptitle("Interactive Real-Time Schedule Viewer", fontsize=13,
                 fontweight="bold", y=0.98)

    # Quick legend to explain what the viewer shows.
    fig.text(
        0.04, 0.93,
        "Timeline: colored blocks are task execution. Red borders mark deadline misses.\n"
        "Stats: CPU Utilization, Miss Rate, Avg Response/Waiting, Simulation Length.\n"
        "Controls: use sliders to change time window; radio buttons to switch algorithms; Reset to defaults.",
        fontsize=8, color="#455A64", va="top"
    )

    ax_gantt = fig.add_axes([0.04, 0.22, 0.70, 0.68])
    ax_stats = fig.add_axes([0.76, 0.10, 0.22, 0.85])

    r = results[current["algo"]]
    total = r["total_time"]

    draw_gantt(ax_gantt, r["events"], 0, min(100, total), current["algo"])
    draw_stats(ax_stats, r)

    # ── Slider ────────────────────────────────────────────────────────────
    ax_sl_b  = fig.add_axes([0.04, 0.10, 0.50, 0.035])
    ax_sl_w  = fig.add_axes([0.04, 0.05, 0.50, 0.035])
    sl_begin = Slider(ax_sl_b, "Start (ms)", 0, max(0, total-10),
                      valinit=0, valstep=1, color="#1565C0")
    sl_width = Slider(ax_sl_w, "Window (ms)", 10, min(200, total),
                      valinit=min(100, total), valstep=5, color="#2E7D32")

    def refresh(_=None):
        r   = results[current["algo"]]
        t_s = int(sl_begin.val)
        t_e = t_s + int(sl_width.val)
        draw_gantt(ax_gantt, r["events"], t_s, t_e, current["algo"])
        draw_stats(ax_stats, r)
        fig.canvas.draw_idle()

    sl_begin.on_changed(refresh)
    sl_width.on_changed(refresh)

    # ── Radio buttons for algo selection ─────────────────────────────────
    ax_radio = fig.add_axes([0.57, 0.02, 0.16, 0.18])
    radio = RadioButtons(ax_radio, algo_list,
                         activecolor="#1565C0")

    def algo_change(label):
        current["algo"] = label
        r = results[label]
        sl_begin.valmax = max(0, r["total_time"] - 10)
        sl_begin.set_val(0)
        sl_width.valmax = min(200, r["total_time"])
        sl_width.set_val(min(100, r["total_time"]))
        refresh()

    radio.on_clicked(algo_change)
    for label in ax_radio.texts:
        label.set_fontsize(7)

    # ── Reset button ──────────────────────────────────────────────────────
    ax_btn = fig.add_axes([0.74, 0.02, 0.08, 0.06])
    btn = Button(ax_btn, "Reset", color="#ECEFF1", hovercolor="#CFD8DC")
    def on_reset(_):
        sl_begin.set_val(0)
        sl_width.set_val(min(100, results[current["algo"]]["total_time"]))
        refresh()
    btn.on_clicked(on_reset)

    plt.show()

if __name__ == "__main__":
    main()
