cmake_minimum_required(VERSION 3.28)
project(code_ZERO C)

set(CMAKE_C_STANDARD 11)

add_executable(code_ZERO alloc.c
        alloc.h)
