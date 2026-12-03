#!/usr/bin/env python3
"""Проверка результата C++ программы: сравнение C с эталоном A @ B из numpy."""

import argparse
import sys

import numpy as np


def load(path):
    with open(path) as f:
        n = int(f.readline())
    m = np.loadtxt(path, skiprows=1, ndmin=2)
    if m.shape != (n, n):
        sys.exit(f"{path}: ожидалась матрица {n}x{n}, прочитано {m.shape}")
    return m


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("a")
    parser.add_argument("b")
    parser.add_argument("c", help="результат C++ программы")
    parser.add_argument("--rtol", type=float, default=1e-9)
    parser.add_argument("--atol", type=float, default=1e-9)
    args = parser.parse_args()

    a, b, c = load(args.a), load(args.b), load(args.c)
    ref = a @ b

    max_abs = np.max(np.abs(c - ref))
    max_rel = max_abs / max(np.max(np.abs(ref)), np.finfo(float).tiny)

    if np.allclose(c, ref, rtol=args.rtol, atol=args.atol):
        print(f"OK    n={a.shape[0]}  max_abs_err={max_abs:.3e}  max_rel_err={max_rel:.3e}")
        return 0
    print(f"FAIL  n={a.shape[0]}  max_abs_err={max_abs:.3e}  max_rel_err={max_rel:.3e}")
    return 1


if __name__ == "__main__":
    sys.exit(main())
