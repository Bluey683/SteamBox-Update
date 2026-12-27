cmake_minimum_required(VERSION 3.16)
project(SteamBoxPEInspector LANGUAGES CXX)

add_executable(pe-inspector main.cpp)
target_compile_features(pe-inspector PRIVATE cxx_std_17)

if(MSVC)
    target_compile_options(pe-inspector PRIVATE /W4 /permissive-)
else()
    target_compile_options(pe-inspector PRIVATE -Wall -Wextra -Wpedantic)
endif()
