# MG-3841 FR-004: the exit code of `midigenesis aliases --check-page FILE`: 0 for the page of the guide, 6 for a block that is
# not the generated one or has no marker lines, 3 for a file that is not there. A script that only reads the code depends on it.
# cmake -DEXE=<midigenesis> -DROOT=<source dir> -DDIR=<work dir> -P aliases_page_exit.cmake
cmake_minimum_required(VERSION 3.25)
foreach(case "0|${ROOT}/docs/guides/engines.md|" "6|${ROOT}/tests/cli/aliases_page/stale_row.md|aliases.page_stale"
             "6|${ROOT}/tests/cli/aliases_page/no_markers.md|aliases.page_markers" "3|${DIR}/no-such-page.md|error")
    string(REPLACE "|" ";" case "${case}")
    list(GET case 0 want)
    list(GET case 1 page)
    list(GET case 2 word)
    execute_process(COMMAND "${EXE}" aliases --check-page "${page}" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    set(at 0)
    if(NOT word STREQUAL "")  # with no word there is nothing to look for; string(FIND) of an empty one gave -1 on CI
        string(FIND "${err}" "${word}" at)
    endif()
    if(NOT rc STREQUAL want OR at EQUAL -1)
        message(FATAL_ERROR "${page}: exit ${rc}, expected ${want} with '${word}': ${out}${err}")
    endif()
endforeach()
message("cli.aliases_page_exit: OK")
