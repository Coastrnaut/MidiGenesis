# MG-4570: an mgl compile that ends without writing says that no file was written, and that a file under the --out name is
# the older one, unchanged. A compile that writes doesn't say it. The plan: bass_octave needs more than REGISTER C2..E2.
# Usage: cmake -DEXE=<midigenesis> -DWORK=<scratch dir> -P mgl_compile_no_file.cmake
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
function(plan name register)
    file(WRITE "${WORK}/${name}.mgl" "MGL 1
COMPOSITION \"Register study\"
KEY A_MINOR
TEMPO 96
METER 4/4
SECTION A 8 BARS { TYPE VERSE; ENERGY 0.4 }
SECTION B 8 BARS { TYPE CHORUS; ENERGY 0.7 }
HARMONY main { Am | F | C | G }
TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER ${register} }
TRACK KEYS { ENGINE comp_block; ROLE PIANO }
")
endfunction()
function(compile)
    execute_process(COMMAND "${EXE}" mgl compile ${ARGN} OUTPUT_VARIABLE reply ERROR_VARIABLE err RESULT_VARIABLE status)
    set(reply "${reply}" PARENT_SCOPE)
    set(err "${err}" PARENT_SCOPE)
    set(status "${status}" PARENT_SCOPE)
endfunction()
plan(good E1..E3)
plan(bad C2..E2)
set(song "${WORK}/song.mid")

# No file yet: the sentence, without the part about an older file.
compile("${WORK}/bad.mgl" --out "${song}")
if(status EQUAL 0 OR NOT err MATCHES "no file was written\n$" OR err MATCHES "older file" OR EXISTS "${song}")
    message(FATAL_ERROR "the bad plan without an older file: exit ${status}: ${err}${reply}")
endif()
set(failed ${status})

compile("${WORK}/good.mgl" --out "${song}")
if(NOT status EQUAL 0 OR err MATCHES "no file was written" OR NOT EXISTS "${song}")
    message(FATAL_ERROR "the good plan: exit ${status}: ${err}${reply}")
endif()
file(SHA256 "${song}" before)

compile("${WORK}/bad.mgl" --out "${song}")
file(SHA256 "${song}" after)
if(NOT status EQUAL failed OR NOT err MATCHES "no file was written; [^\n]*song\\.mid is the older file, unchanged\n$" OR NOT after STREQUAL before)
    message(FATAL_ERROR "the bad plan beside an older file: exit ${status}: ${err}${reply}")
endif()

# A wrong option ends before the compile; the sentence comes, too.
compile("${WORK}/good.mgl" --out "${song}" --seed x)
if(status EQUAL 0 OR NOT err MATCHES "is the older file, unchanged\n$")
    message(FATAL_ERROR "a wrong seed: exit ${status}: ${err}${reply}")
endif()
message("mgl_compile_no_file: OK")
