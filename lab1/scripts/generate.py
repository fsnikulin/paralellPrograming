#!/usr/bin/env python3
"""Генерация случайной квадратной матрицы N x N в текстовый файл."""

import argparse

import numpy as np


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("n", type=int, help="размер матрицы")
    parser.add_argument("output", help="путь к выходному файлу")
    parser.add_argument("--seed", type=int, default=None, help="зерно генератора")
    args = parser.parse_args()

    rng = np.random.default_rng(args.seed)
    m = rng.uniform(-10.0, 10.0, size=(args.n, args.n))
    np.savetxt(args.output, m, fmt="%.6f", header=str(args.n), comments="")


if __name__ == "__main__":
    main()
