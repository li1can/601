cmake_minimum_required(VERSION 3.10)
project(MyProject)

# 生成编译命令数据库（修复 IntelliSense）
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# C++ 标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 1. 首先定义所有变量和配置
# 添加GeographicLib配置
set(GEOGRAPHICLIB_ROOT "E:/msys64/mingw64")
set(GEOGRAPHICLIB_INCLUDE_DIR "${GEOGRAPHICLIB_ROOT}/include")
set(GEOGRAPHICLIB_LIBRARY "${GEOGRAPHICLIB_ROOT}/lib/libGeographicLib.a")

# 添加Eigen3配置
set(EIGEN3_ROOT "${CMAKE_SOURCE_DIR}/eigen/eigen-3.4.0")
set(EIGEN3_INCLUDE_DIR "${EIGEN3_ROOT}")
set(EIGEN3_FOUND TRUE)

# 2. 设置所有源文件
set(SOURCE_FILES
    src/main.cpp
    src/PerceptionLayer.cpp
    src/PlanningLayer.cpp
    src/ManagementLayer.cpp
    src/JsonUtils.cpp
    src/KalmanFilter.cpp
    src/DataTypes.cpp
)

# 3. 添加可执行文件（必须在定义SOURCE_FILES之后）
add_executable(MyExecutable ${SOURCE_FILES})

# 4. 配置包含目录
target_include_directories(MyExecutable PRIVATE 
    ${CMAKE_SOURCE_DIR}/include      # 你的项目头文件
    ${EIGEN3_INCLUDE_DIR}            # Eigen头文件
    ${GEOGRAPHICLIB_INCLUDE_DIR}     # GeographicLib头文件
)

# 或者使用include_directories（影响所有目标）
# include_directories(
#     ${CMAKE_SOURCE_DIR}/include
#     ${EIGEN3_INCLUDE_DIR}
#     ${GEOGRAPHICLIB_INCLUDE_DIR}
# )

# 5. 链接库文件
target_link_libraries(MyExecutable PRIVATE 
    ${GEOGRAPHICLIB_LIBRARY}
)

# 6. 创建数据目录和复制文件
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/bin/data)
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/bin/data/output)

add_custom_command(TARGET MyExecutable POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/bin/data/output
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/data/scenario.json
        ${CMAKE_BINARY_DIR}/bin/data/
    COMMENT "Copying data files to output directory"
)