cmake_minimum_required(VERSION 3.16)
project(RailwaySorting LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Общие исходники (без main.cpp), чтобы их можно было линковать и в приложение, и в тесты
set(PROJECT_SOURCES
    sorting_hill.cpp
    sorting_operator.cpp
    sorting_reporter.cpp
)

# Приложение
add_executable(train
    main.cpp
    ${PROJECT_SOURCES}
)
target_include_directories(train PRIVATE .)

# --- GoogleTest ---
include(FetchContent)

FetchContent_Declare(googletest URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip)

FetchContent_MakeAvailable(googletest)

enable_testing()
include(GoogleTest)

# Тесты
add_executable(tests
    tests/sorting_hill_tests.cpp
    tests/train_tests.cpp
    tests/path_tests.cpp
    tests/reporter_tests.cpp
    ${PROJECT_SOURCES}
)
target_include_directories(tests PRIVATE .)
target_link_libraries(tests PRIVATE GTest::gtest_main)

gtest_discover_tests(tests)