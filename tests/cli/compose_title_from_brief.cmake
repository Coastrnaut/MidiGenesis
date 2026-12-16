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
compose(asked_over_stated --brief "a slow waltz titled \"Glass Harbour\"" --title "My Choice")
expect("${asked_over_stated}" "My Choice")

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

# A record with fields but no text is named after its genre, with a short mark.
# The record keeps its prompt field (the brief schema requires it, composer.brief.field) with no text in it.
file(WRITE "${DIR}/fields.json" "{\"schema\":\"mg.composer.brief/1\",\"prompt\":\"\",\"genre\":\"jazz\"}")
compose(fields --brief "${DIR}/fields.json")
if(NOT fields MATCHES "^Jazz [0-9a-f]+$")
    message(FATAL_ERROR "a brief without text gave the title '${fields}'")
endif()

# An empty brief and one that asks to imitate an artist are refused, and no file of the workspace changes.
function(workspace_state var)
    file(GLOB_RECURSE files LIST_DIRECTORIES false "${DIR}/song/*")
    list(SORT files)
    set(state "")
    foreach(f IN LISTS files)
        file(SHA256 "${f}" sum)
        string(APPEND state "${f} ${sum}\n")
    endforeach()
    set(${var} "${state}" PARENT_SCOPE)
endfunction()
workspace_state(before)
file(WRITE "${DIR}/empty.json" "{\"schema\":\"mg.composer.brief/1\",\"prompt\":\"\"}")
foreach(refused IN ITEMS "${DIR}/empty.json|composer.brief.empty" "a ballad in the style of someone|composer.brief.artist_reference")
    string(REPLACE "|" ";" refused "${refused}")
    list(GET refused 0 brief)
    list(GET refused 1 code)
    execute_process(COMMAND "${WS}" compose "${DIR}/song" --brief "${brief}" --form "A:4,B:4" --rounds 0
                    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 600)
    string(FIND "${out}${err}" "${code}" at)
    if(rc EQUAL 0 OR at EQUAL -1)
        message(FATAL_ERROR "'${brief}': exit ${rc}, expected a refusal with ${code}\n${out}\n${err}")
    endif()
endforeach()
workspace_state(after)
if(NOT before STREQUAL after)
    message(FATAL_ERROR "a refused brief changed the workspace:\n${before}\n${after}")
endif()

# Without any option the reference study is composed under its own name, whatever was composed before.
execute_process(COMMAND "${WS}" compose "${DIR}/song" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 600)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "compose without options exited ${rc}\n${err}")
endif()
string(FIND "${out}" "composed \"Five-minute seven-track study\" offline: 7 tracks" at)
if(at EQUAL -1)
    message(FATAL_ERROR "compose without options did not give the reference study:\n${out}")
endif()
message(STATUS "compose_title_from_brief: OK")
