# MG-694 (R6-206): driver of the studio action audit. Captures the public command lists of the programs (their own
# --help output and the studio catalog) into WORK, then runs `mg_repo_check studio-action-audit`, which reads files only.
#   cmake -DMG_EXE=<midigenesis> -DMG_WS_EXE=<midigenesis_ws> -DRC_EXE=<mg_repo_check> -DROOT=<repo> -DWORK=<dir>
#         [-DMODE=check|rows|write] -P tests/cli/studio/audit/studio_action_audit.cmake
# MODE check (default; governance.r6_studio_action_audit) regenerates and compares; rows (docs.r6_studio_action_audit)
# checks the committed audit's rows and counts; write rewrites tests/resources/generated/reference/cli/studio-action-audit.json and .md.
# Portable: execute_process only. Offline: local programs with --help only.
cmake_minimum_required(VERSION 3.25)
foreach(v MG_EXE MG_WS_EXE RC_EXE ROOT WORK)
    if(NOT DEFINED ${v} OR "${${v}}" STREQUAL "")
        message(FATAL_ERROR "studio_action_audit.cmake: -D${v}=... is required")
    endif()
endforeach()
if(NOT DEFINED MODE OR MODE STREQUAL "")
    set(MODE check)
endif()
file(MAKE_DIRECTORY "${WORK}")

# --help exits 2 (usage) by design; only its text matters.
execute_process(COMMAND "${MG_EXE}" --help OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 60)
file(WRITE "${WORK}/midigenesis-help.txt" "${out}${err}")
execute_process(COMMAND "${MG_WS_EXE}" --help OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 60)
file(WRITE "${WORK}/midigenesis_ws-help.txt" "${out}${err}")
execute_process(COMMAND "${MG_WS_EXE}" studio --help --json RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 60)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "midigenesis_ws studio --help --json exited ${rc}: ${err}")
endif()
file(WRITE "${WORK}/studio-catalog.json" "${out}")

set(extra "")
if(MODE STREQUAL "rows")
    set(extra --rows)
elseif(MODE STREQUAL "write")
    set(extra --write)
elseif(NOT MODE STREQUAL "check")
    message(FATAL_ERROR "studio_action_audit.cmake: MODE must be check, rows or write (got ${MODE})")
endif()
execute_process(COMMAND "${RC_EXE}" studio-action-audit --root "${ROOT}" --inputs "${WORK}" ${extra}
    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 120)
message("${out}${err}")
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "mg_repo_check studio-action-audit exited ${rc}")
endif()
