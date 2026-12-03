#!/usr/bin/env bash
# Полный прогон: сборка → генерация матриц → умножение → проверка.
# Использование: ./scripts/run_all.sh [размеры...]   (по умолчанию 100 200 500 1000)
# REPEAT=5 ./scripts/run_all.sh ...  — повторить умножение для каждого размера 5 раз
set -euo pipefail

cd "$(dirname "$0")/.."

REPEAT=${REPEAT:-1}
SIZES=("$@")
[ ${#SIZES[@]} -eq 0 ] && SIZES=(100 200 500 1000)

[ -f build/build.ninja ] || cmake -S . -B build -G Ninja -Wno-experimental
cmake --build build
mkdir -p data results

failed=0
for n in "${SIZES[@]}"; do
    echo "=== N = $n ==="
    a="data/A_$n.txt"
    b="data/B_$n.txt"
    c="results/C_$n.txt"

    [ -f "$a" ] || python3 scripts/generate.py "$n" "$a" --seed "$n"
    [ -f "$b" ] || python3 scripts/generate.py "$n" "$b" --seed "$((n + 1))"

    for ((r = 1; r <= REPEAT; r++)); do
        ./build/matmul "$a" "$b" "$c" results/stats.csv
    done
    python3 scripts/verify.py "$a" "$b" "$c" || failed=$((failed + 1))
    echo
done

if [ "$failed" -eq 0 ]; then
    echo "Все проверки пройдены."
else
    echo "Проверок не пройдено: $failed"
    exit 1
fi
