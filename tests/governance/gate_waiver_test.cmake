# governance.gate_waiver (chore CR-01, EBR-007): the one-test gate waiver of cmake/gate.cmake and its re-check in
# `mg_ledger record`, on planted inputs only.
#
#   cmake -DROOT=<repo> -DWORK=<scratch dir> -DMG_LEDGER=<mg_ledger> -P gate_waiver_test.cmake
#
# A private git repository holds a copy of cmake/gate.cmake and a tiny CTest project (preset family "mgfix", no
# compiler) with four tests: the waived governance.r6_evidence_build_record (always fails), a decoy
# governanceXr6_evidence_build_record that an unescaped "." would also match, demo.ok, and demo.unrelated (fails while
# fail.marker exists). Gate runs use the test-release step only, no job runner and no token folder (the machine's
# gate.lock is never taken). Never touches the real ledger, evidence folder or any build tree outside WORK.
cmake_minimum_required(VERSION 3.25)
set(ENV{MG_GATE_PRUNE_TEMP} 0)
set(failures 0)
set(checks 0)
find_program(GIT git REQUIRED)

function(check cond msg)
    cmake_language(EVAL CODE "if(${cond})\n set(_ok ON)\nelse()\n set(_ok OFF)\nendif()")
    math(EXPR c "${checks} + 1")
    set(checks ${c} PARENT_SCOPE)
    if(_ok)
        message("PASS ${msg}")
    else()
        message("FAIL ${msg}")
        math(EXPR f "${failures} + 1")
        set(failures ${f} PARENT_SCOPE)
    endif()
endfunction()

function(git_in dir)
    execute_process(COMMAND "${GIT}" -c user.name=fixture -c user.email=fixture@invalid -c core.autocrlf=false ${ARGN}
                    WORKING_DIRECTORY "${dir}" RESULT_VARIABLE rc OUTPUT_QUIET ERROR_VARIABLE err)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "git ${ARGN} failed: ${err}")
    endif()
endfunction()

# waiver(<file> <feature> <tests json array>)
function(waiver file feature tests)
    file(WRITE "${R}/${file}" "{\n  \"schema\": \"mg-gate-waiver/1\",\n  \"gate_feature\": \"${feature}\",\n  \"tests\": ${tests},\n  \"owner_words\": \"planted\"\n}\n")
endfunction()

file(REMOVE_RECURSE "${WORK}")
set(R "${WORK}/repo")
file(MAKE_DIRECTORY "${R}/cmake" "${R}/w" "${R}/.autonomy")
file(COPY "${ROOT}/cmake/gate.cmake" "${ROOT}/cmake/msvc_flags_guard.cmake" DESTINATION "${R}/cmake")
file(WRITE "${R}/.gitignore" ".claude/\n.autonomy/\nbuild/\nfail.marker\nw/untracked.json\n")
file(WRITE "${R}/unrelated.cmake" "if(EXISTS \"\${M}\")\n  message(FATAL_ERROR \"planted unrelated failure\")\nendif()\n")
file(WRITE "${R}/CMakeLists.txt" "cmake_minimum_required(VERSION 3.25)
project(waiverfix NONE)
enable_testing()
add_test(NAME governance.r6_evidence_build_record COMMAND \"\${CMAKE_COMMAND}\" -E false)
add_test(NAME governanceXr6_evidence_build_record COMMAND \"\${CMAKE_COMMAND}\" -E true)
add_test(NAME demo.ok COMMAND \"\${CMAKE_COMMAND}\" -E true)
add_test(NAME demo.unrelated COMMAND \"\${CMAKE_COMMAND}\" \"-DM=\${CMAKE_SOURCE_DIR}/fail.marker\" -P \"\${CMAKE_SOURCE_DIR}/unrelated.cmake\")
")
file(WRITE "${R}/CMakePresets.json" [=[{
  "version": 3,
  "configurePresets": [{"name": "mgfix", "binaryDir": "${sourceDir}/build/mgfix"}],
  "testPresets": [{"name": "mgfix-release", "configurePreset": "mgfix", "configuration": "Release",
                   "execution": {"noTestsAction": "error"}}]
}
]=])
set(T governance.r6_evidence_build_record)
waiver(w/ok.json MG-1000 "[\"${T}\"]")
waiver(w/other.json MG-1000 "[\"${T}\"] ")
waiver(w/two.json MG-1000 "[\"${T}\", \"demo.ok\"]")
waiver(w/wild.json MG-1000 "[\"governance.r6_*\"]")
waiver(w/unknown.json MG-1000 "[\"governance.no_such_test\"]")
waiver(w/feature.json MG-1001 "[\"${T}\"]")
git_in("${R}" init -q -b main)
git_in("${R}" add -A)
git_in("${R}" commit -q -m c1)
waiver(w/untracked.json MG-1000 "[\"${T}\"]")
execute_process(COMMAND "${CMAKE_COMMAND}" --preset mgfix WORKING_DIRECTORY "${R}" RESULT_VARIABLE rc OUTPUT_QUIET
                ERROR_VARIABLE e)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "gate_waiver: fixture configure failed: ${e}")
endif()

# gate(<run id> <expect rc: 0 or 1> <output var> [extra -D args...])
function(gate run_id out)
    execute_process(COMMAND "${CMAKE_COMMAND}" -DGATE_ACTION=run -DGATE_FEATURE=MG-1000 "-DGATE_RUN_ID=${run_id}"
                            -DGATE_STEPS=test-release -DGATE_PRESET_FAMILY=mgfix -DGATE_JOB_RUNNER=OFF
                            -DGATE_TOKEN_DIR=OFF ${ARGN} -P "${R}/cmake/gate.cmake"
                    WORKING_DIRECTORY "${R}" RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
    set(${out} "${rc}|${o}${e}" PARENT_SCOPE)
endfunction()
set(EV "${R}/.autonomy/evidence/MG-1000")

# G1: no waiver: the failing test fails the step (the waiver is what removes it, nothing else).
gate(g1 o)
check("NOT o MATCHES \"^0[|]\"" "G1 without a waiver the waived test fails the step")
# G2: the waiver excludes exactly that test; the decoy and the other tests run; the manifest records it.
gate(g2 o -DGATE_WAIVER_FILE=w/ok.json)
check("o MATCHES \"^0[|]\"" "G2 a committed waiver for this gate passes the step (${o})")
set(m2 "")
if(EXISTS "${EV}/g2/manifest.json")
    file(READ "${EV}/g2/manifest.json" m2)
    file(READ "${EV}/g2/test-release.log" l2)
    file(SHA256 "${R}/w/ok.json" s2)
    file(SHA256 "${EV}/g2/test-release-inventory.txt" i2)
    string(JSON wt ERROR_VARIABLE je GET "${m2}" waiver test)
    string(JSON ws ERROR_VARIABLE je GET "${m2}" waiver file_sha256)
    string(JSON wi ERROR_VARIABLE je GET "${m2}" waiver inventory_sha256)
    string(JSON wc ERROR_VARIABLE je GET "${m2}" steps 0 command)
    check("wt STREQUAL T AND ws STREQUAL s2 AND wi STREQUAL i2" "G2 manifest waiver block: test, file and inventory sha256")
    string(FIND "${wc}" " -E ^governance\\.r6_evidence_build_record$" at)
    check("at GREATER -1" "G2 the step command carries the anchored, escaped exclusion")
    check("l2 MATCHES \"governanceXr6_evidence_build_record\" AND l2 MATCHES \"out of 3\"" "G2 the decoy ran; 3 of 4 tests ran")
endif()
# G3..G9: refusals before any test runs.
gate(g3 o -DGATE_WAIVER_FILE=w/ok.json "-DGATE_TEST_REGEX=demo")
check("o MATCHES \"Waiver refused: GATE_TEST_REGEX\"" "G3 extra -R narrowing with a waiver is refused")
gate(g4 o -DGATE_WAIVER_FILE=w/two.json)
check("o MATCHES \"must name exactly one test\"" "G4 a waiver naming two tests is refused")
gate(g5 o -DGATE_WAIVER_FILE=w/wild.json)
check("o MATCHES \"not one plain test name\"" "G5 a wildcard name is refused")
gate(g6 o -DGATE_WAIVER_FILE=w/unknown.json)
check("o MATCHES \"listed 0 times in the test-release inventory\" AND NOT o MATCHES \"^0[|]\"" "G6 a test not in the ctest inventory fails the step")
gate(g7 o -DGATE_WAIVER_FILE=w/feature.json)
check("o MATCHES \"is for gate MG-1001, not MG-1000\"" "G7 a waiver for another gate is refused")
gate(g8 o -DGATE_WAIVER_FILE=w/untracked.json)
check("o MATCHES \"not committed unchanged\"" "G8 an uncommitted waiver file is refused")
gate(g9 o -DGATE_WAIVER_FILE=w/missing.json)
check("o MATCHES \"is not in the gated checkout\"" "G9 a missing waiver file is refused")
# G10: an unrelated failing test still fails the step under a waiver.
file(WRITE "${R}/fail.marker" "x\n")
gate(g10 o -DGATE_WAIVER_FILE=w/ok.json)
check("NOT o MATCHES \"^0[|]\"" "G10 an unrelated planted failure still fails the step")
file(REMOVE "${R}/fail.marker")
# G11: resuming that run with a changed waiver is refused.
gate(g10 o -DGATE_RESUME=g10 -DGATE_WAIVER_FILE=w/other.json)
check("o MATCHES \"Resume refused: run g10 was started with waiver\"" "G11 resume with a changed waiver is refused")

# Ledger re-check on the G2 run and planted copies of it.
file(WRITE "${R}/.autonomy/ledger.json" "{\n  \"current\": null,\n  \"features\": [\n    {\"id\": \"MG-1000\", \"state\": \"in_progress\", \"checks\": [], \"evidence\": []}\n  ]\n}\n")
function(record manifest out)
    execute_process(COMMAND "${MG_LEDGER}" --root "${R}" record MG-1000 "${manifest}" ${ARGN}
                    WORKING_DIRECTORY "${R}" RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
    set(${out} "${rc}|${o}${e}" PARENT_SCOPE)
endfunction()
# plant(<name> <from> <to>): a copy of the G2 run whose manifest has <from> replaced by <to>.
function(plant name from to)
    file(COPY "${EV}/g2/" DESTINATION "${EV}/${name}")
    string(REPLACE "${from}" "${to}" m "${m2}")
    file(WRITE "${EV}/${name}/manifest.json" "${m}")
endfunction()
if(MG_LEDGER AND NOT m2 STREQUAL "")
    record("${EV}/g2/manifest.json" o "--tests" "^demo[.]")
    check("o MATCHES \"^0[|]\" AND o MATCHES \"recorded\"" "L1 the waiver gate's manifest records (${o})")
    record("${EV}/g2/manifest.json" o "--tests" "^governance\\.r6_evidence_build_record$")
    check("o MATCHES \"REFUSED.*--tests names the waived test\"" "L2 --tests naming the waived test is refused")
    string(JSON nowaiver REMOVE "${m2}" waiver)
    file(COPY "${EV}/g2/" DESTINATION "${EV}/l3")
    file(WRITE "${EV}/l3/manifest.json" "${nowaiver}")
    record("${EV}/l3/manifest.json" o)
    check("o MATCHES \"REFUSED.*excludes tests [(]-E[)] but the manifest has no waiver\"" "L3 an exclusion without a waiver is refused")
    plant(l4 "${s2}" "0000000000000000000000000000000000000000000000000000000000000000")
    record("${EV}/l4/manifest.json" o)
    check("o MATCHES \"REFUSED.*does not match the manifest's file_sha256\"" "L4 a waiver file that changed after the gate is refused")
    plant(l5 "\\\\.r6_evidence_build_record$" "\\\\.")
    record("${EV}/l5/manifest.json" o)
    check("o MATCHES \"REFUSED.*not exactly the waived test\"" "L5 a broader exclusion than the waived test is refused")
    plant(l6 "\"feature\": \"MG-1000\"" "\"feature\": \"MG-1002\"")
    record("${EV}/l6/manifest.json" o)
    check("o MATCHES \"REFUSED.*is for gate MG-1000, not this gate's MG-1002\"" "L6 a waiver reused by another gate is refused")
else()
    check("FALSE" "ledger cases need MG_LEDGER and the G2 manifest")
endif()

if(failures GREATER 0)
    message(FATAL_ERROR "gate_waiver: FAIL (${failures} of ${checks})")
endif()
message("gate_waiver: OK (${checks} checks)")
