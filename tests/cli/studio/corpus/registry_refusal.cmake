# MG-1019 (Round 8 F07-2, R8F07-AC02 negative) cli.r8_corpus_registry_refusal: `studio corpus taxonomy` without
# --registry reads <root>/resources/mgl/diagnostics.json, and a malformed registry is refused with exit 5,
# studio.validation.corpus.registry and the file and reason, instead of an empty taxonomy. The planted corpus root
# (tests/fixtures/r7/corpus/planted, synthetic) is copied to WORK; its default source list is used and never named
# here. Three planted registries are refused; the repository's canonical registry is accepted. Never the holdout.
#   cmake -DWS=<midigenesis_ws> -DREPO=<repo> -DWORK=<dir> -P registry_refusal.cmake
cmake_minimum_required(VERSION 3.25)
foreach(_v WS REPO WORK)
    if(NOT ${_v})
        message(FATAL_ERROR "registry_refusal: pass -D${_v}=...")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
file(COPY "${REPO}/tests/fixtures/r7/corpus/planted/" DESTINATION "${WORK}/root")
set(R "${WORK}/root")
set(REG "${R}/resources/mgl/diagnostics.json")
set(bad "")
set(refused 0)
set(accepted 0)

function(taxonomy out_rc out_text)
    execute_process(COMMAND "${WS}" studio corpus taxonomy --root "${R}" --p1 none --json
                    OUTPUT_VARIABLE o ERROR_VARIABLE e RESULT_VARIABLE rc)
    set(${out_rc} "${rc}" PARENT_SCOPE)
    set(${out_text} "${o}" PARENT_SCOPE)
endfunction()

# name|registry text|expected message tail
set(cases
    "not-json|{ \"codes\": |diagnostics.json: not valid JSON"
    "no-codes|{\"schema\": \"x\", \"count\": 0}|diagnostics.json: no codes array"
    "no-code-string|{\"codes\": [{\"code\": \"mgl.parse.a\"}, {\"code\": 7}]}|diagnostics.json: codes[2] has no string code")
foreach(c IN LISTS cases)
    string(REPLACE "|" ";" c "${c}")
    list(GET c 0 name)
    list(GET c 1 text)
    list(GET c 2 tail)
    file(WRITE "${REG}" "${text}")
    taxonomy(rc o)
    string(JSON code ERROR_VARIABLE e1 GET "${o}" error code)
    string(JSON msg ERROR_VARIABLE e2 GET "${o}" error message)
    string(FIND "${msg}" "${tail}" at)
    if(rc EQUAL 5 AND code STREQUAL "studio.validation.corpus.registry" AND NOT at EQUAL -1)
        math(EXPR refused "${refused} + 1")
    else()
        list(APPEND bad "${name}: exit ${rc}, code ${code}, message ${msg}")
    endif()
endforeach()

file(COPY_FILE "${REPO}/resources/mgl/diagnostics.json" "${REG}")
taxonomy(rc o)
if(rc EQUAL 0)
    math(EXPR accepted "${accepted} + 1")
else()
    list(APPEND bad "canonical registry: exit ${rc}: ${o}")
endif()

if(bad)
    foreach(b IN LISTS bad)
        message(NOTICE "FAIL ${b}")
    endforeach()
    message(FATAL_ERROR "r8_corpus_registry_refusal: failed")
endif()
message(STATUS "r8_corpus_registry_refusal: OK (${refused}/3 malformed registries refused, ${accepted}/1 canonical registry accepted)")
