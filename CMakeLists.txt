cmake_minimum_required(VERSION 3.16)
project(mygb CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_options(-Wall -Wextra -g3)

set(SOURCES
    main.cpp
    bus/bus.cpp
    cpu/cpu.cpp
    debugger/debugger.cpp
)

add_executable(gbemu ${SOURCES})