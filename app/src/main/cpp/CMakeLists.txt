cmake_minimum_required(VERSION 3.22.1)
project("grandaudio" LANGUAGES CXX)

find_package(oboe REQUIRED CONFIG)

add_library(grandaudio SHARED
    jni_bridge.cpp
    dsp/Effects.cpp
    dsp/GrandTuneModule.cpp
    engine/WavIo.cpp
    engine/AudioTrack.cpp
    engine/AudioEngine.cpp
)

target_include_directories(grandaudio PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

find_library(log-lib log)

target_link_libraries(grandaudio
    oboe::oboe
    ${log-lib}
    android
)
