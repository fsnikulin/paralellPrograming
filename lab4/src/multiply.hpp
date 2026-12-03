#pragma once

#include <cstddef>

struct CudaTiming {
    double kernel_seconds;
    double total_seconds;
};

CudaTiming multiply_cuda(const double* a, const double* b, double* c, std::size_t n,
                         int tile);
