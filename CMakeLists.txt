cmake_minimum_required(VERSION 4.5)

project(Staff_Flashcard LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

include(FetchContent)
FetchContent_Declare(SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 3.0.0
    GIT_SHALLOW ON
    EXCLUDE_FROM_ALL
    SYSTEM)
FetchContent_MakeAvailable(SFML)

FetchContent_Declare(
    fmt
    GIT_REPOSITORY https://github.com/fmtlib/fmt.git
    GIT_TAG 12.1.0
    GIT_SHALLOW ON
    EXCLUDE_FROM_ALL)
FetchContent_MakeAvailable(fmt)

add_executable(StaffFlashcard
    src/main.cpp
    src/audio/audioProcessor.cpp
    src/audio/audioSetup.cpp
    src/game/staff.cpp
    src/music/chords.cpp
    src/music/types.cpp
    src/ui/clickable.cpp
    src/ui/staffSetup.cpp)

if(MSVC)
    target_compile_options(StaffFlashcard PRIVATE /W4 /O2)
else()
    target_compile_options(StaffFlashcard PRIVATE -Wall -Wextra -Wpedantic -O3 -march=x86-64 -mtune=generic)
    if(NOT WIN32)
        target_compile_options(StaffFlashcard PRIVATE -pg)
    endif()
    if(MINGW)
        target_link_options(StaffFlashcard PRIVATE -static -static-libgcc -static-libstdc++)
    endif()
endif()

target_link_libraries(StaffFlashcard PRIVATE SFML::Graphics SFML::Window SFML::System SFML::Audio)
target_link_libraries(StaffFlashcard PRIVATE fmt::fmt)

if(WIN32)
    set_target_properties(StaffFlashcard PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

target_include_directories(StaffFlashcard PRIVATE ${CMAKE_SOURCE_DIR}/src)

configure_file("${CMAKE_SOURCE_DIR}/resource/font.ttf" "${CMAKE_BINARY_DIR}/bin/font.ttf" COPYONLY)
configure_file("${CMAKE_SOURCE_DIR}/resource/saved_device.dat" "${CMAKE_BINARY_DIR}/bin/saved_device.dat" COPYONLY)
