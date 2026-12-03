#include <omp.h>

import std;
import matrix;
import multiply;

namespace {

int positive_int(std::string_view value) {
    int result = 0;
    const auto end = value.data() + value.size();
    const auto parsed = std::from_chars(value.data(), end, result);
    if (parsed.ec != std::errc{} || parsed.ptr != end || result <= 0) {
        throw std::runtime_error("ожидалось положительное целое число: " + std::string(value));
    }
    return result;
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc < 5 || argc > 6) {
        std::println(std::cerr, "Использование: {} A.txt B.txt C.txt seq|ПОТОКИ [ПОВТОРЫ]", argv[0]);
        return 1;
    }

    try {
        const bool sequential = std::string_view(argv[4]) == "seq";
        const int threads = sequential ? 1 : positive_int(argv[4]);
        const int repeats = argc == 6 ? positive_int(argv[5]) : 1;
        const Matrix a = read_matrix(argv[1]);
        const Matrix b = read_matrix(argv[2]);
        if (a.n != b.n) {
            throw std::runtime_error("размеры матриц не совпадают");
        }

        omp_set_dynamic(0);
        std::println("method,n,threads,actual_threads,run,time_s,gflops");
        for (int run = 0; run < repeats; ++run) {
            int actual_threads = 1;
            const auto start = std::chrono::steady_clock::now();
            const Matrix c = sequential ? multiply_seq(a, b)
                                        : multiply_omp(a, b, threads, actual_threads);
            const auto finish = std::chrono::steady_clock::now();
            const double seconds = std::chrono::duration<double>(finish - start).count();
            const double gflops = seconds > 0 ? 2.0 * a.n * a.n * a.n / seconds / 1e9 : 0.0;
            if (run == repeats - 1) {
                write_matrix(argv[3], c);
            }
            std::println("{},{},{},{},{},{},{}", sequential ? "seq" : "omp", a.n,
                         threads, actual_threads, run + 1, seconds, gflops);
        }
    } catch (const std::exception& e) {
        std::println(std::cerr, "Ошибка: {}", e.what());
        return 1;
    }
}
