cmake_minimum_required(VERSION 3.31)
project(untitled1)

set(CMAKE_CXX_STANDARD 11)

# 设置Windows特定的编译选项
if(WIN32)
    # 链接Winsock2库
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -D_WINSOCK_DEPRECATED_NO_WARNINGS")
    link_libraries(ws2_32)
endif()

# 添加可执行文件
add_executable(server server.cpp)
add_executable(client client.cpp
        client.cpp)

# 设置输出目录
set_target_properties(server PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
        OUTPUT_NAME server
)

set_target_properties(client PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
        OUTPUT_NAME client
)

# 安装目标（可选）
install(TARGETS server client
        RUNTIME DESTINATION bin
)
