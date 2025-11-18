cmake_minimum_required(VERSION 3.16)
project(ArrowExample)

set(CMAKE_CXX_STANDARD 17)

# 查找 Arrow 包
find_package(Arrow REQUIRED)
find_package(Parquet REQUIRED)  # 可选，如果需要 Parquet 功能

# 创建可执行文件
add_executable(arrow_example main.cpp)

# 链接 Arrow 库
target_link_libraries(arrow_example Arrow::arrow_shared)
target_link_libraries(arrow_example arrow_shared parquet_shared)

# 设置包含目录
target_include_directories(arrow_example PRIVATE ${ARROW_INCLUDE_DIR})

