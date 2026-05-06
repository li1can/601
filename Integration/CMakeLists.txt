cmake_minimum_required(VERSION 3.15)

# vcpkg toolchain support (must be before project())
if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE "E:/Business/cppEnv/vcpkg/scripts/buildsystems/vcpkg.cmake" CACHE STRING "")
endif()

# Use static triplet for single-DLL packaging
if(NOT DEFINED VCPKG_TARGET_TRIPLET)
    set(VCPKG_TARGET_TRIPLET "x64-windows-static" CACHE STRING "")
endif()

# Force static CRT globally before project() so all targets inherit it
cmake_policy(SET CMP0091 NEW)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project(WarSimulationDLL)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/utf-8)
endif()

# Eigen3 configuration (bundled with project, header-only)
set(EIGEN3_ROOT "${CMAKE_SOURCE_DIR}/../TaskAssignment/eigen/eigen-3.4.0")
set(EIGEN3_INCLUDE_DIR "${EIGEN3_ROOT}")

# Find external libraries (static versions from vcpkg)
find_package(GeographicLib CONFIG REQUIRED)

# Header search paths
include_directories(
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/../TaskAssignment/include
    ${CMAKE_SOURCE_DIR}/../FirepowerDecision
    ${CMAKE_SOURCE_DIR}/../RoutePlanning
    ${EIGEN3_INCLUDE_DIR}
)

# FirepowerDecision sources - simulating GCKontrol's -D macro renaming (spec 8.4)
add_library(FD_Module OBJECT
    ../FirepowerDecision/userCode.cpp
    ../FirepowerDecision/GeneticAlgorithmWTA.cpp
    ../FirepowerDecision/ParticleSwarmOptimization.cpp
)
target_compile_definitions(FD_Module PRIVATE
    InVar=FDInVar
    OutVar=FDOutVar
    ParVar=FDParVar
    SimVar=FDSimVar
    userInit=FDuserInit
    userDoStep=FDuserDoStep
)
target_include_directories(FD_Module PRIVATE
    ${CMAKE_SOURCE_DIR}/../FirepowerDecision
    ${EIGEN3_INCLUDE_DIR}
)

# RoutePlanning sources - simulating GCKontrol's -D macro renaming (spec 8.4)
add_library(RP_Module OBJECT
    ../RoutePlanning/userCode.cpp
)
target_compile_definitions(RP_Module PRIVATE
    InVar=RPInVar
    OutVar=RPOutVar
    ParVar=RPParVar
    SimVar=RPSimVar
    userInit=RPuserInit
    userDoStep=RPuserDoStep
)
target_include_directories(RP_Module PRIVATE
    ${CMAKE_SOURCE_DIR}/../RoutePlanning
    ${EIGEN3_INCLUDE_DIR}
)

set(TA_SOURCES
    ../TaskAssignment/src/PerceptionLayer.cpp
    ../TaskAssignment/src/PlanningLayer.cpp
    ../TaskAssignment/src/ManagementLayer.cpp
    ../TaskAssignment/src/JsonUtils.cpp
    ../TaskAssignment/src/KalmanFilter.cpp
    ../TaskAssignment/src/DataTypes.cpp
)

set(RP_FULL_SOURCES 
    ../RoutePlanning/sourceCode/src/RRTPlanner.cpp
    ../RoutePlanning/sourceCode/src/Plane.cpp
    ../RoutePlanning/sourceCode/src/MapManager.cpp
)

set(INTEGRATION_SOURCES
    src/IntegrationManager.cpp
    src/dll_api.cpp
)

# ============================================================
# Build target: WarSimulation DLL (SHARED library)
# ============================================================
add_library(WarSimulation SHARED
    ${INTEGRATION_SOURCES}
    $<TARGET_OBJECTS:FD_Module>
    $<TARGET_OBJECTS:RP_Module>
    ${TA_SOURCES}
    ${RP_FULL_SOURCES}
)

target_compile_definitions(WarSimulation PRIVATE BUILDING_WAR_SIMULATION_DLL)

target_link_libraries(WarSimulation PRIVATE 
    GeographicLib::GeographicLib
)

# ============================================================
# Build target: WarSimulation EXE (keep original executable)
# ============================================================
add_executable(WarSimulationExe
    src/main.cpp
    src/IntegrationManager.cpp
    $<TARGET_OBJECTS:FD_Module>
    $<TARGET_OBJECTS:RP_Module>
    ${TA_SOURCES}
    ${RP_FULL_SOURCES}
)

target_link_libraries(WarSimulationExe PRIVATE 
    GeographicLib::GeographicLib
)

# ============================================================
# Post-build: Copy DLL to output directory
# ============================================================
set(DLL_OUTPUT_DIR "${CMAKE_SOURCE_DIR}/../output")
add_custom_command(TARGET WarSimulation POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${DLL_OUTPUT_DIR}"
    COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_FILE:WarSimulation>" "${DLL_OUTPUT_DIR}/"
    COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_LINKER_FILE:WarSimulation>" "${DLL_OUTPUT_DIR}/"
    COMMAND ${CMAKE_COMMAND} -E copy "${CMAKE_SOURCE_DIR}/include/Integration_userCode.h" "${DLL_OUTPUT_DIR}/userCode.h"
    COMMENT "Copying WarSimulation.dll and headers to output directory"
)
