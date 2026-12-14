cmake_minimum_required(VERSION 3.20)
project(ValCheat LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(ValCheat src/main.cpp)

target_link_libraries(ValCheat user32 gdi32 psapi)
