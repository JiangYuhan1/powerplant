cmake_minimum_required(VERSION 3.10)
project(PowerPlantCoalSystem)

# 设置C++标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 添加源文件
set(SOURCES
    coal_silo_model.cpp
    main.cpp
)

# 添加头文件
set(HEADERS
    coal_silo_model.h
)

# 创建可执行文件
add_executable(powerplant_test ${SOURCES} ${HEADERS})

# 如果需要链接其他库，可以在这里添加
# target_link_libraries(powerplant_test PRIVATE some_library)