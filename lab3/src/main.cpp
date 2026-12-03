#include <mpi.h>

#include <algorithm>
#include <cerrno>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

struct Matrix {
    int n = 0;
    std::vector<double> data;

    Matrix() = default;
    explicit Matrix(int size)
        : n(size), data(static_cast<std::size_t>(size) * size) {}
};

Matrix read_matrix(const char* path) {
    std::ifstream input(path);
    int n = 0;
    if (!(input >> n) || n <= 0 || n > std::numeric_limits<int>::max() / n) {
        throw std::runtime_error(std::string("некорректный размер матрицы: ") + path);
    }
    Matrix matrix(n);
    for (double& value : matrix.data) {
        if (!(input >> value)) {
            throw std::runtime_error(std::string("некорректные данные матрицы: ") + path);
        }
    }
    return matrix;
}

void write_matrix(const char* path, const Matrix& matrix) {
    std::ofstream output(path);
    output.exceptions(std::ios::failbit | std::ios::badbit);
    output << matrix.n << '\n' << std::setprecision(std::numeric_limits<double>::max_digits10);
    for (int i = 0; i < matrix.n; ++i) {
        for (int j = 0; j < matrix.n; ++j) {
            output << matrix.data[i * matrix.n + j] << (j + 1 == matrix.n ? '\n' : ' ');
        }
    }
    output.close();
}

int positive_int(const char* value) {
    char* end = nullptr;
    errno = 0;
    const long result = std::strtol(value, &end, 10);
    if (*value < '0' || *value > '9' || *end != '\0' || errno == ERANGE ||
        result <= 0 || result > std::numeric_limits<int>::max()) {
        throw std::runtime_error("ожидалось положительное целое число: " + std::string(value));
    }
    return static_cast<int>(result);
}

void multiply_rows(const double* a, const double* b, double* c, std::size_t n,
                   std::size_t rows) {
    for (std::size_t i = 0; i < rows; ++i) {
        const double* a_row = a + i * n;
        double* c_row = c + i * n;
        std::fill_n(c_row, n, 0.0);
        for (std::size_t k = 0; k < n; ++k) {
            const double aik = a_row[k];
            const double* b_row = b + k * n;
            for (std::size_t j = 0; j < n; ++j) {
                c_row[j] += aik * b_row[j];
            }
        }
    }
}

struct RowDistribution {
    std::vector<int> counts;
    std::vector<int> offsets;

    RowDistribution(int n, int processes) : counts(processes), offsets(processes) {
        int offset = 0;
        for (int rank = 0; rank < processes; ++rank) {
            const int rows = n / processes + (rank < n % processes);
            counts[rank] = rows * n;
            offsets[rank] = offset;
            offset += counts[rank];
        }
    }
};

int run(int argc, char* argv[], int rank, int processes) {
    if (argc < 5 || argc > 6) {
        throw std::runtime_error(
            std::string("использование: ") + argv[0] + " A.txt B.txt C.txt seq|mpi [ПОВТОРЫ]");
    }
    const std::string mode = argv[4];
    if (mode != "seq" && mode != "mpi") {
        throw std::runtime_error("режим должен быть seq или mpi");
    }
    const bool sequential = mode == "seq";
    if (sequential && processes != 1) {
        throw std::runtime_error("режим seq требует один процесс");
    }
    const int repeats = argc == 6 ? positive_int(argv[5]) : 1;

    Matrix a, b, c;
    int n = 0;
    if (rank == 0) {
        a = read_matrix(argv[1]);
        b = read_matrix(argv[2]);
        if (a.n != b.n) {
            throw std::runtime_error("размеры матриц не совпадают");
        }
        n = a.n;
        c = Matrix(a.n);
        std::cout << "method,n,processes,run,time_s,gflops\n" << std::setprecision(12);
    }
    if (!sequential) {
        MPI_Bcast(&n, 1, MPI_INT, 0, MPI_COMM_WORLD);
        if (rank != 0) {
            b = Matrix(n);
        }
    }

    // Older MPI headers use non-const pointers for collective inputs.
    RowDistribution distribution(n, processes);
    const int local_count = distribution.counts[rank];
    std::vector<double> local_a(sequential ? 0 : local_count);
    std::vector<double> local_c(sequential ? 0 : local_count);

    for (int repeat = 0; repeat < repeats; ++repeat) {
        double seconds = 0.0;
        if (sequential) {
            const double start = MPI_Wtime();
            multiply_rows(a.data.data(), b.data.data(), c.data.data(), n, n);
            seconds = MPI_Wtime() - start;
        } else {
            MPI_Barrier(MPI_COMM_WORLD);
            const double start = MPI_Wtime();
            MPI_Bcast(b.data.data(), n * n, MPI_DOUBLE, 0, MPI_COMM_WORLD);
            MPI_Scatterv(a.data.data(), distribution.counts.data(), distribution.offsets.data(),
                         MPI_DOUBLE, local_a.data(), local_count, MPI_DOUBLE, 0, MPI_COMM_WORLD);
            multiply_rows(local_a.data(), b.data.data(), local_c.data(), n, local_count / n);
            MPI_Gatherv(local_c.data(), local_count, MPI_DOUBLE, c.data.data(),
                        distribution.counts.data(), distribution.offsets.data(), MPI_DOUBLE,
                        0, MPI_COMM_WORLD);
            double elapsed = MPI_Wtime() - start;
            MPI_Reduce(&elapsed, &seconds, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);
        }
        if (rank == 0) {
            const double gflops = seconds > 0.0 ? 2.0 * n * n * n / seconds / 1e9 : 0.0;
            std::cout << mode << ',' << n << ',' << processes << ',' << repeat + 1 << ','
                      << seconds << ',' << gflops << '\n';
        }
    }
    if (rank == 0) {
        write_matrix(argv[3], c);
    }
    return 0;
}

}  // namespace

int main(int argc, char* argv[]) {
    MPI_Init(&argc, &argv);
    int rank = 0, processes = 0;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &processes);
    try {
        const int result = run(argc, argv, rank, processes);
        MPI_Finalize();
        return result;
    } catch (const std::exception& error) {
        std::cerr << "Ошибка MPI (процесс " << rank << "): " << error.what() << '\n';
        MPI_Abort(MPI_COMM_WORLD, 1);
        return 1;
    }
}
