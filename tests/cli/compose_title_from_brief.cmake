# MG-1399: `midigenesis_ws compose --brief` names the song after the brief: the title it states, else its first words; two
# different briefs get two titles, and no composed song carries the title of the reference study.
# cmake -DWS=<midigenesis_ws> -DDIR=<work dir> -P compose_title_from_brief.cmake
cmake_minimum_required(VERSION 3.25)
function(compose var)
    execute_process(COMMAND "${WS}" compose "${DIR}/song" ${ARGN} --form "A:4,B:4" --rounds 0 --json
                    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 600)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "exit ${rc}, expected 0: ${ARGN}\n${out}\n${err}")
    endif()
    string(JSON title GET "${out}" title)
    if(title MATCHES "Five-minute seven-track study" OR title STREQUAL "Untitled" OR title STREQUAL "")
        message(FATAL_ERROR "fixed title '${title}': ${ARGN}")
    endif()
    set(${var} "${title}" PARENT_SCOPE)
endfunction()
function(expect actual expected)
    if(NOT actual STREQUAL expected)
        message(FATAL_ERROR "title '${actual}', expected '${expected}'")
    endif()
endfunction()
file(REMOVE_RECURSE "${DIR}")
file(MAKE_DIRECTORY "${DIR}")
execute_process(COMMAND "${WS}" create "${DIR}/song" --title "Workspace" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE out)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "create exited ${rc}\n${out}")
endif()

compose(stated --brief "a slow waltz titled \"Glass Harbour\" in D minor")
expect("${stated}" "Glass Harbour")
compose(derived --brief "calm piano piece at 70 bpm.")
expect("${derived}" "Calm piano piece at 70 bpm")
compose(asked --brief "calm piano piece" --title "My Choice")
expect("${asked}" "My Choice")

# The structured record of a brief.
file(WRITE "${DIR}/brief.json" "{\"schema\":\"mg.composer.brief/1\",\"prompt\":\"rainy evening\",\"tempo\":84}")
compose(record --brief "${DIR}/brief.json")
expect("${record}" "Rainy evening")

# Two long briefs with the same beginning.
set(start "a bright folk dance for flute and guitar with a short answer in every")
compose(one --brief "${start} second bar")
compose(two --brief "${start} fourth bar")
if(one STREQUAL two)
    message(FATAL_ERROR "two briefs share the title '${one}'")
endif()

# Without a brief the preset gives the name.
compose(pop --preset pop)
expect("${pop}" "Pop song")

# --tempo outside the composer's limits is refused with the limits; the limits themselves are accepted.
foreach(tempo 39 201)
    execute_process(COMMAND "${WS}" compose "${DIR}/song" --brief "calm piano piece" --tempo ${tempo} --form "A:4,B:4" --rounds 0
                    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 600)
    string(FIND "${out}${err}" "--tempo must lie in 40..200 BPM" at)
    if(rc EQUAL 0 OR at EQUAL -1)
        message(FATAL_ERROR "--tempo ${tempo}: exit ${rc}, expected a refusal that names 40..200 BPM\n${out}\n${err}")
    endif()
endforeach()
compose(slowest --brief "calm piano piece" --tempo 40)
compose(fastest --brief "calm piano piece" --tempo 200)
message(STATUS "compose_title_from_brief: OK")
