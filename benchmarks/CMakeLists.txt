# Benchmark executables
add_executable(bench_order_book bench_order_book.cpp)
target_link_libraries(bench_order_book
    PRIVATE
        nanoex_core
        benchmark::benchmark
)

add_executable(bench_feed_handler bench_feed_handler.cpp)
target_link_libraries(bench_feed_handler
    PRIVATE
        nanoex_core
        benchmark::benchmark
)

add_executable(bench_end_to_end bench_end_to_end.cpp)
target_link_libraries(bench_end_to_end
    PRIVATE
        nanoex_core
        benchmark::benchmark
)
