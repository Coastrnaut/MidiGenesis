cmake_minimum_required(VERSION 3.25)
# MG-1717 (CAP-0261). CASE ac01: every PLAN-reading `midigenesis mgl` command exits 4 (parse) on a plan that fails to
# lex (an unterminated string, mgl.lex.unterminated_string) and names that code; planted check: on the valid plan no command reports a lex code.
# CASE ac02: the offline prompt reader uses a preset its genre word names, or names the requested genre word and the
# preset used instead. Inputs: EXE, FX (tests/fixtures/mgl), DIR (scratch), CASE.
foreach(v EXE FX DIR CASE)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "backlog.cap_0261: ${v} is required")
    endif()
endforeach()
file(REMOVE_RECURSE "${DIR}")
file(MAKE_DIRECTORY "${DIR}")

if(CASE STREQUAL "ac01")
    set(good "${FX}/spec/good.mgl")
    set(spec "${FX}/spec/good.json")
    file(READ "${good}" text)
    set(bad "${DIR}/lex.mgl")
    string(REPLACE "COMPOSITION \"Planted evening\"" "COMPOSITION \"Planted evening" lexed "${text}")
    if(lexed STREQUAL text)
        message(FATAL_ERROR "backlog.cap_0261.ac01: could not plant the unterminated string")
    endif()
    file(WRITE "${bad}" "${lexed}")
    execute_process(COMMAND "${EXE}" mgl compile "${good}" --out "${DIR}/good.mid" --project "${DIR}/good.mgproj" RESULT_VARIABLE rc OUTPUT_QUIET ERROR_VARIABLE e)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "backlog.cap_0261.ac01: compiling the valid plan failed (${rc}): ${e}")
    endif()
    file(WRITE "${DIR}/patch.json" "{\"patches\": []}\n")
    set(proj "${DIR}/good.mgproj")
    # One command per entry; @P@ is the plan under test. Arguments are separated by | and never hold a semicolon.
    set(cmds
        "validate|@P@"
        "format|@P@"
        "diff|@P@|${good}"
        "compile|@P@|--out|${DIR}/x.mid"
        "inspect|@P@"
        "revision|@P@|${proj}"
        "patch|@P@|${proj}|${DIR}/patch.json|--dry-run"
        "fuzz|--seed|1|--iterations|5|@P@"
        "registers|@P@"
        "contrast|@P@"
        "effects|@P@"
        "spec|${spec}|--plan|@P@"
        "fill|@P@|${proj}|--track|KEYS|--before|VERSE1|--seed|1|--dry-run"
        "fix-preview|@P@")
    set(n 0)
    set(bad_list "")
    foreach(c IN LISTS cmds)
        string(REPLACE "@P@" "${bad}" c_bad "${c}")
        string(REPLACE "|" ";" args "${c_bad}")
        execute_process(COMMAND "${EXE}" mgl ${args} RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 300)
        string(REGEX MATCH "^[a-z-]+" name "${c}")
        if(NOT rc EQUAL 4 OR NOT e MATCHES "mgl\\.lex\\.unterminated_string")
            string(APPEND bad_list "\n  mgl ${name}: exit ${rc}: ${e}")
        else()
            math(EXPR n "${n} + 1")
        endif()
        # planted check: on the valid plan the same command must not report a lex failure
        string(REPLACE "@P@" "${good}" c_good "${c}")
        string(REPLACE "|" ";" gargs "${c_good}")
        execute_process(COMMAND "${EXE}" mgl ${gargs} RESULT_VARIABLE grc OUTPUT_QUIET ERROR_VARIABLE ge TIMEOUT 300)
        if(ge MATCHES "mgl\\.lex\\.")
            string(APPEND bad_list "\n  mgl ${name} on the valid plan: exit ${grc}: ${ge}")
        endif()
    endforeach()
    list(LENGTH cmds total)
    if(NOT bad_list STREQUAL "")
        message(FATAL_ERROR "backlog.cap_0261.ac01: ${n} of ${total} commands exit 4 on a lex failure:${bad_list}")
    endif()
    message(STATUS "backlog.cap_0261.ac01: OK (${n} of ${total} commands exit 4 on mgl.lex.unterminated_string; none on the valid plan)")
elseif(CASE STREQUAL "ac02")
    execute_process(COMMAND "${EXE}" generate --prompt "a techno song" --seed 1 --out "${DIR}/techno.mid"
        RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 300)
    if(NOT rc EQUAL 0 OR NOT "${o}${e}" MATCHES "preset techno" OR "${o}${e}" MATCHES "default preset")
        message(FATAL_ERROR "backlog.cap_0261.ac02: the requested genre techno was not used (exit ${rc}):\n${o}${e}")
    endif()
    execute_process(COMMAND "${EXE}" generate --prompt "a punk song" --seed 1 --out "${DIR}/punk.mid"
        RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 300)
    if(NOT rc EQUAL 0 OR NOT "${o}${e}" MATCHES "using the default preset [a-z_]+" OR NOT "${o}${e}" MATCHES "\"punk\" names no preset")
        message(FATAL_ERROR "backlog.cap_0261.ac02: the fallback notice does not name the requested genre and the preset used (exit ${rc}):\n${o}${e}")
    endif()
    message(STATUS "backlog.cap_0261.ac02: OK (techno used; punk named with the preset used instead)")
else()
    message(FATAL_ERROR "backlog.cap_0261: unknown CASE ${CASE}")
endif()
