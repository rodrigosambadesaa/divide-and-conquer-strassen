cmake_minimum_required(VERSION 3.16)
project(strassen_bigint C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GMP REQUIRED IMPORTED_TARGET gmp)

add_library(strassen STATIC src/matrix.c src/strassen.c src/algorithms.c)
target_include_directories(strassen PUBLIC include)
target_link_libraries(strassen PUBLIC PkgConfig::GMP)
target_compile_options(strassen PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)

add_executable(strassen-benchmark src/benchmark.c)
target_link_libraries(strassen-benchmark PRIVATE strassen)
target_compile_options(strassen-benchmark PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)

add_executable(algorithm-comparison src/algorithm_comparison.c)
target_link_libraries(algorithm-comparison PRIVATE strassen)
target_compile_options(algorithm-comparison PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)

add_executable(strassen-tests tests/test_strassen.c)
target_link_libraries(strassen-tests PRIVATE strassen)
target_compile_options(strassen-tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)

enable_testing()
add_test(NAME strassen-tests COMMAND strassen-tests)
