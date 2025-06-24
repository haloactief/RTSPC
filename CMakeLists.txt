cmake_minimum_required(VERSION 3.16)
project(rtspClient VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIGURATION>")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIGURATION>")

add_subdirectory(extern/SDL)

include_directories(${CMAKE_SOURCE_DIR}/include ${CMAKE_SOURCE_DIR}/extern/ffmpeg/include)
link_directories(${CMAKE_SOURCE_DIR}/extern/ffmpeg/lib)

add_executable(${PROJECT_NAME}
    src/main.cpp
    src/stream.cpp
)

target_sources(${PROJECT_NAME} PUBLIC src/main.cpp src/stream.cpp)

target_link_libraries(${PROJECT_NAME} PUBLIC SDL3::SDL3 avformat avcodec avutil avdevice swscale)