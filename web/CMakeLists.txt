# The web version, built with Emscripten: the core as a WebAssembly module, and
# the page beside it. Everything the page needs ends up in this build folder,
# which can be served as it is.

add_executable(flashcard-web listener.cpp)
target_link_libraries(flashcard-web PRIVATE flashcard_core)
target_link_options(flashcard-web PRIVATE
    -lembind -sMODULARIZE=1 -sEXPORT_ES6=1 -sENVIRONMENT=web)
set_target_properties(flashcard-web PROPERTIES OUTPUT_NAME flashcard)

set(page_files index.html style.css microphoneTest.js microphone.js captureWorklet.js wav.js)
set(copied_files "")
foreach(file IN LISTS page_files)
    add_custom_command(
        OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/${file}
        COMMAND ${CMAKE_COMMAND} -E copy
            ${CMAKE_CURRENT_SOURCE_DIR}/${file} ${CMAKE_CURRENT_BINARY_DIR}/${file}
        DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/${file})
    list(APPEND copied_files ${CMAKE_CURRENT_BINARY_DIR}/${file})
endforeach()
add_custom_target(web-page ALL DEPENDS ${copied_files})
