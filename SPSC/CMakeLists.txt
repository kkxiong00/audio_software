cmake_minimum_required(VERSION 3.15)
project(AudioSPSC CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(audio_spsc_demo main.cpp SPSCAudioRingBuffer.h)
add_executable(audio_spsc_tests SPSCAudioRingBufferTests.cpp SPSCAudioRingBuffer.h)

# Ensure thread libraries are correctly linked on macOS
find_package(Threads REQUIRED)
target_link_libraries(audio_spsc_demo PRIVATE Threads::Threads)
target_link_libraries(audio_spsc_tests PRIVATE Threads::Threads)