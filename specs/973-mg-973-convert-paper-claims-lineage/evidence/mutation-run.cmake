# MG-973 evidence runner: builds mirrored source roots in WORK (never in the tree), each with one planted change, then
# runs the MG-966 mutation driver on evidence/mutation-<AREA>.cases and writes evidence/mutation-<AREA>.log. The old
# harness of a mirror is the mirror's own copy (it finds its repository from its own path); the new program gets the
# mirror as --source. Mirrors (claims area):
#   c_ok       unchanged copy (baseline of the mirror form)
#   c_rules    repository claim-table-rules.md changed after the freeze (the repository table refuses: repo group)
#   c_inv      repository inventory's C20-R4 renamed R9 (the 80 ids differ: repo group)
#   c_holm     evidence.py family_table calls stats.holm once more (the residual count: residual group)
#   c_fail5    evidence.py replaced by a stand-in exiting 5 on every command (old side of the fail-5 subject cases;
#              the new side runs mg_tool_standin with MG_STANDIN_MODE=exit=5 as --mg-evidence)
#   c_ok0      evidence.py replaced by a stand-in exiting 0 with no output (old side of the silent-success cases; the
#              new side runs mg_tool_standin with MG_STANDIN_MODE unset, which prints its arguments and exits 0)
#   lineage area: l_ok (unchanged), l_seed (fixture E-81 seed 20261204 -> 20261205), l_golden (golden entry hash
#              changed), l_fail5 and l_ok0 (the same stand-ins as c_fail5 and c_ok0)
#   tables area: t_ok, t_golden (golden E01 title), t_scen (scenario E01 estimate 0.12345 -> 0.12355: the literal cells),
#              t_specs (repository table specs removed), t_net (a network import in evidence.py and a socket include in
#              the tables source), t_fail5, t_ok0
#   drift area: d_ok, d_golden (report-golden positions 41), d_ms (manuscript heading renamed), d_frag (one inline
#              number dropped from fixtures/tables/numbers.md), d_fail5, d_ok0 (the stand-ins; the old side imports
#              evidence.py, so the stand-in exits during the import)
#   cmake -DAREA=claims|lineage|tables|drift-DROOT=<repo> -DBIN=<Release folder> -DPYTHON=<python> -DWORK=<scratch>
#         -DCORE_TESTS=<mg_core_tests> -P specs/973-mg-973-convert-paper-claims-lineage/evidence/mutation-run.cmake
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
    file(COPY "${ROOT}/tests/r6/paper/claims" DESTINATION "${_m}/tests/r6/paper" PATTERN "__pycache__" EXCLUDE)
    file(COPY "${ROOT}/docs/lab/round6" DESTINATION "${_m}/docs/lab")
    file(COPY "${ROOT}/docs/lab/engineering/rounds/round6" DESTINATION "${_m}/docs/lab/engineering/rounds")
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

if(AREA STREQUAL "claims")
    foreach(_n c_ok c_rules c_inv c_holm c_fail5 c_ok0)
        mirror(${_n})
    endforeach()
    file(APPEND "${WORK}/c_rules/docs/lab/engineering/rounds/round6/claim-table-rules.md" "\nA planted late rule.\n")
    replace_in("${WORK}/c_inv/docs/lab/round6/inventory.md" "| R4 | **Recorded code, settings and trails"
               "| R9 | **Recorded code, settings and trails")
    replace_in("${WORK}/c_holm/scripts/experiments/evidence.py" "def family_table(root: Path) -> dict:"
               "def family_table(root: Path) -> dict:\n    stats.holm([(\"planted\", 0.5)])")
    file(WRITE "${WORK}/c_fail5/scripts/experiments/evidence.py" "import sys\nprint(\"planted subject failure\", file=sys.stderr)\nsys.exit(5)\n")
    file(WRITE "${WORK}/c_ok0/scripts/experiments/evidence.py" "import sys\nsys.exit(0)\n")
elseif(AREA STREQUAL "lineage")
    foreach(_n l_ok l_seed l_golden l_fail5 l_ok0)
        set(_m "${WORK}/${_n}")
        file(COPY "${ROOT}/scripts/experiments" DESTINATION "${_m}/scripts" PATTERN "__pycache__" EXCLUDE)
        file(COPY "${ROOT}/tests/r6/paper/lineage" DESTINATION "${_m}/tests/r6/paper" PATTERN "__pycache__" EXCLUDE)
        file(COPY "${ROOT}/tests/r6/runner" DESTINATION "${_m}/tests/r6" PATTERN "__pycache__" EXCLUDE)
    endforeach()
    replace_in("${WORK}/l_seed/tests/r6/paper/lineage/fixtures/run/E-81/manifest.json" "20261204" "20261205")
    replace_in("${WORK}/l_golden/tests/r6/paper/lineage/golden-lineage.json"
               "ee79dae46b199aa8dad658fa575ad977ef0236f4ca8e2f5bf6e8ec474c13fdf8"
               "ee79dae46b199aa8dad658fa575ad977ef0236f4ca8e2f5bf6e8ec474c13fdf9")
    file(WRITE "${WORK}/l_fail5/scripts/experiments/evidence.py" "import sys\nprint(\"planted subject failure\", file=sys.stderr)\nsys.exit(5)\n")
    file(WRITE "${WORK}/l_ok0/scripts/experiments/evidence.py" "import sys\nsys.exit(0)\n")
elseif(AREA STREQUAL "tables")
    foreach(_n t_ok t_golden t_scen t_specs t_net t_fail5 t_ok0)
        mirror(${_n})
        file(COPY "${ROOT}/tests/r6/paper/tables" DESTINATION "${WORK}/${_n}/tests/r6/paper" PATTERN "__pycache__" EXCLUDE)
        file(COPY "${ROOT}/tools/evidence" DESTINATION "${WORK}/${_n}/tools")
    endforeach()
    replace_in("${WORK}/t_golden/tests/r6/paper/tables/golden/results-summary.md" "| E01 | Planted entry 1 |"
               "| E01 | Planted entry 9 |")
    replace_in("${WORK}/t_scen/tests/r6/paper/tables/fixtures/scenario.json" "\"estimate\": 0.12345" "\"estimate\": 0.12355")
    file(REMOVE_RECURSE "${WORK}/t_specs/docs/lab/engineering/rounds/round6/evidence-release/table-specs")
    file(APPEND "${WORK}/t_net/scripts/experiments/evidence.py" "\nimport socket\n")
    file(APPEND "${WORK}/t_net/tools/evidence/tables.cpp" "\n#include <sys/socket.h>\n")
    file(WRITE "${WORK}/t_fail5/scripts/experiments/evidence.py" "import sys\nprint(\"planted subject failure\", file=sys.stderr)\nsys.exit(5)\n")
    file(WRITE "${WORK}/t_ok0/scripts/experiments/evidence.py" "import sys\nsys.exit(0)\n")
elseif(AREA STREQUAL "drift")
    foreach(_n d_ok d_golden d_ms d_frag d_fail5 d_ok0)
        set(_m "${WORK}/${_n}")
        file(COPY "${ROOT}/scripts/experiments" DESTINATION "${_m}/scripts" PATTERN "__pycache__" EXCLUDE)
        file(COPY "${ROOT}/tests/r6/paper/drift" DESTINATION "${_m}/tests/r6/paper" PATTERN "__pycache__" EXCLUDE)
        file(COPY "${ROOT}/docs/lab/paper/manuscript.md" DESTINATION "${_m}/docs/lab/paper")
    endforeach()
    replace_in("${WORK}/d_golden/tests/r6/paper/drift/report-golden.json" "\"positions\": 40" "\"positions\": 41")
    replace_in("${WORK}/d_ms/docs/lab/paper/manuscript.md" "## 5. Results" "## 5. Findings")
    replace_in("${WORK}/d_frag/tests/r6/paper/drift/fixtures/tables/numbers.md" "- E-07/n: <!-- r6:num E-07/n -->183" "")
    file(WRITE "${WORK}/d_fail5/scripts/experiments/evidence.py" "import sys\nprint(\"planted subject failure\", file=sys.stderr)\nsys.exit(5)\n")
    file(WRITE "${WORK}/d_ok0/scripts/experiments/evidence.py" "import sys\nsys.exit(0)\n")
elseif(AREA STREQUAL "verdicts")
    foreach(_n v_ok0 v_fail5)
        file(COPY "${ROOT}/scripts/experiments" DESTINATION "${WORK}/${_n}/scripts" PATTERN "__pycache__" EXCLUDE)
    endforeach()
    file(WRITE "${WORK}/v_fail5/scripts/experiments/evidence.py" "import sys\nprint(\"planted subject failure\", file=sys.stderr)\nsys.exit(5)\n")
    file(WRITE "${WORK}/v_ok0/scripts/experiments/evidence.py" "import sys\nsys.exit(0)\n")
endif()

execute_process(COMMAND "${CMAKE_COMMAND}" -DMODE=run "-DCASES=${EVIDENCE}/mutation-${AREA}.cases"
                        "-DLOG=${EVIDENCE}/mutation-${AREA}.log" "-DWORK=${WORK}" "-DSRC=${ROOT}" "-DBIN=${BIN}"
                        "-DPYTHON=${PYTHON}" "-DCORE_TESTS=${CORE_TESTS}" -DTIMEOUT=1200
                        -P "${ROOT}/tests/harness/mutation_driver.cmake"
                RESULT_VARIABLE _rc)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "mutation-run: the driver reported a failure (rc ${_rc}); see mutation-${AREA}.log")
endif()
