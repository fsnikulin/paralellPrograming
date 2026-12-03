#!/usr/bin/env python3
"""Измерить последовательное и CUDA-умножение и сверить результаты с NumPy."""

import argparse
import csv
from pathlib import Path
from statistics import median
import subprocess
import sys
import tempfile

import numpy as np


LAB = Path(__file__).resolve().parents[1]
LAB1 = LAB.parent / "lab1"
sys.path.insert(0, str(LAB1 / "scripts"))
from verify import load


def input_matrix(workspace, name, n, seed):
    filename = f"{name}_{n}.txt"
    existing = LAB1 / "data" / filename
    if existing.is_file():
        return existing

    path = workspace / filename
    subprocess.run(
        [sys.executable, LAB1 / "scripts/generate.py", str(n), path, "--seed", str(seed)],
        check=True,
    )
    return path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binary", type=Path, default=LAB / "build" / "matmul")
    parser.add_argument("--sizes", nargs="+", type=int, default=[200, 400, 800, 1200, 1600, 2000])
    parser.add_argument("--tiles", nargs="+", type=int, choices=[8, 16, 32], default=[8, 16, 32])
    parser.add_argument("--repeats", type=int, default=3)
    parser.add_argument("--seq-only", action="store_true")
    parser.add_argument("--output", type=Path, default=LAB / "results")
    args = parser.parse_args()
    if min(*args.sizes, args.repeats) < 1:
        parser.error("размеры матриц и количество повторов должны быть положительными")

    runs = []
    summary = []
    with tempfile.TemporaryDirectory() as directory:
        workspace = Path(directory)
        result = workspace / "C.txt"
        for n in args.sizes:
            a = input_matrix(workspace, "A", n, n)
            b = input_matrix(workspace, "B", n, n + 1)
            reference = load(a) @ load(b)
            modes = ["seq"] if args.seq_only else ["seq", *map(str, args.tiles)]
            for mode in modes:
                log = subprocess.check_output(
                    [args.binary.resolve(), a, b, result, mode, str(args.repeats)], text=True,
                )
                actual = load(result)
                if not np.allclose(actual, reference, rtol=1e-9, atol=1e-9):
                    raise RuntimeError(f"N={n}, режим {mode}: результат отличается от NumPy")
                error = float(np.max(np.abs(actual - reference)))
                rows = list(csv.DictReader(log.splitlines()))
                if len(rows) != args.repeats:
                    raise RuntimeError(f"N={n}, режим {mode}: серия замеров неполная")
                runs.extend(dict(row, max_abs_error=error) for row in rows)
                compute = median(float(row["compute_s"]) for row in rows)
                total = median(float(row["total_s"]) for row in rows)
                if mode == "seq":
                    baseline = total
                summary.append({
                    "method": rows[0]["method"], "n": n, "tile": rows[0]["tile"],
                    "median_compute_s": compute, "median_total_s": total,
                    "compute_speedup": baseline / compute, "total_speedup": baseline / total,
                    "max_abs_error": error,
                })
                print(f"N={n}, режим {mode}: результат проверен", flush=True)

    args.output.mkdir(parents=True, exist_ok=True)
    for name, rows in [("runs.csv", runs), ("summary.csv", summary)]:
        with (args.output / name).open("w", newline="") as stream:
            writer = csv.DictWriter(stream, fieldnames=rows[0], lineterminator="\n")
            writer.writeheader()
            writer.writerows(rows)


if __name__ == "__main__":
    main()
