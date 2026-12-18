cmake_minimum_required(VERSION 3.5)
project(Memory_Allocator)

set(CMAKE_CXX_STANDARD 23)

add_executable(Memory_Allocator main.cpp)
add_executable(allocator_benchmark benchmark.cpp)
