export module multiply;

import std;
import matrix;

// Последовательное умножение C = A * B.
// Сюда же в следующих лабах добавляются параллельные версии
// (multiply_omp, multiply_mpi, ...) с той же сигнатурой.
export Matrix multiply_seq(const Matrix& a, const Matrix& b) {
    const std::size_t n = a.n;
    Matrix c(n);

    // Порядок циклов i-k-j: во внутреннем цикле обращения к b и c идут
    // подряд по памяти, что заметно быстрее классического i-j-k.
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t k = 0; k < n; ++k) {
            const double aik = a(i, k);
            for (std::size_t j = 0; j < n; ++j) {
                c(i, j) += aik * b(k, j);
            }
        }
    }
    return c;
}
