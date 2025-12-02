cmake_minimum_required(VERSION 3.20)
project(NanoEx VERSION 0.1.0 LANGUAGES CXX)

# Set C++20 standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Export compile commands for tooling (clangd, etc.)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Compiler flags
set(CMAKE_CXX_FLAGS_DEBUG "-g -O0 -Wall -Wextra -Wpedantic")
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -march=native -DNDEBUG -Wall -Wextra")
set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "-O2 -g -march=native")

# Options
option(BUILD_TESTS "Build tests" ON)
option(BUILD_BENCHMARKS "Build benchmarks" ON)
option(ENABLE_ASAN "Enable AddressSanitizer" OFF)
option(ENABLE_TSAN "Enable ThreadSanitizer" OFF)

# Find packages using FetchContent
include(FetchContent)

# Boost (for ASIO and lockfree)
find_package(Boost 1.75 REQUIRED COMPONENTS system)

# nlohmann_json
FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
)

# spdlog
FetchContent_Declare(
    spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog.git
    GIT_TAG v1.13.0
)

# Google Test
if(BUILD_TESTS)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.15.2
    )
    # For Windows: Prevent overriding the parent project's compiler/linker settings
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    # Ensure GoogleTest uses the same C++ standard and build configuration
    set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
    set(gtest_build_samples OFF CACHE BOOL "" FORCE)
    set(gtest_build_tests OFF CACHE BOOL "" FORCE)
    set(gmock_build_tests OFF CACHE BOOL "" FORCE)
endif()

# Google Benchmark
if(BUILD_BENCHMARKS)
    FetchContent_Declare(
        benchmark
        GIT_REPOSITORY https://github.com/google/benchmark.git
        GIT_TAG v1.8.3
    )
    set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
endif()

FetchContent_MakeAvailable(nlohmann_json spdlog)
if(BUILD_TESTS)
    # Set C++ standard for GoogleTest before making it available
    set(CMAKE_CXX_STANDARD 20 CACHE STRING "" FORCE)
    FetchContent_MakeAvailable(googletest)
    enable_testing()
    # Ensure gtest uses the same C++ standard
    set_target_properties(gtest gtest_main gmock gmock_main PROPERTIES
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED ON
    )
endif()
if(BUILD_BENCHMARKS)
    FetchContent_MakeAvailable(benchmark)
endif()

# Include directories
include_directories(${PROJECT_SOURCE_DIR}/include)
include_directories(${Boost_INCLUDE_DIRS})

# Core library
add_library(nanoex_core STATIC
    src/utils/timestamp.cpp
    src/utils/logger.cpp
    src/feed/feed_handler.cpp
    src/orderbook/order_book.cpp
    src/recorder/event_recorder.cpp
    src/replay/replay_engine.cpp
    src/strategy/strategy_base.cpp
    src/strategy/market_maker.cpp
    src/risk/risk_manager.cpp
    src/execution/execution_simulator.cpp
)

target_link_libraries(nanoex_core
    PUBLIC
        Boost::system
        nlohmann_json::nlohmann_json
        spdlog::spdlog
    PRIVATE
        pthread
)

# Main executable
add_executable(nanoex src/main.cpp)
target_link_libraries(nanoex PRIVATE nanoex_core)

# Backtester executable
add_executable(nanoex_backtest src/backtest_main.cpp)
target_link_libraries(nanoex_backtest PRIVATE nanoex_core)

# Tests
if(BUILD_TESTS)
    add_subdirectory(tests)
endif()

# Benchmarks
if(BUILD_BENCHMARKS)
    add_subdirectory(benchmarks)
endif()

# Installation
install(TARGETS nanoex nanoex_backtest nanoex_core
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
)

install(DIRECTORY include/nanoex DESTINATION include)
