cmake_minimum_required(VERSION 3.10)

project(shorten-int-serialization VERSION 0.1)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)

find_package(doctest CONFIG REQUIRED)

include_directories(include)
file(GLOB_RECURSE SOURCES "src/*.cpp")
add_executable(test ${SOURCES})

target_link_libraries(test PRIVATE doctest::doctest)