#!/usr/bin/env python3
"""Сгруппировать замеры по конфигурациям и построить график ускорения."""

import argparse
from collections import defaultdict
import csv
from pathlib import Path
from statistics import median

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("runs", type=Path)
    args = parser.parse_args()
    groups = defaultdict(list)
    with args.runs.open(newline="") as stream:
        for row in csv.DictReader(stream):
            config = (row["method"], int(row["n"]), int(row["cores"]), int(row["threads"]))
            groups[config].append(float(row["time_s"]))

    baseline = {n: median(times) for (method, n, _, _), times in groups.items() if method == "seq"}
    curves = defaultdict(lambda: defaultdict(list))
    summary_path = args.runs.with_name("summary.csv")
    with summary_path.open("w", newline="") as stream:
        writer = csv.writer(stream, lineterminator="\n")
        writer.writerow(["method", "n", "cores", "threads", "samples", "median_s",
                         "min_s", "max_s", "speedup", "gflops"])
        for (method, n, cores, threads), times in sorted(groups.items()):
            seconds = median(times)
            speedup = baseline[n] / seconds
            writer.writerow([method, n, cores, threads, len(times), seconds, min(times),
                             max(times), speedup, 2 * n**3 / seconds / 1e9])
            if method == "omp":
                curves[cores][threads].append((n, speedup))

    figure, axes = plt.subplots(len(curves), 1, figsize=(8, 2.8 * len(curves)),
                                sharex=True, sharey=True, squeeze=False, layout="constrained")
    for axis, (cores, thread_curves) in zip(axes[:, 0], sorted(curves.items())):
        for threads, points in sorted(thread_curves.items()):
            sizes, speedups = zip(*points)
            axis.plot(sizes, speedups, marker="o", label=f"Потоки: {threads}")
        axis.axhline(1, color="gray", linestyle="--", linewidth=1)
        axis.set_title(f"Доступно физических ядер: {cores}")
        axis.grid(alpha=0.25)
        axis.legend(ncol=min(len(thread_curves), 4))
    axes[-1, 0].set_xticks(sorted(baseline))
    figure.supxlabel("Размер матрицы N")
    figure.supylabel("Ускорение относительно последовательной версии")
    figure.savefig(args.runs.with_name("speedup.png"), dpi=150)


if __name__ == "__main__":
    main()
