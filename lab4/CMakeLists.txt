cmake_minimum_required(VERSION 3.18)
project(matmul_cuda LANGUAGES CXX)

option(LAB4_ENABLE_CUDA "Build the NVIDIA CUDA backend" ON)
add_executable(matmul src/main.cpp)
target_compile_features(matmul PRIVATE cxx_std_17)

if(LAB4_ENABLE_CUDA)
    enable_language(CUDA)
    target_sources(matmul PRIVATE src/multiply.cu)
    target_compile_definitions(matmul PRIVATE LAB4_HAS_CUDA)
    set_target_properties(matmul PROPERTIES CUDA_STANDARD 17 CUDA_STANDARD_REQUIRED YES)
endif()
