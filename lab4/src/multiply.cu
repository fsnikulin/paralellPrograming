#include "multiply.hpp"

#include <cuda_runtime.h>

#include <chrono>
#include <stdexcept>
#include <string>

namespace {

void check(cudaError_t status, const char* operation) {
    if (status != cudaSuccess) {
        throw std::runtime_error(std::string(operation) + ": " + cudaGetErrorString(status));
    }
}

class DeviceBuffer {
public:
    explicit DeviceBuffer(std::size_t bytes) {
        check(cudaMalloc(reinterpret_cast<void**>(&data), bytes), "cudaMalloc");
    }
    ~DeviceBuffer() { cudaFree(data); }

    DeviceBuffer(const DeviceBuffer&) = delete;
    DeviceBuffer& operator=(const DeviceBuffer&) = delete;

    double* data = nullptr;
};

class Event {
public:
    Event() { check(cudaEventCreate(&handle), "cudaEventCreate"); }
    ~Event() { cudaEventDestroy(handle); }

    Event(const Event&) = delete;
    Event& operator=(const Event&) = delete;

    cudaEvent_t handle{};
};

template <int Tile>
__global__ void multiply_tiles(const double* a, const double* b, double* c, std::size_t n) {
    __shared__ double a_tile[Tile][Tile];
    __shared__ double b_tile[Tile][Tile];

    const auto row = static_cast<std::size_t>(blockIdx.y) * Tile + threadIdx.y;
    const auto col = static_cast<std::size_t>(blockIdx.x) * Tile + threadIdx.x;
    double sum = 0.0;

    for (std::size_t offset = 0; offset < n; offset += Tile) {
        const auto a_col = offset + threadIdx.x;
        const auto b_row = offset + threadIdx.y;
        a_tile[threadIdx.y][threadIdx.x] = row < n && a_col < n ? a[row * n + a_col] : 0.0;
        b_tile[threadIdx.y][threadIdx.x] = b_row < n && col < n ? b[b_row * n + col] : 0.0;
        __syncthreads();

        for (int k = 0; k < Tile; ++k) {
            sum += a_tile[threadIdx.y][k] * b_tile[k][threadIdx.x];
        }
        __syncthreads();
    }

    if (row < n && col < n) {
        c[row * n + col] = sum;
    }
}

template <int Tile>
void launch(const double* a, const double* b, double* c, std::size_t n) {
    const std::size_t blocks = (n - 1) / Tile + 1;
    // The CUDA grid has a limit of 65535 blocks in its Y dimension.
    if (blocks > 65535) {
        throw std::runtime_error("матрица выходит за пределы сетки CUDA");
    }
    const auto side = static_cast<unsigned>(blocks);
    multiply_tiles<Tile><<<dim3(side, side), dim3(Tile, Tile)>>>(a, b, c, n);
    check(cudaGetLastError(), "запуск ядра CUDA");
}

}  // namespace

CudaTiming multiply_cuda(const double* a, const double* b, double* c, std::size_t n, int tile) {
    using Clock = std::chrono::steady_clock;
    const auto start = Clock::now();
    const auto bytes = n * n * sizeof(double);
    DeviceBuffer da(bytes), db(bytes), dc(bytes);
    Event kernel_start, kernel_end;

    check(cudaMemcpy(da.data, a, bytes, cudaMemcpyHostToDevice), "копирование A на GPU");
    check(cudaMemcpy(db.data, b, bytes, cudaMemcpyHostToDevice), "копирование B на GPU");
    check(cudaEventRecord(kernel_start.handle), "cudaEventRecord");
    switch (tile) {
        case 8: launch<8>(da.data, db.data, dc.data, n); break;
        case 16: launch<16>(da.data, db.data, dc.data, n); break;
        case 32: launch<32>(da.data, db.data, dc.data, n); break;
        default: throw std::runtime_error("допустимые размеры плитки: 8, 16, 32");
    }
    check(cudaEventRecord(kernel_end.handle), "cudaEventRecord");
    check(cudaEventSynchronize(kernel_end.handle), "выполнение ядра CUDA");
    check(cudaMemcpy(c, dc.data, bytes, cudaMemcpyDeviceToHost), "копирование C с GPU");
    const auto finish = Clock::now();

    float kernel_ms = 0.0f;
    check(cudaEventElapsedTime(&kernel_ms, kernel_start.handle, kernel_end.handle),
          "cudaEventElapsedTime");
    return {kernel_ms / 1000.0, std::chrono::duration<double>(finish - start).count()};
}
