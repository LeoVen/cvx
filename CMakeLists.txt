cmake_minimum_required(VERSION 3.21)
project(cvx LANGUAGES C)
enable_testing()

find_package(Python3 REQUIRED COMPONENTS Interpreter)

option(CVX_SANITIZE "Build with ASan and UBSan" OFF)
if(CVX_SANITIZE)
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

option(CVX_COVERAGE "Build with coverage instrumentation" OFF)
if(CVX_COVERAGE)
    add_compile_options(--coverage -O0 -g)
    add_link_options(--coverage)
endif()

option(CVX_BENCH "Build for release or benchmarks" OFF)
if(CVX_BENCH)
    add_compile_options(-O3 -march=native -flto -DNDEBUG -fno-plt)
endif()

if(CVX_BENCH AND (CVX_SANITIZE OR CVX_COVERAGE))
    message(FATAL_ERROR "can't define both CVX_BENCH with CVX_SANITIZE or CVX_COVERAGE")
endif()

include(cmake/cvx.cmake)
add_subdirectory(tests)

option(CVX_EXAMPLES "Build the examples" OFF)
if(CVX_EXAMPLES)
    add_subdirectory(examples/alloc)
endif()

