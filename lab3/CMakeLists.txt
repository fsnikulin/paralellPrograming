cmake_minimum_required(VERSION 3.16)
project(matmul_mpi LANGUAGES CXX)

find_package(MPI REQUIRED COMPONENTS CXX)
add_executable(matmul src/main.cpp)
target_compile_features(matmul PRIVATE cxx_std_11)
target_link_libraries(matmul PRIVATE MPI::MPI_CXX)
