cmake_minimum_required(VERSION 3.16)
project(TCPclient)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 自动处理MOC UIC RCC
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra") # 开启编译警告

# 查找qt包
find_package(Qt6 COMPONENTS Quick Qml Network REQUIRED)

add_executable(client
  src/main.cpp
  src/chat_client.cpp
  src/chat_client.h
  qml.qrc # 将资源文件也加入编译目标
)

# 链接qt6
target_link_libraries(client PRIVATE Qt6::Quick Qt6::Qml Qt6::Network)