cmake_minimum_required(VERSION 4.3)

# `import std` в CMake 4.4 всё ещё экспериментальный и включается этим UUID.
# UUID зависит от версии CMake; должен быть задан до project().
set(CMAKE_EXPERIMENTAL_CXX_IMPORT_STD "f35a9ac6-8463-4d38-8eec-5d6008153e7d")

project(matmul LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_MODULE_STD ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

add_executable(matmul)
target_sources(matmul
    PRIVATE
        src/main.cpp
    PRIVATE FILE_SET CXX_MODULES FILES
        src/matrix.cppm
        src/multiply.cppm
)
target_compile_options(matmul PRIVATE -Wall -Wextra)

find_package(OpenMP REQUIRED COMPONENTS CXX)
target_link_libraries(matmul PRIVATE OpenMP::OpenMP_CXX)
