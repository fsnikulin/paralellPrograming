# Лабораторная работа № 4. Умножение матриц на CUDA

Для режима CUDA нужны GPU NVIDIA, рабочий драйвер и CUDA Toolkit с `nvcc`.
Команды запускаются из корня репозитория.

```bash
cmake -S lab4 -B lab4/build -G Ninja -DCMAKE_BUILD_TYPE=Release -DLAB4_ENABLE_CUDA=ON
cmake --build lab4/build
```

Если нужна конкретная архитектура GPU, задайте
`-DCMAKE_CUDA_ARCHITECTURES=<compute capability без точки>` при конфигурации.
Для эксперимента нужны Python и NumPy.

```bash
OPENBLAS_NUM_THREADS=1 python3 lab4/scripts/benchmark.py
```

Скрипт использует размеры 200, 400, 800, 1200, 1600 и 2000, три повтора,
плитки 8 × 8, 16 × 16 и 32 × 32 и последовательный режим для сравнения.
Он берёт матрицы из `lab1/data`, если они есть, или генерирует их с
фиксированными seed. Итог каждой конфигурации сверяется с NumPy.
Отдельные замеры и сводка сохраняются в `lab4/results/runs.csv` и
`lab4/results/summary.csv`.

Для запуска одной конфигурации укажите размер плитки и число повторов.
Команда ниже использует входные файлы из первой лабораторной, если они уже созданы.

```bash
lab4/build/matmul lab1/data/A_400.txt lab1/data/B_400.txt /tmp/C_400.txt 16 3
python3 lab1/scripts/verify.py lab1/data/A_400.txt lab1/data/B_400.txt /tmp/C_400.txt
```

Для проверки файлового формата и последовательного режима без Toolkit:

```bash
cmake -S lab4 -B lab4/build/cpu -G Ninja -DCMAKE_BUILD_TYPE=Release -DLAB4_ENABLE_CUDA=OFF
cmake --build lab4/build/cpu
OPENBLAS_NUM_THREADS=1 python3 lab4/scripts/benchmark.py --binary lab4/build/cpu/matmul \
  --seq-only --sizes 1 17 200 400 --output lab4/results/cpu
```

Методика замеров и статус проверки приведены в [отчёте](REPORT.md).
