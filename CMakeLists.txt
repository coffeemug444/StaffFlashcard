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

include(FetchContent)

if(NOT EMSCRIPTEN)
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
endif()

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

# Follows a piece through a recording as the app would; for working on the detection.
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
else()
    # The widgets that the screens are made of, with the theme and the helpers for
    # drawing. Of the rest it only knows the names of the themes (game/settings):
    # keep music and practice out of it.
    add_library(flashcard_ui STATIC
        src/platform/appPaths.cpp
        src/ui/buttonGroup.cpp
        src/ui/clickable.cpp
        src/ui/screen.cpp
        src/ui/shapes.cpp
        src/ui/theme.cpp
        src/ui/tooltip.cpp)
    target_link_libraries(flashcard_ui PUBLIC flashcard_core SFML::Graphics)

    add_executable(StaffFlashcard
        src/main.cpp
        src/app.cpp
        src/audio/audioProcessor.cpp
        src/pieceImporter.cpp
        src/pieceInfo.cpp
        src/pieceLibrary.cpp
        src/platform/process.cpp
        src/screens/audioSetup.cpp
        src/screens/homeScreen.cpp
        src/screens/pieceList.cpp
        src/screens/practiceScreen.cpp
        src/screens/progressScreen.cpp
        src/screens/staffSetup.cpp
        src/screens/summaryScreen.cpp
        src/screens/tunerScreen.cpp
        src/views/fretboardView.cpp
        src/views/glowTexture.cpp
        src/views/reactingNotes.cpp
        src/views/sheetLayout.cpp
        src/views/sheetView.cpp
        src/views/staffNotation.cpp
        src/views/staffView.cpp
        src/windowIcon.cpp)
    target_link_libraries(StaffFlashcard PRIVATE
        flashcard_ui flashcard_core SFML::Graphics SFML::Window SFML::System SFML::Audio)
    # Only the app and what it needs when it runs go to bin.
    set_target_properties(StaffFlashcard PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

    if(WIN32)
        set_target_properties(StaffFlashcard PROPERTIES WIN32_EXECUTABLE TRUE)
    endif()

    # The app's import button runs this.
    configure_file("${CMAKE_SOURCE_DIR}/tools/scan_to_piece.py" "${CMAKE_BINARY_DIR}/bin/scan_to_piece.py" COPYONLY)
    configure_file("${CMAKE_SOURCE_DIR}/resource/font.ttf" "${CMAKE_BINARY_DIR}/bin/font.ttf" COPYONLY)
endif()

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
