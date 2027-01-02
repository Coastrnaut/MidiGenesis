# MG-4570: an mgl compile that ends without writing says that no file was written, and that a file under the --out name is
# the older one, unchanged. A compile that writes doesn't say it. The plan: no melody joins an anchor on G4
# with one on C6 a beat later. A bass engine without room in its register is replaced with a warning, so that song is written.
# Usage: cmake -DEXE=<midigenesis> -DWORK=<scratch dir> -P mgl_compile_no_file.cmake
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
function(plan name register anchors)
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
TRACK LEAD { ENGINE contour_arch; ROLE LEAD; REGISTER C4..C6; IN A { ${anchors} } }
")
endfunction()
function(compile)
    execute_process(COMMAND "${EXE}" mgl compile ${ARGN} OUTPUT_VARIABLE reply ERROR_VARIABLE err RESULT_VARIABLE status)
    set(reply "${reply}" PARENT_SCOPE)
    set(err "${err}" PARENT_SCOPE)
    set(status "${status}" PARENT_SCOPE)
endfunction()
plan(good E1..E3 "ANCHOR G4 AT BAR 1 LENGTH 1/4")
plan(bad E1..E3 "ANCHOR G4 AT BAR 1 LENGTH 1/4; ANCHOR C6 AT BAR 1 BEAT 2 LENGTH 1/4")
plan(narrow C2..E2 "ANCHOR G4 AT BAR 1 LENGTH 1/4")
set(song "${WORK}/song.mid")

# No file yet: the sentence, without the part about an older file.
compile("${WORK}/bad.mgl" --out "${song}")
if(status EQUAL 0 OR NOT err MATCHES "engine_failed" OR NOT err MATCHES "no file was written\n$" OR err MATCHES "older file" OR EXISTS "${song}")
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

compile("${WORK}/narrow.mgl" --out "${WORK}/narrow.mid")
if(NOT status EQUAL 0 OR NOT err MATCHES "engine_fallback" OR err MATCHES "no file was written" OR NOT EXISTS "${WORK}/narrow.mid")
    message(FATAL_ERROR "the bass without room: exit ${status}: ${err}${reply}")
endif()

# A wrong option ends before the compile; the sentence comes, too.
compile("${WORK}/good.mgl" --out "${song}" --seed x)
if(status EQUAL 0 OR NOT err MATCHES "is the older file, unchanged\n$")
    message(FATAL_ERROR "a wrong seed: exit ${status}: ${err}${reply}")
endif()
# The same for an option that doesn't exist, before and behind --out, and for one without its value.
foreach(words "--out;${song};--bogus;1" "--bogus;1;--out;${song}" "--out;${song};--seed")
    compile("${WORK}/good.mgl" ${words})
    file(SHA256 "${song}" after)
    if(status EQUAL 0 OR NOT err MATCHES "error: (unknown option|option --seed needs a value)" OR NOT err MATCHES "no file was written; [^\n]*song\\.mid is the older file, unchanged\n$" OR NOT after STREQUAL before)
        message(FATAL_ERROR "${words}: exit ${status}: ${err}${reply}")
    endif()
endforeach()
compile("${WORK}/good.mgl" --out "${WORK}/none.mid" --bogus 1)
if(status EQUAL 0 OR NOT err MATCHES "no file was written\n$" OR err MATCHES "older file" OR EXISTS "${WORK}/none.mid")
    message(FATAL_ERROR "an unknown option without an older file: exit ${status}: ${err}${reply}")
endif()
message("mgl_compile_no_file: OK")
