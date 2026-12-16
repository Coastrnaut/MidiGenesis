# MG-2234: `midigenesis analyze` says in the error output which track of a MIDI file became the bass; the normal output is unchanged.
# Usage: cmake -DEXE=<midigenesis> -DWRITER=<mg_core_tests> -DWORK=<folder> -P open_notes.cmake
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
file(MAKE_DIRECTORY "${WORK}")
execute_process(COMMAND "${WRITER}" song_open_check write_low_keys "${WORK}/low_keys.mid" RESULT_VARIABLE code)
if(NOT code EQUAL 0)
    message(FATAL_ERROR "open_notes: the MIDI file was not written")
endif()
execute_process(COMMAND "${EXE}" analyze "${WORK}/low_keys.mid" RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT code EQUAL 0)
    message(FATAL_ERROR "open_notes: analyze ended with ${code}: ${err}")
endif()
string(FIND "${err}" "note: track 'Keys low' plays one low note at a time" named)
string(FIND "${out}" "note: " mixed)
if(named EQUAL -1 OR NOT mixed EQUAL -1)
    message(FATAL_ERROR "open_notes: the note belongs in the error output: ${err}")
endif()
# The lane export opens the file in the same way and says so too.
file(REMOVE "${WORK}/lanes.mid")
execute_process(COMMAND "${EXE}" lanes export "${WORK}/low_keys.mid" --layout general-14 --out "${WORK}/lanes.mid"
    RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
string(FIND "${err}" "note: track 'Keys low' plays one low note at a time" named)
if(NOT code EQUAL 0 OR named EQUAL -1)
    message(FATAL_ERROR "open_notes: lanes export ended with ${code}: ${err}")
endif()
message(STATUS "open_notes: OK")
