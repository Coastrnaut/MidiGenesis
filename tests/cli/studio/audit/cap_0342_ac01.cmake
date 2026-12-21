cmake_minimum_required(VERSION 3.25)
# MG-1860 backlog.cap_0342.ac01_cover_remaining_studio_action_headle: the studio action audit names an existing studio
# command for every action that has one, and fails when a row is marked studio with no command or a planned row names a
# feature that has passed.
#   cmake -DMG_EXE=<midigenesis> -DMG_WS_EXE=<midigenesis_ws> -DRC_EXE=<mg_repo_check> -DROOT=<repo> -DWORK=<dir>
#         -P tests/cli/studio/audit/cap_0342_ac01.cmake
# 1. The real audit (committed inputs and generated files) exits 0 with 0 defects, and no generated row is planned with
#    MG-685 or MG-691 (both recorded pass).
# 2. A scratch root holds copies of the audit's read-only inputs (never the committed files) with two planted edits: a
#    planned row relabelled to a studio command the catalog does not have, and a planned row naming MG-691. The audit
#    must exit 1 and report unknown_command and planned_passed for those rows.
# Offline: local programs with --help only. Every failure stops at once with FATAL_ERROR; the OK line is the last line.
foreach(v MG_EXE MG_WS_EXE RC_EXE ROOT WORK)
    if(NOT DEFINED ${v} OR "${${v}}" STREQUAL "")
        message(FATAL_ERROR "cap_0342_ac01.cmake: -D${v}=... is required")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
set(inputs "${WORK}/inputs")
file(MAKE_DIRECTORY "${inputs}")

# The same help captures as tests/cli/studio/audit/studio_action_audit.cmake (--help exits 2 by design).
execute_process(COMMAND "${MG_EXE}" --help OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 60)
file(WRITE "${inputs}/midigenesis-help.txt" "${out}${err}")
execute_process(COMMAND "${MG_WS_EXE}" --help OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 60)
file(WRITE "${inputs}/midigenesis_ws-help.txt" "${out}${err}")
execute_process(COMMAND "${MG_WS_EXE}" studio --help --json RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 60)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "cap_0342 ac01: midigenesis_ws studio --help --json exited ${rc}: ${err}")
endif()
file(WRITE "${inputs}/studio-catalog.json" "${out}")

# 1. Real audit.
execute_process(COMMAND "${RC_EXE}" studio-action-audit --root "${ROOT}" --inputs "${inputs}"
    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 120)
if(NOT rc EQUAL 0 OR NOT out MATCHES "studio action audit: [0-9]+ rows .*, 0 defects")
    message(FATAL_ERROR "cap_0342 ac01: the real audit must pass with 0 defects (exit ${rc}):\n${out}${err}")
endif()
file(READ "${ROOT}/tests/resources/generated/reference/cli/studio-action-audit.json" audit)
foreach(id MG-685 MG-691)
    string(FIND "${audit}" "\"value\": \"${id}\"" at)
    if(NOT at EQUAL -1)
        message(FATAL_ERROR "cap_0342 ac01: the committed audit still has a planned row naming ${id}")
    endif()
endforeach()
message("cap_0342 ac01: real audit passes, no planned row names MG-685 or MG-691")

# 2. Planted scratch root.
set(scratch "${WORK}/root")
foreach(rel resources/ux/ia-catalogue.json tests/fixtures/mcp/interop/tools.catalog.txt docs/lab/round6/experiments-r6.md
            tests/cli/studio/audit/coverage-map.json .autonomy/ledger.json
            tests/resources/generated/reference/cli/studio-action-audit.json
            tests/resources/generated/reference/cli/studio-action-audit.md)
    get_filename_component(dir "${scratch}/${rel}" DIRECTORY)
    file(MAKE_DIRECTORY "${dir}")
    file(COPY_FILE "${ROOT}/${rel}" "${scratch}/${rel}")
endforeach()
set(map_file "${scratch}/tests/cli/studio/audit/coverage-map.json")
file(READ "${map_file}" map)
set(plant_command "\"midigenesis render\": \"planned:MG-3783\"")
set(plant_passed "\"midigenesis_ws album show\": \"planned:MG-3783\"")
foreach(p plant_command plant_passed)
    string(FIND "${map}" "${${p}}" at)
    if(at EQUAL -1)
        message(FATAL_ERROR "cap_0342 ac01: the map has no line ${${p}} to plant on")
    endif()
endforeach()
string(REPLACE "${plant_command}" "\"midigenesis render\": \"studio:render audio\"" map "${map}")
string(REPLACE "${plant_passed}" "\"midigenesis_ws album show\": \"planned:MG-691\"" map "${map}")
file(WRITE "${map_file}" "${map}")
execute_process(COMMAND "${RC_EXE}" studio-action-audit --root "${scratch}" --inputs "${inputs}"
    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 120)
if(NOT rc EQUAL 1)
    message(FATAL_ERROR "cap_0342 ac01: the planted audit must exit 1, got ${rc}:\n${out}${err}")
endif()
foreach(want "AUDIT unknown_command legacy midigenesis render: studio command 'render audio'"
             "AUDIT planned_passed legacy midigenesis_ws album show: 'MG-691' has passed")
    string(FIND "${out}" "${want}" at)
    if(at EQUAL -1)
        message(FATAL_ERROR "cap_0342 ac01: the planted audit did not report: ${want}\n${out}${err}")
    endif()
endforeach()
message("cap_0342 ac01: planted relabel without a command and planted passed feature both refused")
message("cap_0342 ac01: OK")
