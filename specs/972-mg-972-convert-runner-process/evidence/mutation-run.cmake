# MG-972 evidence runner: builds scratch copies of the repository parts the runner tests read (never the tree itself),
# one unmutated copy `base` and one copy per mutation with one literal replaced, then runs the MG-966 mutation driver
# on runner.mutation-cases.txt and writes runner.mutation-log.txt. The old Python harnesses locate the runner from their
# own path, so each side runs from the same copy: old `python -I <copy>/tests/r6/runner/test_<x>.py`, new
# `mg_core_tests r6_runner_harness <case> --repo <copy>`.
#   cmake -DROOT=<repo> -DBIN=<build output folder: midigenesis, midigenesis_studio_core, mg_evidence, mg_core_tests>
#         -DPYTHON=<python> -DWORK=<scratch> -P specs/972-mg-972-convert-runner-process/evidence/mutation-run.cmake
# Run with the old .py files still present (before the removal commit). Planted inputs only. WORK and BIN must lie outside the
# user profile (as the repository does), or the home-directory path check of governance.r6_runner fails on both sides.
cmake_minimum_required(VERSION 3.25)
foreach(_v ROOT BIN PYTHON WORK)
    if(NOT ${_v})
        message(FATAL_ERROR "mutation-run: pass -D${_v}=")
    endif()
endforeach()
set(EVIDENCE "${CMAKE_CURRENT_LIST_DIR}")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

function(copy_tree dest)
    file(COPY "${ROOT}/scripts/experiments" DESTINATION "${dest}/scripts" PATTERN "__pycache__" EXCLUDE)
    file(COPY "${ROOT}/tests/r6/runner" DESTINATION "${dest}/tests/r6" PATTERN "__pycache__" EXCLUDE)
    file(COPY "${ROOT}/tests/r6/process" DESTINATION "${dest}/tests/r6" PATTERN "__pycache__" EXCLUDE)
    file(COPY "${ROOT}/tests/fixtures/r6/manifest.json" DESTINATION "${dest}/tests/fixtures/r6")
    file(COPY "${ROOT}/tests/fixtures/mgl/valid/reference_plan.json" DESTINATION "${dest}/tests/fixtures/mgl/valid")
    file(COPY "${ROOT}/docs/lab/round6/experiments-r6.md" DESTINATION "${dest}/docs/lab/round6")
    file(COPY "${ROOT}/docs/lab/engineering/rounds/round6/claim-table-rules.md"
         DESTINATION "${dest}/docs/lab/engineering/rounds/round6")
    file(COPY "${ROOT}/tests/CMakeLists.txt" DESTINATION "${dest}/tests")
    file(GLOB_RECURSE _areas RELATIVE "${ROOT}/tests" "${ROOT}/tests/*CMakeLists.txt" "${ROOT}/tests/*.cmake")
    foreach(_a IN LISTS _areas)
        get_filename_component(_d "${_a}" DIRECTORY)
        file(COPY "${ROOT}/tests/${_a}" DESTINATION "${dest}/tests/${_d}")
    endforeach()
endfunction()

# mutant(<name> <file in the copy> <from> <to>): a copy with every occurrence of <from> replaced (must change the file).
function(mutant name rel from to)
    copy_tree("${WORK}/${name}")
    file(READ "${WORK}/${name}/${rel}" _t)
    string(REPLACE "${from}" "${to}" _m "${_t}")
    if(_m STREQUAL _t)
        message(FATAL_ERROR "mutation-run: '${from}' not found in ${rel}")
    endif()
    file(WRITE "${WORK}/${name}/${rel}" "${_m}")
endfunction()

copy_tree("${WORK}/base")
set(RX scripts/experiments/run_experiment.py)
mutant(m_informational ${RX} "informational" "info")
mutant(m_fallback ${RX} "\"fallback_used\"" "\"fallback_taken\"")
mutant(m_adjusted ${RX} "out = freeze.result_p_problems(res, entry, reg)" "out = []")
mutant(m_wrong_build ${RX} "wrong_build" "wrong_bld")
mutant(m_dirty ${RX} "dirty_tree" "dirty_tre")
mutant(m_rules ${RX} "rules_not_frozen" "rules_unfrozen")
mutant(m_freeze ${RX} "freeze_mismatch" "freeze_mismatc")
mutant(m_mde ${RX} "MDE at the achieved n" "MDE at n")
mutant(m_lists_top tests/CMakeLists.txt "include(\"\${CMAKE_CURRENT_SOURCE_DIR}/core/CMakeLists.txt\")"
       "include(\"\${CMAKE_CURRENT_SOURCE_DIR}/core/CMakeLists.txt\")\nadd_test(NAME planted.top COMMAND x)")
mutant(m_lists_orphan tests/CMakeLists.txt "include(\"\${CMAKE_CURRENT_SOURCE_DIR}/catalog/CMakeLists.txt\")" "")

execute_process(COMMAND "${CMAKE_COMMAND}" -DMODE=run "-DCASES=${EVIDENCE}/runner.mutation-cases.txt"
                "-DLOG=${EVIDENCE}/runner.mutation-log.txt" "-DWORK=${WORK}" "-DPYTHON=${PYTHON}"
                "-DCORE_TESTS=${BIN}/mg_core_tests.exe" "-DBIN=${BIN}" "-DSRC=${ROOT}" -DTIMEOUT=900
                -P "${ROOT}/tests/harness/mutation_driver.cmake" RESULT_VARIABLE _rc)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "mutation-run: driver exit ${_rc}")
endif()
