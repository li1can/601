cmake_minimum_required(VERSION 3.10)
project(RoutePlanning)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(ROUTE_PLANNING_CORE_SOURCES
    sourceCode/src/MapManager.cpp
    sourceCode/src/Plane.cpp
    sourceCode/src/RRTPlanner.cpp
)

add_library(RoutePlanningCore STATIC ${ROUTE_PLANNING_CORE_SOURCES})
target_include_directories(RoutePlanningCore PUBLIC "${CMAKE_SOURCE_DIR}/sourceCode/include")

option(ROUTEPLANNING_BUILD_VISUAL_DEMO "Build the RoutePlanning visualization demo" ON)

if(ROUTEPLANNING_BUILD_VISUAL_DEMO)
    find_package(OpenCV REQUIRED)

    add_executable(RoutePlanningDemo
        sourceCode/src/main.cpp
        sourceCode/src/Visualizer.cpp
    )

    target_include_directories(RoutePlanningDemo PRIVATE
        "${CMAKE_SOURCE_DIR}/sourceCode/include"
        ${OpenCV_INCLUDE_DIRS}
    )

    target_link_libraries(RoutePlanningDemo PRIVATE
        RoutePlanningCore
        ${OpenCV_LIBS}
    )
endif()
