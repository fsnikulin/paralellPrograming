export module matrix;

import std;

// Квадратная матрица N x N, хранится построчно в одном непрерывном массиве.
export struct Matrix {
    std::size_t n = 0;
    std::vector<double> data;

    Matrix() = default;
    explicit Matrix(std::size_t size) : n(size), data(size * size, 0.0) {}

    double& operator()(std::size_t i, std::size_t j) { return data[i * n + j]; }
    double operator()(std::size_t i, std::size_t j) const { return data[i * n + j]; }
};

namespace {

struct FileCloser {
    void operator()(std::FILE* f) const { std::fclose(f); }
};

using File = std::unique_ptr<std::FILE, FileCloser>;

File open_file(const std::string& path, const char* mode) {
    File f(std::fopen(path.c_str(), mode));
    if (!f) {
        throw std::runtime_error("не удалось открыть файл: " + path);
    }
    return f;
}

}  // namespace

// Формат файла: в первой строке N, далее N строк по N чисел.
export Matrix read_matrix(const std::string& path) {
    File f = open_file(path, "r");

    long n = 0;
    if (std::fscanf(f.get(), "%ld", &n) != 1 || n <= 0) {
        throw std::runtime_error("некорректный размер матрицы в файле: " + path);
    }

    Matrix m(static_cast<std::size_t>(n));
    for (double& x : m.data) {
        if (std::fscanf(f.get(), "%lf", &x) != 1) {
            throw std::runtime_error("в файле не хватает элементов: " + path);
        }
    }
    return m;
}

export void write_matrix(const std::string& path, const Matrix& m) {
    File f = open_file(path, "w");

    std::println(f.get(), "{}", m.n);
    for (std::size_t i = 0; i < m.n; ++i) {
        for (std::size_t j = 0; j < m.n; ++j) {
            // {} печатает double в кратчайшем виде без потери точности
            std::print(f.get(), "{}{}", m(i, j), j + 1 < m.n ? ' ' : '\n');
        }
    }
}
