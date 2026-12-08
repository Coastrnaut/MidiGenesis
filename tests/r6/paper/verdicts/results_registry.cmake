# MG-973 US3: governance.r6_results_registry re-pointed from `evidence.py results test` to `mg_evidence results check`.
# Planted failing inputs on a copy of the governed folders (the old self-test's cases on a synthetic root): a removed
# registry row, a changed committed outcome, a result folder for an unknown entry; each must fail naming it. Then the
# repository must check ok. cmake -DEVIDENCE=<mg_evidence> -DROOT=<repo> -DWORK=<folder> -P results_registry.cmake
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST, CMP0054)
include("${CMAKE_CURRENT_LIST_DIR}/verdict_common.cmake")
set(_reg "docs/lab/engineering/rounds/round6/results/registry.json")
verdict_copy(rr)
verdict_run(results check --root "${rr_DIR}")
if(NOT VERDICT_OK)
    verdict_fail("copy" "the unplanted copy does not check ok: ${VERDICT_OUT}")
endif()
file(READ "${rr_DIR}/${_reg}" _good)
string(JSON _e0 GET "${_good}" entries 0 id)
string(JSON _e1 GET "${_good}" entries 1 id)
# a removed row
string(JSON _doc REMOVE "${_good}" entries 0)
file(WRITE "${rr_DIR}/${_reg}" "${_doc}")
verdict_run(results check --root "${rr_DIR}")
verdict_expect_failing("missing-row" "${_e0}: missing from the committed registry")
# a changed outcome
string(JSON _doc SET "${_good}" entries 1 outcome "\"support\"")
file(WRITE "${rr_DIR}/${_reg}" "${_doc}")
verdict_run(results check --root "${rr_DIR}")
verdict_expect_failing("changed-outcome" "${_e1}: committed outcome support differs")
file(WRITE "${rr_DIR}/${_reg}" "${_good}")
# a file problem: a result folder for an entry that is not registered
file(WRITE "${rr_DIR}/docs/lab/engineering/rounds/round6/results/E-99/result.json" "{\"entry\": \"E99\", \"outcome\": \"support\"}")
file(WRITE "${rr_DIR}/docs/lab/engineering/rounds/round6/results/E-99/manifest.json" "{\"outcome\": \"support\"}")
verdict_run(results check --root "${rr_DIR}")
verdict_expect_failing("file-problem" "E-99: result folder for an entry")
file(REMOVE_RECURSE "${WORK}/rr")
# the repository
verdict_run(results check --root "${ROOT}")
if(NOT VERDICT_OK)
    verdict_fail("repository" "${VERDICT_OUT}")
endif()
verdict_finish("r6_results_registry: OK")
