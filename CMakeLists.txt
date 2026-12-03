cmake_minimum_required(VERSION 3.16)
project(minidb CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_options(-Wall -Wextra)

add_executable(minidb src/main.cpp src/kvstore.cpp)