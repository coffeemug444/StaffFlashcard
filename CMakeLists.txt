cmake_minimum_required(VERSION 3.28)

project(Staff_Flashcard LANGUAGES CXX)

# Single-configuration generators otherwise build without optimisation, which
# is too slow for the real-time audio analysis.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

include(CTest) # defines BUILD_TESTING (ON by default)
option(STAFF_PROFILING "Instrument the native build for gprof" OFF)
option(STAFF_AUDIO_DEBUG "Log note detection to stderr" OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(flashcard_options INTERFACE)
if(MSVC)
    target_compile_options(flashcard_options INTERFACE /W4)
else()
    target_compile_options(flashcard_options INTERFACE
        -Wall -Wextra -Wpedantic $<$<CONFIG:Release>:-O3>)
    if(EMSCRIPTEN)
        target_compile_options(flashcard_options INTERFACE -fwasm-exceptions)
        target_link_options(flashcard_options INTERFACE
            -fwasm-exceptions -sALLOW_MEMORY_GROWTH=1 -sSTACK_SIZE=1MB)
    else()
        target_compile_options(flashcard_options INTERFACE -march=x86-64 -mtune=generic)
    endif()
    if(STAFF_PROFILING)
        target_compile_options(flashcard_options INTERFACE -pg)
        target_link_options(flashcard_options INTERFACE -pg)
    endif()
endif()

# Everything that needs neither a page nor an audio device. Keep the browser out
# of this library so that it stays testable.
add_library(flashcard_core STATIC
    src/audio/attackDetector.cpp
    src/audio/detectionChannel.cpp
    src/audio/inputGain.cpp
    src/audio/noteDetector.cpp
    src/audio/pitch.cpp
    src/audio/windowStream.cpp
    src/game/practiceHistory.cpp
    src/game/practiceSelection.cpp
    src/game/practiceSession.cpp
    src/game/progress.cpp
    src/game/sessionListener.cpp
    src/game/sessionSummary.cpp
    src/game/settings.cpp
    src/music/chords.cpp
    src/music/fingering.cpp
    src/music/fretboard.cpp
    src/music/intervals.cpp
    src/music/musicXml.cpp
    src/music/note.cpp
    src/music/noteLayout.cpp
    src/music/scales.cpp
    src/platform/savedFiles.cpp)
target_include_directories(flashcard_core PUBLIC ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(flashcard_core PUBLIC flashcard_options)
if(STAFF_AUDIO_DEBUG)
    target_compile_definitions(flashcard_core PUBLIC STAFF_AUDIO_DEBUG)
endif()

# Follows a piece through a recording; for working on the detection.
add_executable(follow-recording src/tools/followRecording.cpp)
target_link_libraries(follow-recording PRIVATE flashcard_core)
set_target_properties(follow-recording PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/tools)
if(EMSCRIPTEN)
    # Run by Node, with the files of this computer.
    target_link_options(follow-recording PRIVATE -sENVIRONMENT=node -sNODERAWFS=1 -sEXIT_RUNTIME=1)
endif()

if(EMSCRIPTEN)
    add_subdirectory(web)
endif()

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
