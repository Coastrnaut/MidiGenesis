# MG-967 evidence runner: plants the inputs of one converted file into WORK (never into the tree), then runs the
# MG-966 mutation driver on evidence/<STEM>.mutation-cases.txt and writes evidence/<STEM>.mutation-log.txt.
#   cmake -DSTEM=<stem> -DROOT=<repo root> -DBIN=<folder of the built executables (mg_tool_standin)> -DPYTHON=<python> -DWORK=<scratch dir>
#         [-DCORE_TESTS=<mg_core_tests>] [-DQT_TESTS=<mg_qt_tests>] [-DQT_BIN=<Qt bin folder>] -P specs/967-.../evidence/mutation-run.cmake
cmake_minimum_required(VERSION 3.25)
foreach(_v STEM ROOT WORK PYTHON)
    if(NOT ${_v})
        message(FATAL_ERROR "mutation-run: pass -D${_v}=")
    endif()
endforeach()
set(EVIDENCE "${CMAKE_CURRENT_LIST_DIR}")
if(QT_BIN)
    # Qt runtime for the product programs (the CTest registrations set the same PATH and QT_PLUGIN_PATH).
    set(ENV{PATH} "${QT_BIN};$ENV{PATH}")
    set(ENV{QT_PLUGIN_PATH} "${QT_BIN}/../plugins")
endif()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

# A minimal planted repository root for the timeline scan.
function(plant_timeline_root name)
    set(_r "${WORK}/${name}")
    file(WRITE "${_r}/src/CMakeLists.txt" "set(MG_CORE_MODULES core midi timeline arrange)\n")
    file(WRITE "${_r}/include/midigenesis/timeline/ok.h" "// planted\n#pragma once\n#include <vector>\n")
    file(WRITE "${_r}/src/timeline/ok.cpp" "// planted\n#include \"midigenesis/timeline/ok.h\"\nint ok() { return 0; }\n")
endfunction()

if(STEM STREQUAL "timeline_readonly_check")
    foreach(_n clean include call def modules comment)
        plant_timeline_root(${_n})
    endforeach()
    file(WRITE "${WORK}/include/include/midigenesis/timeline/bad.h" "#pragma once\n#include <QWidget>\n")
    file(WRITE "${WORK}/call/src/timeline/bad.cpp" "#include <cstdio>\nvoid w() { FILE* f = fopen(\"x\", \"w\"); (void)f; }\n")
    file(WRITE "${WORK}/def/include/midigenesis/timeline/bad.h" "#pragma once\nJson toJson(const Timeline& t);\n")
    file(WRITE "${WORK}/modules/src/CMakeLists.txt" "set(MG_CORE_MODULES core midi arrange)\n")
    file(WRITE "${WORK}/comment/src/timeline/c.cpp"
         "// a comment naming saveProject( and #include <QWidget> is ignored\nint c() { return 1; } // fopen( here too\n")
    file(WRITE "${WORK}/empty/src/CMakeLists.txt" "set(MG_CORE_MODULES core timeline)\n")
endif()

if(STEM STREQUAL "test_baseline_tool")
    # Planted roots for the old harness, which finds its root from its own path (parents[2]): each gets a copy of the
    # script under tests/scripts, its tmpclean helper and the two documents (bl_nofix lacks the catalog fixtures).
    foreach(_n bl_full bl_nofix)
        set(_r "${WORK}/${_n}")
        file(MAKE_DIRECTORY "${_r}/tests/scripts" "${_r}/tests/r6/runner" "${_r}/docs/lab/engineering/benchmarks"
             "${_r}/docs/catalog")
        file(COPY_FILE "${ROOT}/tests/scripts/test_baseline_tool.py" "${_r}/tests/scripts/test_baseline_tool.py")
        file(COPY_FILE "${ROOT}/tests/r6/runner/tmpclean.py" "${_r}/tests/r6/runner/tmpclean.py")
        file(COPY_FILE "${ROOT}/docs/lab/engineering/benchmarks/round1-baseline.json"
             "${_r}/docs/lab/engineering/benchmarks/round1-baseline.json")
    endforeach()
    file(COPY_FILE "${ROOT}/docs/catalog/fixtures.json" "${WORK}/bl_full/docs/catalog/fixtures.json")
endif()

if(STEM STREQUAL "test_workspace_envelope")
    # A good dump from the real check program, then one planted dump per defect (each a copy of the good one).
    execute_process(COMMAND "${CORE_TESTS}" workspace_envelope_core_check "${WORK}/env_good" RESULT_VARIABLE _rc
                    OUTPUT_QUIET)
    if(NOT _rc EQUAL 0)
        message(FATAL_ERROR "mutation-run: workspace_envelope_core_check failed (${_rc})")
    endif()
    foreach(_n hash count json schema field plan canonical)
        file(COPY "${WORK}/env_good/" DESTINATION "${WORK}/env_${_n}")
    endforeach()
    file(GLOB _f "${WORK}/env_hash/score-*.bin")
    file(APPEND "${_f}" "x")                                                    # component bytes no longer match
    file(GLOB _f "${WORK}/env_count/envelope-*.bin")
    file(REMOVE ${_f})                                                         # no envelope component
    file(GLOB _f "${WORK}/env_json/envelope-*.bin")
    file(WRITE "${_f}" "not json")                                             # envelope is not JSON
    file(GLOB _f "${WORK}/env_field/locks-*.bin")
    file(REMOVE ${_f})                                                         # locks component missing
    foreach(_case schema plan canonical)
        file(GLOB _f "${WORK}/env_${_case}/envelope-*.bin")
        file(READ "${_f}" _t)
        if(_case STREQUAL "schema")
            string(REPLACE "mg.revision.envelope/1" "mg.revision.envelope/2" _t "${_t}")
        elseif(_case STREQUAL "plan")
            string(REPLACE "\"plan\":null" "\"plan\":\"0\"" _t "${_t}")     # plan hash with plan_state none
        else()
            string(REPLACE "{\"constraints\"" "{ \"constraints\"" _t "${_t}") # insignificant whitespace
        endif()
        file(WRITE "${_f}" "${_t}")
    endforeach()
endif()

if(STEM STREQUAL "test_reconcile_no_side_effects")
    # Planted repositories (git, one commit) with a copy of the old harness under tests/scripts (it finds its root from
    # its own path), the lint sources and a ledger; MG_REPO_CHECK_EXE points at mg_tool_standin in the cases.
    function(plant_rns name)
        set(_r "${WORK}/${name}")
        file(MAKE_DIRECTORY "${_r}/tests/scripts" "${_r}/src/mgl" "${_r}/include/midigenesis/mgl" "${_r}/.autonomy"
             "${_r}/scripts")
        file(COPY_FILE "${ROOT}/tests/scripts/test_reconcile_no_side_effects.py"
             "${_r}/tests/scripts/test_reconcile_no_side_effects.py")
        file(COPY_FILE "${ROOT}/src/mgl/lint.cpp" "${_r}/src/mgl/lint.cpp")
        file(COPY_FILE "${ROOT}/include/midigenesis/mgl/lint.h" "${_r}/include/midigenesis/mgl/lint.h")
        file(WRITE "${_r}/.autonomy/ledger.json" "{\"planted\": true}\n")
        file(WRITE "${_r}/scripts/README.md" "planted\n")
    endfunction()
    function(commit_rns name)
        set(_r "${WORK}/${name}")
        execute_process(COMMAND git init -q "${_r}" OUTPUT_QUIET ERROR_QUIET)
        execute_process(COMMAND git -C "${_r}" add -A OUTPUT_QUIET ERROR_QUIET)
        execute_process(COMMAND git -C "${_r}" -c user.name=planted -c user.email=planted@example.invalid
                                commit -q -m planted OUTPUT_QUIET ERROR_QUIET RESULT_VARIABLE _rc)
        if(NOT _rc EQUAL 0)
            message(FATAL_ERROR "mutation-run: planted commit in ${name} failed (${_rc})")
        endif()
    endfunction()
    foreach(_n rns_ok rns_nolint rns_badlint rns_pytool rns_ledger rns_tag_old rns_tag_new)
        plant_rns(${_n})
    endforeach()
    file(REMOVE "${WORK}/rns_nolint/include/midigenesis/mgl/lint.h")                        # a lint source is missing
    file(APPEND "${WORK}/rns_badlint/src/mgl/lint.cpp" "#include <fstream>\n")                # a file header in the lint
    file(WRITE "${WORK}/rns_pytool/scripts/x_reconcile.py"                                   # a Python reconcile tool
         "import socket\nsocket.create_connection((\"127.0.0.1\", 9), timeout=1)\n")
    foreach(_n rns_ok rns_nolint rns_badlint rns_pytool rns_ledger rns_tag_old rns_tag_new)
        commit_rns(${_n})
    endforeach()
endif()

if(STEM STREQUAL "test_workspace_schema")
    # Planted roots: the schema DDL, schema.cpp, the fixtures and a copy of the old harness (it finds its root from its
    # own path); one root per group with one planted text change (first occurrence of FROM, or TO appended for @END@).
    function(plant_schema name file from to)
        set(_r "${WORK}/sch_${name}")
        file(MAKE_DIRECTORY "${_r}/tests/scripts" "${_r}/src/workspace")
        file(COPY "${ROOT}/src/workspace/schema" DESTINATION "${_r}/src/workspace")
        file(COPY_FILE "${ROOT}/src/workspace/schema.cpp" "${_r}/src/workspace/schema.cpp")
        file(COPY "${ROOT}/tests/fixtures/workspace/schema" DESTINATION "${_r}/tests/fixtures/workspace")
        file(COPY_FILE "${ROOT}/tests/scripts/test_workspace_schema.py" "${_r}/tests/scripts/test_workspace_schema.py")
        if(file STREQUAL "")
            return()
        endif()
        file(READ "${_r}/${file}" _t)
        if(from STREQUAL "@END@")
            string(APPEND _t "\n${to}\n")
        else()
            string(FIND "${_t}" "${from}" _at)
            if(_at LESS 0)
                message(FATAL_ERROR "mutation-run: planted text '${from}' not found in ${file}")
            endif()
            string(LENGTH "${from}" _len)
            string(SUBSTRING "${_t}" 0 ${_at} _head)
            math(EXPR _rest "${_at} + ${_len}")
            string(SUBSTRING "${_t}" ${_rest} -1 _tail)
            set(_t "${_head}${to}${_tail}")
        endif()
        file(WRITE "${_r}/${file}" "${_t}")
    endfunction()
    set(_s "src/workspace/schema")
    set(_x "tests/fixtures/workspace/schema")
    plant_schema(ok "" "" "")
    plant_schema(tables "${_s}/0004_provider_transcripts.sql" ") STRICT;" ");")
    plant_schema(fkindex "${_s}/0004_provider_transcripts.sql" "(seq) ON DELETE RESTRICT" "(seq) ON DELETE CASCADE")
    plant_schema(seed "${_x}/v1_seed.sql" "@END@" "DELETE FROM revisions WHERE sequence = 2;")
    plant_schema(negative "${_x}/v1_negative.sql" "| FOREIGN KEY constraint failed" "| zzz planted message")
    plant_schema(fixtures "${_s}/0001_initial.sql" "PRAGMA user_version = 1;" "PRAGMA user_version = 0;")
    plant_schema(m0005 "${_s}/0005_request_journal.sql" "@END@" "-- planted")
    plant_schema(m0006 "${_s}/0006_request_journal_provider_link.sql" "@END@" "-- planted")
    plant_schema(m0007 "${_s}/0007_history_indexes.sql" "@END@" "-- DROP planted")
    plant_schema(m0008 "${_s}/0008_prompt_history.sql" "@END@" "-- planted")
    plant_schema(m0010 "${_s}/0010_revision_build_provenance.sql" "@END@" "-- planted")
    plant_schema(m0009 "${_s}/0009_revision_engine_version.sql" "@END@" "-- planted")
    plant_schema(pinned "${_s}/0002_provider_budget.sql" "@END@" "-- planted")
    plant_schema(v1v2 "${_s}/0002_provider_budget.sql" "PRAGMA user_version = 2;" "PRAGMA user_version = 7;")
    plant_schema(v2v3 "${_s}/0003_provider_audit.sql" "PRAGMA user_version = 3;" "PRAGMA user_version = 8;")
    plant_schema(transcript "${_s}/0004_provider_transcripts.sql" "BETWEEN 0 AND 1048576" "BETWEEN 0 AND 9999999")
    plant_schema(audit "${_s}/0003_provider_audit.sql" "BETWEEN 0 AND 999)" "BETWEEN 0 AND 9999)")
    plant_schema(budget "${_s}/0002_provider_budget.sql" "NOT NULL REFERENCES provider_budgets (id) ON DELETE RESTRICT"
                 "NOT NULL REFERENCES provider_budgets (id) ON DELETE CASCADE")
endif()

execute_process(COMMAND "${CMAKE_COMMAND}" -DMODE=run "-DCASES=${EVIDENCE}/${STEM}.mutation-cases.txt"
                        "-DLOG=${EVIDENCE}/${STEM}.mutation-log.txt" "-DWORK=${WORK}" "-DSRC=${ROOT}" "-DBIN=${BIN}"
                        "-DPYTHON=${PYTHON}" "-DCORE_TESTS=${CORE_TESTS}" "-DQT_TESTS=${QT_TESTS}" -DTIMEOUT=900
                        -P "${ROOT}/tests/harness/mutation_driver.cmake"
                RESULT_VARIABLE _rc)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "mutation-run ${STEM}: driver failed (${_rc})")
endif()
