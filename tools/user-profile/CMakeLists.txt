cmake_minimum_required(VERSION 3.20)
project(SteamBoxUserProfile LANGUAGES CXX)

add_library(steambox_user_profile STATIC
    UserProfile.cpp
    UserProfile.h
)

target_compile_features(steambox_user_profile PUBLIC cxx_std_20)
target_include_directories(steambox_user_profile PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

if(MSVC)
    target_compile_options(steambox_user_profile PRIVATE /W4 /permissive-)
else()
    target_compile_options(steambox_user_profile PRIVATE -Wall -Wextra -Wpedantic)
endif()
