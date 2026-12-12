cmake_minimum_required(VERSION 3.20)

project(catPiler)

set(CMAKE_CXX_STANDARD 20)

add_executable(catpp
        src/main.cpp
        src/parser.hpp
        src/generation.hpp
        src/tokenization.hpp
        src/arena.hpp)