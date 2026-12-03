include(FetchContent)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.15.2
    SYSTEM
)
FetchContent_MakeAvailable(googletest)

include(GoogleTest)

add_executable(test_units
    test_units.cpp
)
target_link_libraries(test_units PRIVATE
    ew101::core
    ew101_warnings
    GTest::gtest_main
)
gtest_discover_tests(test_units)

add_executable(test_propagation
    test_propagation.cpp
)
target_link_libraries(test_propagation PRIVATE
    ew101::core
    ew101_warnings
    GTest::gtest_main
)
gtest_discover_tests(test_propagation)

add_executable(test_ew
    test_ew.cpp
)
target_link_libraries(test_ew PRIVATE
    ew101::core
    ew101_warnings
    GTest::gtest_main
)
gtest_discover_tests(test_ew)

add_executable(test_radar
    test_radar.cpp
)
target_link_libraries(test_radar PRIVATE
    ew101::core
    ew101_warnings
    GTest::gtest_main
)
gtest_discover_tests(test_radar)
