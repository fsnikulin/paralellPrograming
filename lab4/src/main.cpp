#include "multiply.hpp"

#include <algorithm>
#include <charconv>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {

struct Matrix {
    std::size_t n;
    std::vector<double> data;
};

Matrix read_matrix(const char* path) {
    std::ifstream input(path);
    long long size = 0;
    const auto max_elements = std::vector<double>().max_size();
    if (!(input >> size) || size <= 0 ||
        static_cast<unsigned long long>(size) > max_elements / size) {
        throw std::runtime_error(std::string("некорректный размер матрицы: ") + path);
    }
    const auto n = static_cast<std::size_t>(size);
    Matrix matrix{n, std::vector<double>(n * n)};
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
    for (std::size_t row = 0; row < matrix.n; ++row) {
        for (std::size_t col = 0; col < matrix.n; ++col) {
            output << matrix.data[row * matrix.n + col] << (col + 1 == matrix.n ? '\n' : ' ');
        }
    }
    output.close();
}

void multiply_seq(const Matrix& a, const Matrix& b, Matrix& c) {
    const auto n = a.n;
    std::fill(c.data.begin(), c.data.end(), 0.0);
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t k = 0; k < n; ++k) {
            const double aik = a.data[i * n + k];
            for (std::size_t j = 0; j < n; ++j) {
                c.data[i * n + j] += aik * b.data[k * n + j];
            }
        }
    }
}

int positive_int(std::string_view value) {
    int result = 0;
    const auto end = value.data() + value.size();
    const auto parsed = std::from_chars(value.data(), end, result);
    if (parsed.ec != std::errc{} || parsed.ptr != end || result <= 0) {
        throw std::runtime_error("ожидалось положительное целое число: " + std::string(value));
    }
    return result;
}

CudaTiming run(const Matrix& a, const Matrix& b, Matrix& c, int tile) {
    if (tile == 0) {
        const auto start = std::chrono::steady_clock::now();
        multiply_seq(a, b, c);
        const auto finish = std::chrono::steady_clock::now();
        const double seconds = std::chrono::duration<double>(finish - start).count();
        return {seconds, seconds};
    }
#ifdef LAB4_HAS_CUDA
    return multiply_cuda(a.data.data(), b.data.data(), c.data.data(), a.n, tile);
#else
    throw std::runtime_error("CUDA отключена при сборке");
#endif
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 5 || argc > 6) {
        std::cerr << "Использование: " << argv[0] << " A.txt B.txt C.txt seq|8|16|32 [ПОВТОРЫ]\n";
        return 1;
    }

    try {
        const auto mode = std::string_view(argv[4]);
        const int tile = mode == "seq" ? 0 : positive_int(mode);
        if (tile != 0 && tile != 8 && tile != 16 && tile != 32) {
            throw std::runtime_error("допустимые размеры плитки: 8, 16, 32");
        }
#ifndef LAB4_HAS_CUDA
        if (tile != 0) {
            throw std::runtime_error("CUDA отключена при сборке");
        }
#endif
        const int repeats = argc == 6 ? positive_int(argv[5]) : 1;
        const Matrix a = read_matrix(argv[1]);
        const Matrix b = read_matrix(argv[2]);
        if (a.n != b.n) {
            throw std::runtime_error("размеры матриц не совпадают");
        }
        Matrix c{a.n, std::vector<double>(a.data.size())};

        if (tile != 0) {
            run(a, b, c, tile);  // Разогрев CUDA-контекста и ядра.
        }
        std::cout << "method,n,tile,run,compute_s,total_s\n" << std::setprecision(12);
        for (int repeat = 0; repeat < repeats; ++repeat) {
            const auto time = run(a, b, c, tile);
            std::cout << (tile == 0 ? "seq" : "cuda") << ',' << a.n << ',' << tile << ','
                      << repeat + 1 << ',' << time.kernel_seconds << ',' << time.total_seconds
                      << '\n';
        }
        write_matrix(argv[3], c);
    } catch (const std::exception& error) {
        std::cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
}
