cmake_minimum_required(VERSION 3.16)
project(TCPclient)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 自动处理MOC UIC RCC
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOCC ON)


# 查找qt包
find_package(Qt6 COMPONENTS Quick Qml Network REQUIRED)

add_executable(client
    src/main.cpp
    src/chat_client.cpp
    src/chat_client.h    
)

# 链接qt6
target_link_libraries(client PRIVATE Qt6::Quick Qt6::Qml Qt6::Network)