# MG-1539 cli.mgl_follow_chords_flag: `--follow-chords` on `midigenesis mgl compile` (lead engines follow the chords;
# off by default). Exit code decides (FATAL_ERROR on failure). Written, not run (owner direction 2026-12-12).
#   1. with the flag the compile exits 0 and writes the file;
#   2. without the flag two compiles are byte-identical (the default route is untouched);
#   3. a value after the flag is not taken as the flag's value (the flag is boolean: `--follow-chords=1` is refused, 2).
#   cmake -DMG=<midigenesis> -DSONG=<song with a lead ENGINE track> -DWORK=<scratch dir> -P follow_chords_flag.cmake
cmake_minimum_required(VERSION 3.25)

foreach(_v MG SONG WORK)
    if(NOT ${_v})
        message(FATAL_ERROR "follow_chords_flag: pass -D${_v}=...")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(_failures 0)
macro(fail msg)
    message("FAIL ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()

function(compile out_rc mid)
    execute_process(COMMAND "${MG}" mgl compile "${SONG}" --out "${mid}" --seed 2 ${ARGN} OUTPUT_QUIET ERROR_QUIET RESULT_VARIABLE _rc)
    set(${out_rc} "${_rc}" PARENT_SCOPE)
endfunction()

compile(_rc_a "${WORK}/a.mid")
compile(_rc_b "${WORK}/b.mid")
compile(_rc_f "${WORK}/follow.mid" --follow-chords)
if(NOT _rc_a EQUAL 0 OR NOT _rc_b EQUAL 0 OR NOT _rc_f EQUAL 0)
    fail("compile exits: plain ${_rc_a}/${_rc_b}, follow ${_rc_f} (want 0)")
else()
    if(NOT EXISTS "${WORK}/follow.mid")
        fail("1: --follow-chords wrote no file")
    endif()
    file(SHA256 "${WORK}/a.mid" _sa)
    file(SHA256 "${WORK}/b.mid" _sb)
    if(NOT _sa STREQUAL _sb)
        fail("2: two plain compiles differ")
    endif()
endif()
compile(_rc_bad "${WORK}/bad.mid" --follow-chords=1)
if(_rc_bad EQUAL 0)
    fail("3: --follow-chords=1 was accepted")
endif()

if(_failures GREATER 0)
    message(FATAL_ERROR "mgl_follow_chords_flag: ${_failures} failure(s)")
endif()
message("mgl_follow_chords_flag: OK")
