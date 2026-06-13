cmake_minimum_required(VERSION 3.10)
project(webrtc CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(include)

add_executable(webrtc src/main.cpp)

# Test module
add_executable(webrtc_test
    test/test_runner.cpp
    test/test_example.cpp
)
