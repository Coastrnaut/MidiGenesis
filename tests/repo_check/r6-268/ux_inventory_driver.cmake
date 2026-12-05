# ux.inventory_drift driver (batch R6-268, MG-844; was the process part of scripts/ux_inventory.py).
# Runs the studio enumeration tool (mg_studio_tests ux_inventory) offscreen without the developer API key variable,
# then hands the live JSON files to `mg_repo_check ux-inventory`, which merges, renders and compares them.
#   cmake -DMODE=check|generate|screenshots -DTOOL=<mg_studio_tests> -DREPO_CHECK=<mg_repo_check>
#         -DROOT=<source dir> -DWORK=<scratch dir> [-DPLATFORMS=windows] -P ux_inventory_driver.cmake
# check and generate run the tool three times (live dialog discovery depends on event-loop timing; the dialog lists
# are united). screenshots runs it once per platform with --screenshots DIR --no-triggers (a person runs it on
# purpose; never a CTest). The tool exit is checked; a failing run prints "ERROR ux_inventory exit <code>: <output>".
cmake_minimum_required(VERSION 3.25)
foreach(var MODE TOOL REPO_CHECK ROOT WORK)
    if(NOT DEFINED ${var} OR "${${var}}" STREQUAL "")
        message(FATAL_ERROR "ux_inventory_driver: -D${var}=... is required")
    endif()
endforeach()
if(NOT DEFINED PLATFORMS)
    set(PLATFORMS windows)
endif()
unset(ENV{MIDIGENESIS_DEV_ANTHROPIC_API_KEY})
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

function(run_tool platform)
    set(ENV{QT_QPA_PLATFORM} "${platform}")
    execute_process(COMMAND "${TOOL}" ux_inventory ${ARGN}
                    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 300)
    if(NOT rc EQUAL 0)
        string(STRIP "${err}" err)
        string(STRIP "${out}" out)
        if(err STREQUAL "")
            set(err "${out}")
        endif()
        message("ERROR ux_inventory exit ${rc}: ${err}")
        cmake_language(EXIT 2)
    endif()
endfunction()

set(args "")
if(MODE STREQUAL "check" OR MODE STREQUAL "generate")
    foreach(i RANGE 0 2)
        run_tool(offscreen --json "${WORK}/live${i}.json")
        list(APPEND args --live "${WORK}/live${i}.json")
    endforeach()
elseif(MODE STREQUAL "screenshots")
    string(REPLACE "," ";" platforms "${PLATFORMS}")
    foreach(platform IN LISTS platforms)
        file(MAKE_DIRECTORY "${WORK}/${platform}")
        run_tool(${platform} --screenshots "${WORK}/${platform}" --no-triggers)
        list(APPEND args --stage "${WORK}/${platform}")
    endforeach()
else()
    message(FATAL_ERROR "ux_inventory_driver: MODE must be check, generate or screenshots")
endif()

execute_process(COMMAND "${REPO_CHECK}" ux-inventory --root "${ROOT}" ${MODE} ${args} RESULT_VARIABLE rc)
if(NOT rc EQUAL 0)
    cmake_language(EXIT ${rc})
endif()
