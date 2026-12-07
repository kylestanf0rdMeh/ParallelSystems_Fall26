#!/usr/bin/env python3
#
#  Builds the report graphs from results/times.csv and prints the table behind them.
#  Every point is the mean of its runs.
#

import csv
import os
from collections import defaultdict
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

OUT = "../report/plots"


def read_means():
    runs = defaultdict(list)
    with open("results/times.csv") as f:
        for r in csv.DictReader(f):
            runs[(int(r["bodies"]), int(r["procs"]), int(r["morton"]))].append(float(r["seconds"]))
    return {k: sum(v) / len(v) for k, v in runs.items()}


def plot_size(means, sizes, procs):
    fig, ax = plt.subplots(figsize=(6, 4))
    for p in procs:
        ax.plot(sizes, [means[(n, p, 0)] for n in sizes], marker="o", label="%d process%s" % (p, "" if p == 1 else "es"))
    ax.set_xscale("log")
    ax.set_yscale("log")
    ax.set_xlabel("bodies")
    ax.set_ylabel("seconds")
    ax.set_title("Run time vs number of bodies (50 steps)")
    ax.grid(alpha=0.3)
    ax.legend()
    fig.tight_layout()
    fig.savefig(os.path.join(OUT, "size.png"), dpi=150)


def plot_speedup(means, n, procs):
    # both lines are relative to the same baseline, the default ordering on one process
    base = means[(n, 1, 0)]
    fig, ax = plt.subplots(figsize=(6, 4))
    ax.plot(procs, [base / means[(n, p, 0)] for p in procs], marker="o", label="file order")
    ax.plot(procs, [base / means[(n, p, 1)] for p in procs], marker="o", label="morton order")
    ax.set_xticks(procs)
    ax.set_xlabel("processes")
    ax.set_ylabel("speedup over 1 process, file order")
    ax.set_ylim(bottom=0)
    ax.set_title("Speedup with %d bodies" % n)
    ax.grid(alpha=0.3)
    ax.legend()
    fig.tight_layout()
    fig.savefig(os.path.join(OUT, "speedup.png"), dpi=150)


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    means = read_means()
    sizes = sorted(set(k[0] for k in means))
    procs = sorted(set(k[1] for k in means))

    plot_size(means, sizes, procs)
    plot_speedup(means, sizes[-1], procs)

    print("bodies  procs  file order  morton order")
    for n in sizes:
        for p in procs:
            print("%6d  %5d  %10.4f  %12.4f" % (n, p, means[(n, p, 0)], means[(n, p, 1)]))
