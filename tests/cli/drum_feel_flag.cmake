# MG-2072 cli.mgl_drum_feel_flag: `--drum-feel PERCENT` on `midigenesis mgl compile`. Exit code decides. Written, not run.
#   1. without the flag, and with 0, the file has the same bytes, and the project does not name the setting;
#   2. with 60 the file differs, two such compiles are equal, and the project stores "60";
#   3. 101 and a word are refused, and nothing is written.
#   4. the help says that the values are a convention, not measured.
#   cmake -DMG=<midigenesis> -DWORK=<scratch dir> -P drum_feel_flag.cmake
cmake_minimum_required(VERSION 3.25)

foreach(_v MG WORK)
    if(NOT ${_v})
        message(FATAL_ERROR "drum_feel_flag: pass -D${_v}=...")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
file(WRITE "${WORK}/song.mgl" [=[MGL 1
COMPOSITION "Made up"
KEY A_MINOR
TEMPO 96
METER 4/4
SECTION A 4 BARS
HARMONY main { Am | F | C | G }
TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2 }
TRACK DRUMS { ENGINE drums_rock; ROLE DRUMS }
]=])

function(compile name want)
    execute_process(COMMAND "${MG}" mgl compile "${WORK}/song.mgl" --out "${WORK}/${name}.mid" --project "${WORK}/${name}.mgproj" --seed 2 ${ARGN}
        OUTPUT_QUIET ERROR_QUIET RESULT_VARIABLE _rc)
    if(want STREQUAL "written" AND NOT _rc EQUAL 0)
        message(FATAL_ERROR "drum_feel_flag: ${name} exits ${_rc}, want 0")
    endif()
    if(want STREQUAL "refused" AND (_rc EQUAL 0 OR EXISTS "${WORK}/${name}.mid"))
        message(FATAL_ERROR "drum_feel_flag: ${name} was not refused (exit ${_rc})")
    endif()
endfunction()

compile(plain written)
compile(zero written --drum-feel 0)
compile(feel written --drum-feel 60)
compile(again written --drum-feel 60)
compile(large refused --drum-feel 101)
compile(word refused --drum-feel much)

foreach(_name IN ITEMS plain zero feel again)
    file(SHA256 "${WORK}/${_name}.mid" _sha_${_name})
    file(READ "${WORK}/${_name}.mgproj" _project)
    string(FIND "${_project}" "mgl.drum_feel" _at_${_name})
endforeach()
if(NOT _sha_plain STREQUAL _sha_zero OR NOT _at_plain EQUAL -1 OR NOT _at_zero EQUAL -1)
    message(FATAL_ERROR "drum_feel_flag: the default output changed or names the setting")
endif()
if(_sha_plain STREQUAL _sha_feel OR NOT _sha_feel STREQUAL _sha_again OR _at_feel EQUAL -1)
    message(FATAL_ERROR "drum_feel_flag: --drum-feel 60 does not change the file, is not repeatable or is not stored")
endif()
execute_process(COMMAND "${MG}" mgl OUTPUT_VARIABLE _help ERROR_VARIABLE _help_err)
string(FIND "${_help}${_help_err}" "Its values are a convention, not measured" _label)
if(_label EQUAL -1)
    message(FATAL_ERROR "drum_feel_flag: the help does not say where the values of --drum-feel come from")
endif()
message("mgl_drum_feel_flag: OK")
