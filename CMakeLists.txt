
cmake_minimum_required(VERSION 3.16)

project(PageForgeLite LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(pageforge_core
    src/buffer_pool.cpp
    src/lru.cpp
    src/clock.cpp
)

target_include_directories(pageforge_core PUBLIC include)

add_executable(sim src/main.cpp)

target_link_libraries(sim PRIVATE pageforge_core)

add_executable(index_sim src/index_sim.cpp)

target_link_libraries(index_sim PRIVATE pageforge_core)

include(CTest)

if(BUILD_TESTING)
    find_package(GTest REQUIRED)

    add_executable(unit_tests
        tests/test_buffer_pool.cpp
    )

    target_link_libraries(unit_tests PRIVATE
        pageforge_core
        GTest::gtest_main
    )

    include(GoogleTest)
    gtest_discover_tests(unit_tests)
endif()