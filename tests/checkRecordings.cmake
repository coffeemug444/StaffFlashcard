# Follows every recording in DIR with TOOL (follow-recording) and compares what
# it says with what it said when the follower was last found good.
#
# DIR holds one folder per piece: piece.musicxml, recordings of it being played
# (.wav, or .raw as the app writes them with STAFF_RECORD), and for each
# recording a .expected file with the output of `follow-recording --all`.
# With -DUPDATE=ON the .expected files are written instead of compared: do that
# after a change to the follower that was checked by reading the new output.
# RUNNER is what runs TOOL, if it cannot run by itself: Node, for the web build.

file(GLOB pieces "${DIR}/*/piece.musicxml")
set(checked 0)
set(failed "")
foreach(piece IN LISTS pieces)
    get_filename_component(folder "${piece}" DIRECTORY)
    file(GLOB recordings "${folder}/*.wav" "${folder}/*.raw")
    foreach(recording IN LISTS recordings)
        get_filename_component(name "${recording}" NAME_WE)
        set(expected "${folder}/${name}.expected")
        execute_process(
            COMMAND ${RUNNER} "${TOOL}" --all "${piece}" "${recording}"
            OUTPUT_VARIABLE output
            RESULT_VARIABLE result)
        if(NOT result EQUAL 0)
            list(APPEND failed "${recording}: follow-recording failed")
        elseif(UPDATE)
            file(WRITE "${expected}" "${output}")
            message(STATUS "Wrote ${expected}")
        elseif(NOT EXISTS "${expected}")
            list(APPEND failed "${recording}: no ${name}.expected; run with -DUPDATE=ON")
        else()
            file(READ "${expected}" wanted)
            if(NOT output STREQUAL wanted)
                file(WRITE "${folder}/${name}.actual" "${output}")
                list(APPEND failed
                    "${recording}: follows differently; compare ${name}.expected with ${name}.actual")
            else()
                file(REMOVE "${folder}/${name}.actual")
            endif()
        endif()
        math(EXPR checked "${checked} + 1")
    endforeach()
endforeach()

if(checked EQUAL 0)
    message(STATUS "No recordings in ${DIR}")
endif()
if(failed)
    string(REPLACE ";" "\n  " failed "${failed}")
    message(FATAL_ERROR "The follower changed:\n  ${failed}")
endif()
message(STATUS "Followed ${checked} recordings as before")
