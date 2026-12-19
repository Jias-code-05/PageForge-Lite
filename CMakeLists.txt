
cmake_minimum_required(VERSION 3.16)

project(PageForgeLite LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(sim
    src/main.cpp
    src/buffer_pool.cpp
    src/lru.cpp
    src/clock.cpp
)

target_include_directories(sim PRIVATE include)
