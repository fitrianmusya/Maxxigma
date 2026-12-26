# CMake build script
# Usage: cmake -P scripts/build.cmake

# Set PATH to include MinGW32
set(ENV{PATH} "C:/msys64/mingw32/bin;C:/msys64/usr/bin;$ENV{PATH}")

# Get project root directory
get_filename_component(PROJECT_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)

message(STATUS "=== Collectibles ESP Build Script ===")
message(STATUS "")
message(STATUS "Project root: ${PROJECT_ROOT}")

# Check if build directory exists
if(NOT EXISTS "${PROJECT_ROOT}/build")
    message(STATUS "Build directory not found. Running CMake configure...")
    
    execute_process(
        COMMAND ${CMAKE_COMMAND} 
            -S "${PROJECT_ROOT}"
            -B "${PROJECT_ROOT}/build"
            -G Ninja
            -DCMAKE_TOOLCHAIN_FILE=mingw32-toolchain.cmake
        RESULT_VARIABLE CONFIG_RESULT
        OUTPUT_VARIABLE CONFIG_OUTPUT
        ERROR_VARIABLE CONFIG_ERROR
    )
    
    if(NOT CONFIG_RESULT EQUAL 0)
        message(FATAL_ERROR "CMake configuration failed!\n${CONFIG_ERROR}")
    endif()
    
    message(STATUS "${CONFIG_OUTPUT}")
    message(STATUS "")
endif()

# Build the project
message(STATUS "Building project...")

execute_process(
    COMMAND ${CMAKE_COMMAND} --build "${PROJECT_ROOT}/build"
    RESULT_VARIABLE BUILD_RESULT
    OUTPUT_VARIABLE BUILD_OUTPUT
    ERROR_VARIABLE BUILD_ERROR
)

message(STATUS "${BUILD_OUTPUT}")

if(BUILD_RESULT EQUAL 0)
    message(STATUS "")
    message(STATUS "=== Build Successful! ===")
    message(STATUS "Output: build/bin/CollectiblesESP_Kiero.asi")
    
    if(EXISTS "${PROJECT_ROOT}/build/bin/CollectiblesESP_Kiero.asi")
        file(SIZE "${PROJECT_ROOT}/build/bin/CollectiblesESP_Kiero.asi" FILE_SIZE)
        message(STATUS "File size: ${FILE_SIZE} bytes")
    endif()
else()
    message(FATAL_ERROR "=== Build Failed! ===\n${BUILD_ERROR}")
endif()
