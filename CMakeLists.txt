cmake_minimum_required(VERSION 3.22)
project(jade_bedrock LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(jade_bedrock SHARED
    src/main.cpp
    src/hooks.cpp
    src/jade_hud.cpp
)

target_include_directories(jade_bedrock PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

find_library(LOG_LIB log)
find_library(ANDROID_LIB android)

target_link_libraries(jade_bedrock PRIVATE
    ${LOG_LIB}
    ${ANDROID_LIB}
    dl
)
