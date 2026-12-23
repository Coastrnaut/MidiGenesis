cmake_minimum_required(VERSION 3.25)
# MG-2628 backlog.r8_355.ac02: `mgl decompile` of a plan compiled with a PICKUP writes PICKUP back (bar 0 is the pickup,
# no GAP_ filler section, no METER line for bar 0), from the project and from the MIDI file, and the decompiled plan
# compiles to the same notes, meters and tempos. The MG-665 shape (planted fault, DecompileOptions::readPickup off) has a
# GAP_ section and no PICKUP and is rejected here; the core check mgl.r6_decompile_overlap_lossless runs that fault.
# cmake -DEXE=<midigenesis> -DPLAN=<pickup.mgl> -DDIR=<work dir> -P mgl_decompile_pickup_mg2628.cmake
function(run expect)
    execute_process(COMMAND "${EXE}" ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT "${rc}" STREQUAL "${expect}")
        message(FATAL_ERROR "exit ${rc}, expected ${expect}: ${ARGN}\nstdout:\n${out}\nstderr:\n${err}")
    endif()
    set(ERR "${err}" PARENT_SCOPE)
endfunction()
function(read_plan file var)
    file(READ "${file}" text)
    string(REPLACE "\r" "" text "${text}")
    set(${var} "${text}" PARENT_SCOPE)
endfunction()
# The shape this feature requires: PICKUP 1/4, the 4/4 meter without AT BAR, no GAP_ section, patches from bar 0.
function(require_pickup text what)
    if(NOT text MATCHES "\nPICKUP 1/4\n")
        message(FATAL_ERROR "${what}: no PICKUP 1/4 line:\n${text}")
    endif()
    if(text MATCHES "\nSECTION GAP_" OR text MATCHES "\nMETER 1/4")
        message(FATAL_ERROR "${what}: the pickup came back as a METER bar with a GAP filler:\n${text}")
    endif()
    if(NOT text MATCHES "\nPATCH TRACK LEAD BARS 0\\.\\.4 \\{ NOTE G4 AT BAR 0 BEAT 4 LENGTH 1/8 VELOCITY 80;")
        message(FATAL_ERROR "${what}: the pickup notes are not in bar 0:\n${text}")
    endif()
    if(NOT text MATCHES "\nTEMPO 120 AT BAR 3\n")
        message(FATAL_ERROR "${what}: the tempo change is not at bar 3:\n${text}")
    endif()
endfunction()
file(REMOVE_RECURSE "${DIR}")
file(MAKE_DIRECTORY "${DIR}")
run(0 mgl compile "${PLAN}" --out "${DIR}/orig.mid" --project "${DIR}/orig.mgproj" --seed 5)

# From the project: sections keep their names and start at bar 1.
run(0 mgl decompile "${DIR}/orig.mgproj" --notes --out "${DIR}/proj.mgl")
read_plan("${DIR}/proj.mgl" proj)
require_pickup("${proj}" "project")
if(NOT proj MATCHES "\nSECTION A 2 BARS[^\n]*\nSECTION B 2 BARS" OR ERR MATCHES "section_fill")
    message(FATAL_ERROR "project: sections A and B expected with no filler:\n${proj}\n${ERR}")
endif()
run(0 mgl validate "${DIR}/proj.mgl")

# From the MIDI file.
run(0 mgl decompile "${DIR}/orig.mid" --notes --out "${DIR}/midi.mgl")
read_plan("${DIR}/midi.mgl" midi)
require_pickup("${midi}" "midi")

# Lossless: the decompiled plans compile to MIDI files whose decompile equals that of the original MIDI file (the same
# note events, meters and tempos; every note is listed in the plan text).
foreach(name proj midi)
    run(0 mgl compile "${DIR}/${name}.mgl" --out "${DIR}/${name}.mid" --seed 5)
    run(0 mgl decompile "${DIR}/${name}.mid" --notes --out "${DIR}/${name}.back.mgl")
    read_plan("${DIR}/${name}.back.mgl" back)
    if(NOT back STREQUAL midi)
        message(FATAL_ERROR "${name}: the recompiled MIDI differs from the original:\n--- original\n${midi}\n--- recompiled\n${back}")
    endif()
endforeach()
string(REGEX MATCHALL "NOTE [A-G]" notes "${midi}")
list(LENGTH notes n)
if(NOT n EQUAL 12)
    message(FATAL_ERROR "midi: expected 12 notes, got ${n}")
endif()
message(STATUS "backlog.r8_355.ac02: OK")
