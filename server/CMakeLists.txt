cmake_minimum_required(VERSION 3.16)

project(TCPserver)

add_executable(server src/main.cpp)

target_include_directories(server PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

# 链接 pthread 库，这是使用 std::thread 和 std::mutex 所必需的
target_link_libraries(server PRIVATE pthread)

# 设置c++标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)