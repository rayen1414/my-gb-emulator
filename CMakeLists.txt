cmake_minimum_required(VERSION 3.16)
project(mygb CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_options(-Wall -Wextra -g3)

# Core library — everything except main and tests
add_library(gbcore STATIC
    bus/bus.cpp
    cpu/cpu.cpp
    debugger/debugger.cpp
    cpu/interupt.cpp
    timer/timer.cpp
    ppu/ppu.cpp
)
target_include_directories(gbcore PUBLIC ${CMAKE_SOURCE_DIR})

find_package(SDL2 REQUIRED)

# The emulator executable
add_executable(gbemu main.cpp)
target_link_libraries(gbemu PRIVATE gbcore SDL2::SDL2)   # ← both libs here

# Tests
enable_testing()
add_subdirectory(tests)