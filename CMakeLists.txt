cmake_minimum_required(VERSION 3.16)
project(rtspClient VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIGURATION>")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIGURATION>")

add_subdirectory(extern/SDL)

include_directories(
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/extern/ffmpeg/include
    ${CMAKE_SOURCE_DIR}/extern/imgui/
    ${CMAKE_SOURCE_DIR}/extern/imgui/backends
)
link_directories(${CMAKE_SOURCE_DIR}/extern/ffmpeg/lib)

add_executable(${PROJECT_NAME} WIN32
    src/main.cpp
    src/stream.cpp
    extern/imgui/imgui.cpp
    extern/imgui/imgui_widgets.cpp
    extern/imgui/imgui_tables.cpp
    extern/imgui/imgui_draw.cpp
    extern/imgui/imgui_demo.cpp
    extern/imgui/backends/imgui_impl_sdl3.cpp
    extern/imgui/backends/imgui_impl_sdlrenderer3.cpp
)

target_sources(${PROJECT_NAME} PUBLIC
    src/main.cpp 
    src/stream.cpp
    extern/imgui/imgui.cpp
    extern/imgui/imgui_widgets.cpp
    extern/imgui/imgui_tables.cpp
    extern/imgui/imgui_draw.cpp
    extern/imgui/imgui_demo.cpp
)

target_link_libraries(${PROJECT_NAME} PUBLIC SDL3::SDL3 avformat avcodec avutil avdevice swscale)