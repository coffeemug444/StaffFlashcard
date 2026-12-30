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
    inputGainTests.cpp
    main.cpp
    musicTests.cpp
    noteDetectorTests.cpp
    noteLayoutTests.cpp
    pitchTests.cpp
    practiceHistoryTests.cpp
    practiceSelectionTests.cpp
    practiceSessionTests.cpp
    recordingTests.cpp
    savedDataTests.cpp
    sessionListenerTests.cpp
    settingsTests.cpp
    windowStreamTests.cpp)
target_link_libraries(flashcard_tests PRIVATE flashcard_core doctest::doctest)
# Run by Node, with the files of this computer.
target_link_options(flashcard_tests PRIVATE -sENVIRONMENT=node -sNODERAWFS=1 -sEXIT_RUNTIME=1)

target_compile_definitions(flashcard_tests PRIVATE
    SAMPLE_DIRECTORY="${CMAKE_CURRENT_SOURCE_DIR}/samples")

add_test(NAME flashcard_tests COMMAND flashcard_tests)
