#!/usr/bin/env python3
"""Построение графика времени умножения от размера матрицы по results/stats.csv."""

import csv
import sys
from collections import defaultdict

import matplotlib

matplotlib.use("Agg")  # рисуем сразу в файл, без графического окна
import matplotlib.pyplot as plt


def main():
    stats_path = sys.argv[1] if len(sys.argv) > 1 else "results/stats.csv"
    out_path = sys.argv[2] if len(sys.argv) > 2 else "results/time.png"

    # Для каждого метода и размера берём среднее время по всем запускам
    runs = defaultdict(lambda: defaultdict(list))
    with open(stats_path) as f:
        for row in csv.DictReader(f):
            runs[row["method"]][int(row["n"])].append(float(row["time_s"]))

    for method, times in runs.items():
        sizes = sorted(times)
        means = [sum(times[n]) / len(times[n]) for n in sizes]
        plt.plot(sizes, means, marker="o", label=method)
        plt.xticks(sizes)
        for n, t in zip(sizes, means):
            plt.annotate(f"{t:.2f}", (n, t), textcoords="offset points", xytext=(0, 8),
                         ha="center", fontsize=8)

    plt.xlabel("Размер матрицы N")
    plt.ylabel("Среднее время, с")
    plt.title("Умножение квадратных матриц")
    plt.grid(True, alpha=0.3)
    plt.legend()
    plt.savefig(out_path, dpi=150, bbox_inches="tight")
    print(f"График сохранён: {out_path}")


if __name__ == "__main__":
    main()
