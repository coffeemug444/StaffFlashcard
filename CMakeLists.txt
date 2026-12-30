cmake_minimum_required(VERSION 3.28)

project(Staff_Flashcard LANGUAGES CXX)

if(NOT EMSCRIPTEN)
    message(FATAL_ERROR "This is a web app: configure it with emcmake cmake -S . -B build-web")
endif()

# Single-configuration generators otherwise build without optimisation, which
# is too slow for the real-time audio analysis.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

include(CTest) # defines BUILD_TESTING (ON by default)
option(STAFF_AUDIO_DEBUG "Log note detection to the console" OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Everything that needs neither a page nor an audio device. Keep the browser out
# of this library so that it stays testable.
add_library(flashcard_core STATIC
    src/audio/attackDetector.cpp
    src/audio/inputGain.cpp
    src/audio/noteDetector.cpp
    src/audio/pitch.cpp
    src/audio/windowStream.cpp
    src/game/practiceHistory.cpp
    src/game/practiceSelection.cpp
    src/game/practiceSession.cpp
    src/game/savedData.cpp
    src/game/sessionListener.cpp
    src/game/settings.cpp
    src/music/chords.cpp
    src/music/fretboard.cpp
    src/music/intervals.cpp
    src/music/note.cpp
    src/music/noteLayout.cpp
    src/music/scales.cpp)
target_include_directories(flashcard_core PUBLIC ${CMAKE_SOURCE_DIR}/src)
target_compile_options(flashcard_core PUBLIC
    -Wall -Wextra -Wpedantic $<$<CONFIG:Release>:-O3> -fwasm-exceptions)
target_link_options(flashcard_core PUBLIC
    -fwasm-exceptions -sALLOW_MEMORY_GROWTH=1 -sSTACK_SIZE=1MB)
if(STAFF_AUDIO_DEBUG)
    target_compile_definitions(flashcard_core PUBLIC STAFF_AUDIO_DEBUG)
endif()

add_subdirectory(web)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
