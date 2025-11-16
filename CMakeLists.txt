cmake_minimum_required(VERSION 3.10)
project(COMP_3980_assign3 C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR})

add_executable(fsized
        write_read.c
        fsized.c)

add_executable(fsize
        write_read.c
        fsize.c)