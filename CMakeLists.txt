cmake_minimum_required(VERSION 3.15)
project(CollectiblesESP)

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

add_library(CollectiblesESP_Kiero SHARED
    src/CollectiblesESP_Kiero.cpp
    src/kiero.cpp
    ${IMGUI_SOURCES}
    ${PLUGIN_SDK_DIR}/safetyhook/safetyhook.cpp
    ${PLUGIN_SDK_DIR}/safetyhook/Zydis.c
)
target_include_directories(CollectiblesESP_Kiero PRIVATE
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
    ${PLUGIN_SDK_DIR}/safetyhook
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
set_target_properties(CollectiblesESP_Kiero PROPERTIES
    OUTPUT_NAME "CollectiblesESP_Kiero"
    SUFFIX ".asi"
    PREFIX ""
)
target_compile_definitions(CollectiblesESP_Kiero PRIVATE NOMINMAX)
target_link_libraries(CollectiblesESP_Kiero PRIVATE
    d3d9
    d3dx9
    dwmapi
    ntdll
    shell32
)
target_link_options(CollectiblesESP_Kiero PRIVATE -static)

# Simple test ASI to verify ASI Loader works
add_library(TestASI_Simple SHARED
    src/TestASI_Simple.cpp
)
set_target_properties(TestASI_Simple PROPERTIES
    OUTPUT_NAME "TestASI_Simple"
    SUFFIX ".asi"
    PREFIX ""
)
target_link_libraries(TestASI_Simple PRIVATE
    shell32
)
target_link_options(TestASI_Simple PRIVATE -static)
