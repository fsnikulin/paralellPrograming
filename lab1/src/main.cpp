import std;
import matrix;
import multiply;

namespace {

double flops_of(std::size_t n) { return 2.0 * n * n * n; }

double memory_mb_of(std::size_t n) { return 3.0 * n * n * sizeof(double) / (1024.0 * 1024.0); }

void append_stats(const std::string& path, std::size_t n, double seconds) {
    const bool need_header =
        !std::filesystem::exists(path) || std::filesystem::file_size(path) == 0;

    std::ofstream out(path, std::ios::app);
    if (!out) {
        throw std::runtime_error("не удалось открыть файл статистики: " + path);
    }

    const double gflops = seconds > 0 ? flops_of(n) / seconds / 1e9 : 0.0;
    if (need_header) {
        std::println(out, "method,n,time_s,flops,memory_mb,gflops");
    }
    std::println(out, "seq,{},{},{},{},{}", n, seconds, flops_of(n), memory_mb_of(n), gflops);
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc < 4 || argc > 5) {
        std::println(std::cerr, "Использование: {} A.txt B.txt C.txt [stats.csv]", argv[0]);
        return 1;
    }
    const std::string stats_path = argc == 5 ? argv[4] : "results/stats.csv";

    try {
        const Matrix a = read_matrix(argv[1]);
        const Matrix b = read_matrix(argv[2]);
        if (a.n != b.n) {
            std::println(std::cerr, "Ошибка: размеры матриц не совпадают ({} и {})", a.n, b.n);
            return 1;
        }

        // Замеряется только умножение, без чтения и записи файлов
        const auto start = std::chrono::steady_clock::now();
        const Matrix c = multiply_seq(a, b);
        const auto finish = std::chrono::steady_clock::now();
        const double seconds = std::chrono::duration<double>(finish - start).count();

        write_matrix(argv[3], c);
        append_stats(stats_path, a.n, seconds);

        std::println("Размер матрицы:     {} x {}", a.n, a.n);
        std::println("Объём задачи:       {:.3e} операций, {:.2f} МБ данных", flops_of(a.n),
                     memory_mb_of(a.n));
        std::println("Время умножения:    {:.6f} с", seconds);
        std::println("Производительность: {:.3f} GFLOPS",
                     seconds > 0 ? flops_of(a.n) / seconds / 1e9 : 0.0);
        std::println("Результат записан:  {}", argv[3]);
    } catch (const std::exception& e) {
        std::println(std::cerr, "Ошибка: {}", e.what());
        return 1;
    }
    return 0;
}
