# MG-970 evidence runner: builds mirrored source roots in WORK (never in the tree), each with one planted input change,
# then runs the MG-966 mutation driver on evidence/mutation-<AREA>.cases and writes evidence/mutation-<AREA>.log.
# The old harness of a mirror is the mirror's own copy (it finds its repository, evidence.py and the fixtures from its own
# path); the new program gets the mirror as --source. Mirrors:
#   ok        unchanged copy
#   x_ok0     evidence.py replaced by a stand-in exiting 0 with no output (new side: mg_tool_standin, mode unset)
#   x_fail5   evidence.py replaced by a stand-in exiting 5 (new side: mg_tool_standin MG_STANDIN_MODE=exit=5)
#   m_fail81  fixture analysis e81.py raises (every run of E81 fails)
#   b_golden  bundle golden-manifest.json with another run_id
#   b_iso     the bundle fixture run's result.md carries an ISO 8601 timestamp
#   b_pid     the bundle fixture run's summary.json probe pid is 4243 (raw copy no longer 4242)
#   s_noset   tests/fixtures/r6/manifest.json spells "set_sha256":" without the space (the changed-fixture defect plants
#             nothing, so its expected check passes)
#   c_golden  clean-room compare-golden.json with another summary value
#   cmake -DAREA=bundle|selfcheck|cleanroom|reproduce -DROOT=<repo> -DBIN=<Release folder> -DPYTHON=<python>
#         -DWORK=<scratch> -DCORE_TESTS=<mg_core_tests>
#         -P specs/970-mg-970-convert-bundle-cleanroom-selfcheck/evidence/mutation-run.cmake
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
    foreach(_d orchestrator bundle selfcheck cleanroom reproduce)
        file(COPY "${ROOT}/tests/r6/pipeline/${_d}" DESTINATION "${_m}/tests/r6/pipeline" PATTERN "__pycache__" EXCLUDE)
    endforeach()
    if(EXISTS "${ROOT}/tests/r6/release")
        file(COPY "${ROOT}/tests/r6/release" DESTINATION "${_m}/tests/r6" PATTERN "__pycache__" EXCLUDE)
    endif()
    file(COPY "${ROOT}/tests/fixtures/r6/manifest.json" DESTINATION "${_m}/tests/fixtures/r6")
    file(COPY "${ROOT}/tests/fixtures/mgl/valid/reference_plan.json" DESTINATION "${_m}/tests/fixtures/mgl/valid")
    file(COPY "${ROOT}/docs/lab/engineering/rounds/round6/claim-table-rules.md"
         DESTINATION "${_m}/docs/lab/engineering/rounds/round6")
    file(COPY "${ROOT}/docs/lab/round6/experiments-r6.md" DESTINATION "${_m}/docs/lab/round6")
    file(COPY "${ROOT}/CMakePresets.json" DESTINATION "${_m}")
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

set(_mirrors ok x_ok0 x_fail5 m_fail81)
if(AREA STREQUAL "bundle")
    list(APPEND _mirrors b_golden b_iso b_pid)
elseif(AREA STREQUAL "selfcheck")
    list(APPEND _mirrors s_noset)
elseif(AREA STREQUAL "cleanroom")
    list(APPEND _mirrors c_golden)
endif()
foreach(_n IN LISTS _mirrors)
    mirror(${_n})
endforeach()
file(WRITE "${WORK}/x_ok0/scripts/experiments/evidence.py" "import sys
sys.exit(0)
")
file(WRITE "${WORK}/x_fail5/scripts/experiments/evidence.py" "import sys
print(\"planted subject failure\", file=sys.stderr)
sys.exit(5)
")
file(WRITE "${WORK}/m_fail81/tests/r6/pipeline/orchestrator/fixtures/analyses/e81.py" "def analyze(ctx):
    raise RuntimeError(\"planted failure\")
")
set(_b "tests/r6/pipeline/bundle")
if(AREA STREQUAL "bundle")
    replace_in("${WORK}/b_golden/${_b}/golden-manifest.json" "\"fixture-run\"" "\"planted-run\"")
    file(APPEND "${WORK}/b_iso/${_b}/fixture-run/E-81/result.md" "\nplanted at 2026-01-01T00:00Z\n")
    replace_in("${WORK}/b_pid/${_b}/fixture-run/summary.json" "4242" "4243")
endif()
if(AREA STREQUAL "selfcheck")
    replace_in("${WORK}/s_noset/tests/fixtures/r6/manifest.json" "\"set_sha256\": \"" "\"set_sha256\":\"")
endif()
if(AREA STREQUAL "cleanroom")
    replace_in("${WORK}/c_golden/tests/r6/pipeline/cleanroom/compare-golden.json" "\"identical\"" "\"planted\"")
endif()

execute_process(COMMAND "${CMAKE_COMMAND}" -DMODE=run "-DCASES=${EVIDENCE}/mutation-${AREA}.cases"
                        "-DLOG=${EVIDENCE}/mutation-${AREA}.log" "-DWORK=${WORK}" "-DSRC=${ROOT}" "-DBIN=${BIN}"
                        "-DPYTHON=${PYTHON}" "-DCORE_TESTS=${CORE_TESTS}" -DTIMEOUT=1800
                        -P "${ROOT}/tests/harness/mutation_driver.cmake"
                RESULT_VARIABLE _rc)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "mutation-run ${AREA}: driver failed (${_rc})")
endif()
