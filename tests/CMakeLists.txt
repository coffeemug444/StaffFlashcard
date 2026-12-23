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
    main.cpp
    musicTests.cpp
    musicXmlTests.cpp
    pieceSessionTests.cpp
    noteDetectorTests.cpp
    pitchTests.cpp
    practiceHistoryTests.cpp
    practiceSelectionTests.cpp
    practiceSessionTests.cpp
    progressTests.cpp
    recordingTests.cpp
    settingsTests.cpp)
target_link_libraries(flashcard_tests PRIVATE flashcard_core doctest::doctest)

target_compile_definitions(flashcard_tests PRIVATE
    SAMPLE_DIRECTORY="${CMAKE_CURRENT_SOURCE_DIR}/samples")

add_test(NAME flashcard_tests COMMAND flashcard_tests)
