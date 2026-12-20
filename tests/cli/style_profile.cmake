# MG-1440 cli.style_profile.from_own_midi: the core check writes three planted songs into WORK/own (90, 100, 110 BPM;
# two in E major, one in C major), then: without --declare-own-files the run is refused (exit 2) and no profile exists;
# with it the profile has tempo 90..110 (median 100), key E:major, the three files with their SHA-256 and the
# declaration; an empty folder is refused (exit 5); generate --style-profile takes tempo 100 and key E:major, and an
# explicit --tempo wins. cmake -DCORE_TESTS=<mg_core_tests> -DCLI=<midigenesis> -DWORK=<dir> -P style_profile.cmake
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/empty")
set(_failures 0)
macro(fail msg)
    message(STATUS "FAIL: ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()

execute_process(COMMAND "${CORE_TESTS}" style_profile_check "${WORK}" RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
if(NOT rc EQUAL 0 OR NOT o MATCHES "style_profile_check: OK")
    message(FATAL_ERROR "core check failed (${rc}): ${o} ${e}")
endif()

# 1. No declaration: refused before reading, nothing written.
execute_process(COMMAND "${CLI}" style-profile --from "${WORK}/own" --out "${WORK}/p0.json" RESULT_VARIABLE rc OUTPUT_QUIET ERROR_VARIABLE e)
if(NOT rc EQUAL 2 OR NOT e MATCHES "declare-own-files" OR EXISTS "${WORK}/p0.json")
    fail("without the declaration: exit ${rc}, profile exists: ${e}")
endif()

# 2. With the declaration: statistics, hashes, declaration.
execute_process(COMMAND "${CLI}" style-profile --from "${WORK}/own" --declare-own-files --out "${WORK}/profile.json"
                RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
if(NOT rc EQUAL 0 OR NOT o MATCHES "style profile: 3 files")
    fail("derive: exit ${rc}: ${o} ${e}")
else()
    file(READ "${WORK}/profile.json" p)
    string(JSON schema GET "${p}" schema)
    string(JSON decl GET "${p}" declaration)
    string(JSON tmin GET "${p}" defaults tempo_min)
    string(JSON tmax GET "${p}" defaults tempo_max)
    string(JSON tmed GET "${p}" defaults tempo)
    string(JSON key GET "${p}" defaults key)
    string(JSON n LENGTH "${p}" sources)
    if(NOT schema STREQUAL "midigenesis.style_profile/1" OR NOT decl MATCHES "declared that they own these files")
        fail("schema '${schema}' declaration '${decl}'")
    endif()
    if(NOT tmin EQUAL 90 OR NOT tmax EQUAL 110 OR NOT tmed EQUAL 100 OR NOT key STREQUAL "E:major")
        fail("defaults tempo ${tmin}..${tmax} median ${tmed}, key ${key}")
    endif()
    if(NOT n EQUAL 3)
        fail("${n} sources")
    endif()
    foreach(i 0 1 2)
        string(JSON f GET "${p}" sources ${i} file)
        string(JSON h GET "${p}" sources ${i} sha256)
        file(SHA256 "${WORK}/own/${f}" want)
        if(NOT h STREQUAL want)
            fail("hash of ${f}: ${h} != ${want}")
        endif()
    endforeach()
    if(p MATCHES "weights")
        string(JSON method GET "${p}" method)
        if(NOT method MATCHES "no weights are stored")
            fail("profile mentions weights outside the method text")
        endif()
    endif()
endif()

# 3. Empty folder: refused, nothing written.
execute_process(COMMAND "${CLI}" style-profile --from "${WORK}/empty" --declare-own-files --out "${WORK}/p1.json" RESULT_VARIABLE rc OUTPUT_QUIET ERROR_QUIET)
if(NOT rc EQUAL 5 OR EXISTS "${WORK}/p1.json")
    fail("empty folder exited ${rc}")
endif()

# 4. generate takes tempo and key from the profile; an explicit --tempo wins.
execute_process(COMMAND "${CLI}" generate --preset pop --seed 3 --bars 8 --style-profile "${WORK}/profile.json" --out "${WORK}/song.mid"
                RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
if(NOT rc EQUAL 0 OR NOT o MATCHES "style profile: tempo 100, key E:major")
    fail("generate with profile: exit ${rc}: ${o} ${e}")
else()
    execute_process(COMMAND "${CLI}" adherence "${WORK}/song.mid" --prompt "a song at 100 bpm" RESULT_VARIABLE rc OUTPUT_VARIABLE a ERROR_VARIABLE e)
    if(NOT rc EQUAL 0 OR NOT a MATCHES "\"actual\": \"100")
        fail("generated song tempo not 100: ${a} ${e}")
    endif()
endif()
execute_process(COMMAND "${CLI}" generate --preset pop --seed 3 --bars 8 --tempo 80 --style-profile "${WORK}/profile.json" --out "${WORK}/song2.mid"
                RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
if(NOT rc EQUAL 0 OR NOT o MATCHES "style profile: key E:major \\(from" OR o MATCHES "tempo 100")
    fail("explicit --tempo did not win: ${o} ${e}")
endif()

if(_failures GREATER 0)
    message(FATAL_ERROR "style_profile: ${_failures} failure(s)")
endif()
message("style_profile: OK")
