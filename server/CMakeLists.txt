cmake_minimum_required(VERSION 3.16)

project(TCPserver)

add_executable(server src/main.cpp)

# 设置c++标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)