# Unit tests
add_executable(unit_tests
    unit/test_order_book.cpp
    unit/test_risk_manager.cpp
    unit/test_execution_simulator.cpp
    unit/test_event_recorder.cpp
)

target_link_libraries(unit_tests
    PRIVATE
        nanoex_core
        GTest::gtest
        GTest::gtest_main
)

# Integration tests
add_executable(integration_tests
    integration/test_end_to_end.cpp
)

target_link_libraries(integration_tests
    PRIVATE
        nanoex_core
        GTest::gtest
        GTest::gtest_main
)

# Discover tests
include(GoogleTest)
gtest_discover_tests(unit_tests)
gtest_discover_tests(integration_tests)
