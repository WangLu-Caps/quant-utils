cmake_minimum_required(VERSION 3.16)
project(quant_utils VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# BUILD_TESTING option (default ON) + enable_testing()
include(CTest)

option(BUILD_BENCHMARK "Build the benchmark targets" ON)

# ---------------------------------------------------------------------------
# Domain library: indicators + engine. Contains no adapters (ADR-0002).
# ---------------------------------------------------------------------------
add_library(quant
    src/indicators.cpp
    src/engine.cpp
)
target_include_directories(quant PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

# Adapters live in a separate library (ADR-0002: the domain != adapters).
add_library(quant_adapters
    src/simulated_feed.cpp
    src/csv_feed.cpp
    src/console_sink.cpp
)
target_include_directories(quant_adapters PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(quant_adapters PUBLIC quant)

if(MSVC)
    target_compile_options(quant PRIVATE /W4)
    target_compile_options(quant_adapters PRIVATE /W4)
else()
    target_compile_options(quant PRIVATE -Wall -Wextra)
    target_compile_options(quant_adapters PRIVATE -Wall -Wextra)
endif()

# ---------------------------------------------------------------------------
# Architecture check (ADR-0002): the domain library must not depend on
# adapters. Runs on every build of the CLI executable.
# ---------------------------------------------------------------------------
add_custom_target(check-architecture
    COMMAND ${CMAKE_COMMAND}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/check_no_adapter_dep.cmake
    COMMENT "Verifying the domain does not depend on adapters (ADR-0002)"
    VERBATIM
)

# ---------------------------------------------------------------------------
# CLI executable: adapters + composition root. The only place where concrete
# adapters are named.
# ---------------------------------------------------------------------------
add_executable(quant_cli apps/main.cpp)
target_link_libraries(quant_cli PRIVATE quant quant_adapters)
add_dependencies(quant_cli check-architecture)

# ---------------------------------------------------------------------------
# Unit tests (GoogleTest)
# ---------------------------------------------------------------------------
if(BUILD_TESTING)
    include(FetchContent)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG        v1.14.0
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
    add_subdirectory(tests)
endif()

# ---------------------------------------------------------------------------
# Benchmarks (Google Benchmark)
# ---------------------------------------------------------------------------
if(BUILD_BENCHMARK)
    include(FetchContent)
    FetchContent_Declare(
        googlebenchmark
        GIT_REPOSITORY https://github.com/google/benchmark.git
        GIT_TAG        v1.8.3
    )
    set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googlebenchmark)
    add_subdirectory(benchmark)
endif()
