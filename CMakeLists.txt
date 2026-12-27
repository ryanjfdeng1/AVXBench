cmake_minimum_required(VERSION 3.20)
project(AVXBench VERSION 0.2.0 LANGUAGES C CXX)

include(FetchContent)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Keep the dependency lean: AVXBench uses the whisper C API directly.
set(WHISPER_BUILD_IS_DEV OFF CACHE BOOL "" FORCE)
set(WHISPER_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(WHISPER_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(WHISPER_BUILD_SERVER OFF CACHE BOOL "" FORCE)
set(WHISPER_CURL OFF CACHE BOOL "" FORCE)
set(WHISPER_SDL2 OFF CACHE BOOL "" FORCE)

if(APPLE)
    # whisper.cpp's ggml Metal backend is the GPU path on Apple Silicon.
    set(GGML_METAL ON CACHE BOOL "" FORCE)
else()
    set(GGML_METAL OFF CACHE BOOL "" FORCE)
endif()

FetchContent_Declare(
    whisper_cpp
    GIT_REPOSITORY https://github.com/ggml-org/whisper.cpp.git
    GIT_TAG v1.9.6
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(whisper_cpp)

# whisper.cpp sets a global runtime output directory for its own tools.
# Restore AVXBench's executable location to build/.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")

add_executable(avxbench
    src/main.cpp
    src/benchmark.cpp
    src/wav.cpp
)

target_include_directories(avxbench PRIVATE include)
target_link_libraries(avxbench PRIVATE whisper)

if(MSVC)
    target_compile_options(avxbench PRIVATE /W4 /permissive-)
else()
    target_compile_options(avxbench PRIVATE -Wall -Wextra -Wpedantic)
endif()

message(STATUS "AVXBench: whisper.cpp v1.9.6")
if(APPLE)
    message(STATUS "AVXBench: ggml Metal backend enabled (runtime availability must still be verified)")
endif()
