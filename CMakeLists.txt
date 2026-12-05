cmake_minimum_required(VERSION 3.20)

project(catPiler)

set(CMAKE_CXX_STANDARD 20)

add_executable(cat src/main.cpp
        src/parser.hpp
        src/generation.hpp)