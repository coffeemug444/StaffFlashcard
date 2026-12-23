cmake_minimum_required(VERSION 3.28)

project(Staff_Flashcard LANGUAGES CXX)

# Single-configuration generators otherwise build without optimisation, which
# is too slow for the real-time audio analysis.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

include(CTest) # defines BUILD_TESTING (ON by default)
option(STAFF_PROFILING "Instrument the application for gprof" OFF)
option(STAFF_AUDIO_DEBUG "Log note detection to stderr" OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

include(FetchContent)

# The freetype bundled with SFML for Windows builds predates CMake 4.
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
FetchContent_Declare(SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 3.0.0
    GIT_SHALLOW ON
    EXCLUDE_FROM_ALL
    SYSTEM)
FetchContent_MakeAvailable(SFML)
unset(CMAKE_POLICY_VERSION_MINIMUM)

add_library(flashcard_options INTERFACE)
if(MSVC)
    target_compile_options(flashcard_options INTERFACE /W4)
else()
    target_compile_options(flashcard_options INTERFACE
        -Wall -Wextra -Wpedantic $<$<CONFIG:Release>:-O3> -march=x86-64 -mtune=generic)
    if(STAFF_PROFILING)
        target_compile_options(flashcard_options INTERFACE -pg)
        target_link_options(flashcard_options INTERFACE -pg)
    endif()
    if(MINGW)
        target_link_options(flashcard_options INTERFACE
            -static -static-libgcc -static-libstdc++)
    endif()
endif()

# Everything that needs neither a window nor an audio device. Keep SFML out of
# this library so that it stays testable.
add_library(flashcard_core STATIC
    src/audio/attackDetector.cpp
    src/audio/detectionChannel.cpp
    src/audio/noteDetector.cpp
    src/audio/pitch.cpp
    src/game/practiceHistory.cpp
    src/game/practiceSelection.cpp
    src/game/practiceSession.cpp
    src/game/progress.cpp
    src/game/sessionSummary.cpp
    src/game/settings.cpp
    src/music/chords.cpp
    src/music/fingering.cpp
    src/music/fretboard.cpp
    src/music/intervals.cpp
    src/music/musicXml.cpp
    src/music/note.cpp
    src/music/scales.cpp)
target_include_directories(flashcard_core PUBLIC ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(flashcard_core PUBLIC flashcard_options)
if(STAFF_AUDIO_DEBUG)
    target_compile_definitions(flashcard_core PUBLIC STAFF_AUDIO_DEBUG)
endif()

add_executable(StaffFlashcard
    src/main.cpp
    src/app.cpp
    src/audio/audioProcessor.cpp
    src/pieceImporter.cpp
    src/platform/appPaths.cpp
    src/platform/process.cpp
    src/ui/audioSetup.cpp
    src/ui/buttonGroup.cpp
    src/ui/clickable.cpp
    src/ui/fretboardView.cpp
    src/ui/homeScreen.cpp
    src/ui/practiceScreen.cpp
    src/ui/progressScreen.cpp
    src/ui/reactingNotes.cpp
    src/ui/shapes.cpp
    src/ui/staffSetup.cpp
    src/ui/staffView.cpp
    src/ui/summaryScreen.cpp
    src/ui/theme.cpp
    src/ui/tooltip.cpp
    src/ui/tunerScreen.cpp)
target_link_libraries(StaffFlashcard PRIVATE
    flashcard_core SFML::Graphics SFML::Window SFML::System SFML::Audio)

# Says what the app would make of a MusicXML file; used by tools/scan_to_piece.py.
add_executable(piece-info src/tools/pieceInfo.cpp)
target_link_libraries(piece-info PRIVATE flashcard_core)

# Follows a piece through a recording as the app would; for working on the detection.
add_executable(follow-recording src/tools/followRecording.cpp)
target_link_libraries(follow-recording PRIVATE flashcard_core)

if(WIN32)
    set_target_properties(StaffFlashcard PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

# The app's import button runs this.
configure_file("${CMAKE_SOURCE_DIR}/tools/scan_to_piece.py" "${CMAKE_BINARY_DIR}/bin/scan_to_piece.py" COPYONLY)
configure_file("${CMAKE_SOURCE_DIR}/resource/font.ttf" "${CMAKE_BINARY_DIR}/bin/font.ttf" COPYONLY)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
