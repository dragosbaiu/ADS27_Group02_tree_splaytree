#!/usr/bin/env python3
"""Makes the benchmark plots from results/bench.csv.

Usage (from the repository root):
    python3 scripts/plot_results.py

Every point is the median over the 5 repeats. Output goes to results/plots/.
"""
from pathlib import Path

import matplotlib

matplotlib.use("Agg")  # write files only, no window
import matplotlib.pyplot as plt
import numpy as np
import pandas as pd

ROOT = Path(__file__).resolve().parent.parent
CSV = ROOT / "results" / "bench.csv"
OUT = ROOT / "results" / "plots"

WORKLOADS = ["uniform", "zipf0.8", "zipf1.0", "zipf1.2", "workingset", "sorted"]
TITLES = {
    "uniform": "Uniform",
    "zipf0.8": "Zipf, s = 0.8",
    "zipf1.0": "Zipf, s = 1.0",
    "zipf1.2": "Zipf, s = 1.2",
    "workingset": "Working set (256 keys)",
    "sorted": "Sorted",
}
STRUCTURES = ["splay", "bst", "map"]
LABELS = {"splay": "splay", "bst": "plain BST", "map": "std::map"}
# Fixed colour per structure (same in every plot).
COLORS = {"splay": "#257de0", "bst": "#f47230", "map": "#00b894"}
# Fixed colour per workload for the rotations plot.
WL_COLORS = dict(zip(WORKLOADS, ["#257de0", "#f47230", "#00b894",
                                 "#f2a600", "#ee7fac", "#008a17"]))
TEXT = "#191919"
TEXT2 = "#666666"
GRID = "#e6e6e6"
REF = "#9c9c9c"  # log2 n reference line

plt.rcParams.update({
    "font.size": 9,
    "axes.edgecolor": GRID,
    "axes.labelcolor": TEXT2,
    "axes.titlesize": 10,
    "axes.titlecolor": TEXT,
    "xtick.color": TEXT2,
    "ytick.color": TEXT2,
    "axes.spines.top": False,
    "axes.spines.right": False,
    "axes.grid": True,
    "grid.color": GRID,
    "grid.linewidth": 0.8,
    "lines.linewidth": 2,
    "lines.markersize": 4,
    "legend.frameon": False,
})


def load():
    df = pd.read_csv(CSV)
    df = df[df["phase"] == "query"].copy()
    df["ns_per_op"] = df["elapsed_us"] * 1000 / df["ops"]
    df["cmp_per_op"] = df["key_compares"] / df["ops"]
    df["rot_per_op"] = df["rotations"] / df["ops"]
    cols = ["ns_per_op", "cmp_per_op", "rot_per_op"]
    return df.groupby(["structure", "workload", "n"], as_index=False)[cols].median()


def log2_axis(ax):
    ax.set_xscale("log", base=2)
    ax.set_xticks([2**k for k in range(10, 21, 2)])
    ax.set_xticklabels([f"$2^{{{k}}}$" for k in range(10, 21, 2)])


def label_ends(ax, ends, min_gap):
    """Name each line at its right end, so colour is not the only cue.

    ends: list of (x, y, text, color). Labels that would overlap are pushed
    apart vertically by at least min_gap (in data units).
    """
    ends = sorted(ends, key=lambda e: e[1])
    label_y = []
    for _, y, _, _ in ends:
        label_y.append(max(y, label_y[-1] + min_gap) if label_y else y)
    for (x, y, text, color), ly in zip(ends, label_y):
        ax.plot([x], [y], "o", color=color, markersize=4)
        ax.annotate(text, (x, ly), xytext=(6, 0), textcoords="offset points",
                    va="center", fontsize=8, color=TEXT)


def grid_of_workloads(title):
    fig, axes = plt.subplots(2, 3, figsize=(12, 6.5), constrained_layout=True)
    fig.suptitle(title, color=TEXT, fontsize=12)
    return fig, axes.ravel()


def plot_time(m):
    fig, axes = grid_of_workloads("Query time per operation (median of 5 runs)")
    for ax, wl in zip(axes, WORKLOADS):
        for s in STRUCTURES:
            d = m[(m.structure == s) & (m.workload == wl)].sort_values("n")
            if d.empty:
                continue
            ax.plot(d.n, d.ns_per_op, color=COLORS[s], label=LABELS[s])
        log2_axis(ax)
        ax.set_yscale("log")
        ax.set_title(TITLES[wl] + ("  (plain BST only up to $2^{15}$)" if wl == "sorted" else ""))
        ax.set_xlabel("n (keys)")
        ax.set_ylabel("ns per lookup (log scale)")
    handles, labels = axes[0].get_legend_handles_labels()
    fig.legend(handles, labels, loc="outside lower center", ncol=len(labels))
    fig.savefig(OUT / "time_per_op.png", dpi=150)
    plt.close(fig)


def plot_comparisons(m):
    fig, axes = grid_of_workloads(
        "Key comparisons per lookup (median of 5 runs; std::map not instrumented)")
    for ax, wl in zip(axes, WORKLOADS):
        for s in ["splay", "bst"]:
            d = m[(m.structure == s) & (m.workload == wl)].sort_values("n")
            if d.empty:
                continue
            ax.plot(d.n, d.cmp_per_op, color=COLORS[s], label=LABELS[s])
        n = np.array(sorted(m.n.unique()))
        ax.plot(n, np.log2(n), "--", color=REF, linewidth=1.2, label="$\\log_2 n$")
        log2_axis(ax)
        if wl == "sorted":
            ax.set_yscale("log")  # plain BST grows like n/2 here
            ax.set_title(TITLES[wl] + "  (log scale, plain BST up to $2^{15}$)")
        else:
            ax.set_ylim(bottom=0)
            ax.set_title(TITLES[wl])
        ax.set_xlabel("n (keys)")
        ax.set_ylabel("comparisons per lookup")
    handles, labels = axes[0].get_legend_handles_labels()
    fig.legend(handles, labels, loc="outside lower center", ncol=len(labels))
    fig.savefig(OUT / "comparisons_per_op.png", dpi=150)
    plt.close(fig)


def plot_rotations(m):
    fig, ax = plt.subplots(figsize=(8, 5), constrained_layout=True)
    d_all = m[m.structure == "splay"]
    ends = []
    for wl in WORKLOADS:
        d = d_all[d_all.workload == wl].sort_values("n")
        ax.plot(d.n, d.rot_per_op, color=WL_COLORS[wl])
        ends.append((d.n.iloc[-1], d.rot_per_op.iloc[-1], TITLES[wl], WL_COLORS[wl]))
    n = np.array(sorted(m.n.unique()))
    ax.plot(n, np.log2(n), "--", color=REF, linewidth=1.2)
    ends.append((n[-1], np.log2(n[-1]), "$\\log_2 n$", REF))
    label_ends(ax, ends, min_gap=1.0)
    log2_axis(ax)
    ax.set_xlim(right=2**23)  # room for the end labels
    ax.set_ylim(bottom=0)
    ax.set_title("Splay tree: rotations per lookup (median of 5 runs)")
    ax.set_xlabel("n (keys)")
    ax.set_ylabel("rotations per lookup")
    fig.savefig(OUT / "splay_rotations_per_op.png", dpi=150)
    plt.close(fig)


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    m = load()
    plot_time(m)
    plot_comparisons(m)
    plot_rotations(m)
    for f in sorted(OUT.glob("*.png")):
        print("wrote", f.relative_to(ROOT))


if __name__ == "__main__":
    main()