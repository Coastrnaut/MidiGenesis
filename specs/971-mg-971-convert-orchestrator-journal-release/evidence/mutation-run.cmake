# MG-971 evidence runner: builds mirrored source roots in WORK (never in the tree), each with one planted input change,
# then runs the MG-966 mutation driver on evidence/mutation-<AREA>.cases and writes evidence/mutation-<AREA>.log.
# The old harness of a mirror is the mirror's own copy (it finds its repository from its own path); the new program
# gets the mirror as --source. Mirrors:
#   m_fail81  fixture analysis e81.py raises (every run of E81 fails: inverts ran/complete/resume conditions)
#   m_cost81  fixture entries.md gives E81 the paid cost class (inverts the registry variants and the stale-hash run)
#   m_e86off  fixture entries.md gives E86 the offline cost class (inverts the not_run decisions)
#   m_reg     committed evidence_registry.json changed (inverts the repository registry checks)
#   m_golden  plan-golden.json changed (inverts the golden plan)
#   cmake -DAREA=pipeline|journal -DROOT=<repo> -DBIN=<Release folder> -DPYTHON=<python> -DWORK=<scratch>
#         -DCORE_TESTS=<mg_core_tests> -P specs/971-mg-971-convert-orchestrator-journal-release/evidence/mutation-run.cmake
cmake_minimum_required(VERSION 3.25)
foreach(_v AREA ROOT WORK PYTHON BIN CORE_TESTS)
    if(NOT ${_v})
        message(FATAL_ERROR "mutation-run: pass -D${_v}=")
    endif()
endforeach()
set(EVIDENCE "${CMAKE_CURRENT_LIST_DIR}")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

function(mirror name)
    set(_m "${WORK}/${name}")
    file(COPY "${ROOT}/scripts/experiments" DESTINATION "${_m}/scripts" PATTERN "__pycache__" EXCLUDE)
    file(COPY "${ROOT}/tests/r6/runner" DESTINATION "${_m}/tests/r6" PATTERN "__pycache__" EXCLUDE)
    foreach(_d orchestrator resume)
        file(COPY "${ROOT}/tests/r6/pipeline/${_d}" DESTINATION "${_m}/tests/r6/pipeline" PATTERN "__pycache__" EXCLUDE)
    endforeach()
    file(COPY "${ROOT}/tests/fixtures/r6/manifest.json" DESTINATION "${_m}/tests/fixtures/r6")
    file(COPY "${ROOT}/tests/fixtures/mgl/valid/reference_plan.json" DESTINATION "${_m}/tests/fixtures/mgl/valid")
    file(COPY "${ROOT}/docs/lab/engineering/rounds/round6/claim-table-rules.md"
         DESTINATION "${_m}/docs/lab/engineering/rounds/round6")
    file(COPY "${ROOT}/docs/lab/round6/experiments-r6.md" DESTINATION "${_m}/docs/lab/round6")
endfunction()

function(replace_in file from to)
    file(READ "${file}" _t)
    string(FIND "${_t}" "${from}" _at)
    if(_at LESS 0)
        message(FATAL_ERROR "mutation-run: '${from}' not found in ${file}")
    endif()
    string(REPLACE "${from}" "${to}" _t "${_t}")
    file(WRITE "${file}" "${_t}")
endfunction()

set(_fix "tests/r6/pipeline/orchestrator/fixtures")
foreach(_n m_fail81 m_cost81 m_e86off m_reg m_golden)
    mirror(${_n})
endforeach()
file(WRITE "${WORK}/m_fail81/${_fix}/analyses/e81.py" "def analyze(ctx):\n    raise RuntimeError(\"planted failure\")\n")
replace_in("${WORK}/m_cost81/${_fix}/entries.md" "R6-076 | offline | `{E81}`" "R6-076 | paid | `{E81}`")
replace_in("${WORK}/m_e86off/${_fix}/entries.md" "R6-076 | paid | `{E86}`" "R6-076 | offline | `{E86}`")
replace_in("${WORK}/m_reg/scripts/experiments/evidence_registry.json" "\"schema\"" "\"planted\": true,\n  \"schema\"")
replace_in("${WORK}/m_golden/tests/r6/pipeline/orchestrator/plan-golden.json" "\"rerun_all\": false" "\"rerun_all\": true")

execute_process(COMMAND "${CMAKE_COMMAND}" -DMODE=run "-DCASES=${EVIDENCE}/mutation-${AREA}.cases"
                        "-DLOG=${EVIDENCE}/mutation-${AREA}.log" "-DWORK=${WORK}" "-DSRC=${ROOT}" "-DBIN=${BIN}"
                        "-DPYTHON=${PYTHON}" "-DCORE_TESTS=${CORE_TESTS}" -DTIMEOUT=3600
                        -P "${ROOT}/tests/harness/mutation_driver.cmake"
                RESULT_VARIABLE _rc)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "mutation-run ${AREA}: driver failed (${_rc})")
endif()
