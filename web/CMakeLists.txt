# The web version, built with Emscripten: the core as a WebAssembly module, and
# the pages beside it. Everything they need ends up in this build folder, which
# can be served as it is.

add_executable(flashcard-web listener.cpp practice.cpp)
target_link_libraries(flashcard-web PRIVATE flashcard_core)
target_link_options(flashcard-web PRIVATE
    -lembind -sMODULARIZE=1 -sEXPORT_ES6=1 -sENVIRONMENT=web)
set_target_properties(flashcard-web PROPERTIES OUTPUT_NAME flashcard)

set(copied_files "")
function(copy_to_page source target)
    set(output ${CMAKE_CURRENT_BINARY_DIR}/${target})
    add_custom_command(
        OUTPUT ${output}
        COMMAND ${CMAKE_COMMAND} -E copy ${source} ${output}
        DEPENDS ${source})
    set(copied_files ${copied_files} ${output} PARENT_SCOPE)
endfunction()

foreach(file IN ITEMS
        app.js
        captureWorklet.js
        fonts/Edwin-Bold.woff2
        fonts/Edwin-LICENSE.txt
        fonts/Edwin-Roman.woff2
        index.html
        microphone.js
        microphoneTest.css
        microphoneTest.html
        microphoneTest.js
        neck.js
        staff.js
        style.css
        svg.js
        tuner.js
        wav.js)
    copy_to_page(${CMAKE_CURRENT_SOURCE_DIR}/${file} ${file})
endforeach()
copy_to_page(${CMAKE_SOURCE_DIR}/resource/font.ttf fonts/music.ttf)
add_custom_target(web-page ALL DEPENDS ${copied_files})
