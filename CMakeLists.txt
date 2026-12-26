cmake_minimum_required(VERSION 3.15)
project(Maxxigma)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

set(IMGUI_DIR ${CMAKE_CURRENT_SOURCE_DIR}/external/imgui)
set(PLUGIN_SDK_DIR ${CMAKE_CURRENT_SOURCE_DIR}/external/plugin-sdk)

set(IMGUI_SOURCES
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_dx9.cpp
    ${IMGUI_DIR}/backends/imgui_impl_win32.cpp
)

add_library(Maxxigma SHARED
    src/Maxxigma.cpp
    src/kiero.cpp
    ${IMGUI_SOURCES}
    ${PLUGIN_SDK_DIR}/safetyhook/safetyhook.cpp
    ${PLUGIN_SDK_DIR}/safetyhook/Zydis.c
)
target_include_directories(Maxxigma PRIVATE
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
    ${PLUGIN_SDK_DIR}/safetyhook
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
set_target_properties(Maxxigma PROPERTIES
    OUTPUT_NAME "Maxxigma"
    SUFFIX ".asi"
    PREFIX ""
)
target_compile_definitions(Maxxigma PRIVATE NOMINMAX)
target_link_libraries(Maxxigma PRIVATE
    d3d9
    d3dx9
    dwmapi
    ntdll
    shell32
)
target_link_options(Maxxigma PRIVATE -static)

