cmake_minimum_required(VERSION 3.16)
project(jpeg_like_codec LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(jpeg_like
    src/main.cpp
    src/Image.cpp
    src/DCT.cpp
    src/Codec.cpp
    src/Metrics.cpp
)

target_include_directories(jpeg_like PRIVATE include)

if (MSVC)
    target_compile_options(jpeg_like PRIVATE /W4)
else()
    target_compile_options(jpeg_like PRIVATE -Wall -Wextra -Wpedantic)
endif()
