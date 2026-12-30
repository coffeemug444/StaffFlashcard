include(FetchContent)
FetchContent_Declare(doctest
    GIT_REPOSITORY https://github.com/doctest/doctest.git
    GIT_TAG v2.5.3
    GIT_SHALLOW ON
    EXCLUDE_FROM_ALL
    SYSTEM)
FetchContent_MakeAvailable(doctest)

add_executable(flashcard_tests
    attackDetectorTests.cpp
    fingeringTests.cpp
    followerTests.cpp
    inputGainTests.cpp
    main.cpp
    musicTests.cpp
    musicXmlTests.cpp
    pieceSessionTests.cpp
    noteDetectorTests.cpp
    noteLayoutTests.cpp
    pitchTests.cpp
    practiceHistoryTests.cpp
    practiceSelectionTests.cpp
    practiceSessionTests.cpp
    progressTests.cpp
    recordingTests.cpp
    savedFilesTests.cpp
    sessionListenerTests.cpp
    settingsTests.cpp
    windowStreamTests.cpp)
target_link_libraries(flashcard_tests PRIVATE flashcard_core doctest::doctest)
if(EMSCRIPTEN)
    target_link_options(flashcard_tests PRIVATE -sENVIRONMENT=node -sNODERAWFS=1 -sEXIT_RUNTIME=1)
endif()

target_compile_definitions(flashcard_tests PRIVATE
    SAMPLE_DIRECTORY="${CMAKE_CURRENT_SOURCE_DIR}/samples")

add_test(NAME flashcard_tests COMMAND flashcard_tests)

# Real playing, followed through its piece. The recordings are large and are
# not in the repository; without them this is skipped. See checkRecordings.cmake.
add_test(NAME follower_recordings
    COMMAND ${CMAKE_COMMAND}
        -DTOOL=$<TARGET_FILE:follow-recording>
        "-DRUNNER=${CMAKE_CROSSCOMPILING_EMULATOR}"
        -DDIR=${CMAKE_CURRENT_SOURCE_DIR}/recordings
        -P ${CMAKE_CURRENT_SOURCE_DIR}/checkRecordings.cmake)
set_tests_properties(follower_recordings PROPERTIES
    SKIP_REGULAR_EXPRESSION "No recordings in")
