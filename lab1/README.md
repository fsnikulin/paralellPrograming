# Параллельное программирование — умножение матриц

Программа на C++26 (модули, `import std`) перемножает две квадратные матрицы
из файлов, записывает результат в файл, замеряет время и объём задачи.
Результат автоматически проверяется на Python с помощью numpy.

## Зависимости (Manjaro / Arch)

```
sudo pacman -S --needed base-devel cmake ninja python-numpy python-matplotlib
```

Нужны CMake ≥ 4.3, GCC ≥ 15 и Ninja (C++-модули CMake собирает только через Ninja).

`import std` в CMake 4.4 ещё экспериментальный и включается переменной
`CMAKE_EXPERIMENTAL_CXX_IMPORT_STD` в `CMakeLists.txt`. Её значение (UUID)
меняется между версиями CMake. Если после обновления CMake сборка пишет
«Experimental `import std` support not enabled», нужно подставить новый UUID
из `Help/dev/experimental.rst` в исходниках CMake для этой версии.

## Сборка и запуск

```
cmake -S . -B build -G Ninja
cmake --build build              # собрать build/matmul
./scripts/run_all.sh             # прогон для N = 100 200 500 1000 с проверкой
./scripts/run_all.sh 1500 2000   # свои размеры
python3 scripts/plot.py          # график results/time.png
```

Запуск вручную:

```
python3 scripts/generate.py 500 data/A_500.txt --seed 1
python3 scripts/generate.py 500 data/B_500.txt --seed 2
./build/matmul data/A_500.txt data/B_500.txt results/C_500.txt
python3 scripts/verify.py data/A_500.txt data/B_500.txt results/C_500.txt
```

## Формат файлов

В первой строке размер `N`, далее `N` строк по `N` чисел через пробел.

## Выходные данные

- `results/C_<N>.txt` — результирующая матрица;
- вывод в консоль — размер, объём задачи, время, GFLOPS;
- `results/stats.csv` — накопленная статистика всех запусков
  (`method, n, time_s, flops, memory_mb, gflops`).

Объём задачи: `2·N³` операций с плавающей точкой, `3·N²·8` байт памяти.

## Структура

```
CMakeLists.txt       сборка: C++26, модули, import std
src/main.cpp         аргументы, замер времени, вывод статистики
src/matrix.cppm      модуль matrix: структура Matrix, чтение/запись файлов
src/multiply.cppm    модуль multiply: алгоритм умножения (сюда добавлять параллельные версии)
scripts/generate.py  генерация входных матриц
scripts/verify.py    верификация через numpy
scripts/run_all.sh   полный прогон
scripts/plot.py      график времени от N
```
