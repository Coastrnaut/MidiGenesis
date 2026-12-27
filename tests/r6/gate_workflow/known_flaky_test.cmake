# governance.r6_gate_known_flaky (chore 2026-12-05, owner throughput rule 3): a gate run writes known-flaky.txt into its
# run folder after a test step, listing the tests that passed only on the until-pass rerun.
#
#   cmake -DROOT=<repo> -DWORK=<scratch dir> -P known_flaky_test.cmake
#
# Runs cmake/gate.cmake (copied into a private git repository) with the test-probe step, which prints planted ctest
# result lines: demo.flaky fails its counted run with a message wrapped over lines and passes on the rerun (listed),
# demo.broken and demo.cut (a cut message with an unclosed "[") fail both runs and demo.ok passes (none listed). A run of pass-probe only writes no known-flaky.txt.
cmake_minimum_required(VERSION 3.25)
set(ENV{MG_GATE_PRUNE_TEMP} 0)  # chore C49: a planted gate never prunes the real temporary folder
set(failures 0)
find_program(GIT git REQUIRED)

function(check cond msg)
    cmake_language(EVAL CODE "if(${cond})\n set(_ok ON)\nelse()\n set(_ok OFF)\nendif()")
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

file(REMOVE_RECURSE "${WORK}")
set(R "${WORK}/repo")
file(MAKE_DIRECTORY "${R}/cmake")
file(COPY "${ROOT}/cmake/gate.cmake" "${ROOT}/cmake/msvc_flags_guard.cmake" DESTINATION "${R}/cmake")
file(COPY "${ROOT}/CMakeLists.txt" "${ROOT}/CMakePresets.json" DESTINATION "${R}")
file(WRITE "${R}/.gitignore" ".claude/worktrees/\n.autonomy/\nbuild/\n")
git_in("${R}" init -q -b main)
git_in("${R}" add -A)
git_in("${R}" commit -q -m c1)

# gate_run(<feature> <steps> <out_run_dir>)
function(gate_run feature steps out)
    execute_process(COMMAND "${CMAKE_COMMAND}" -DGATE_ACTION=run "-DGATE_FEATURE=${feature}" "-DGATE_STEPS=${steps}"
                            -P "${R}/cmake/gate.cmake"
                    WORKING_DIRECTORY "${R}" RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
    if(NOT rc EQUAL 0)
        message("FAIL gate run ${feature} (${steps}) exit ${rc}: ${o}${e}")
    endif()
    file(GLOB dirs LIST_DIRECTORIES true "${R}/.autonomy/evidence/${feature}/*")
    set(${out} "${dirs}" PARENT_SCOPE)
endfunction()

gate_run(MG-997 "pass-probe,test-probe" run)
list(LENGTH run n)
check("n EQUAL 1" "one run folder for the test-probe run")
check("EXISTS \"${run}/known-flaky.txt\"" "known-flaky.txt written after a test step")
if(EXISTS "${run}/known-flaky.txt")
    file(READ "${run}/known-flaky.txt" flaky)
    check("flaky STREQUAL \"demo.flaky\\n\"" "only the test that passed on the rerun is listed (got '${flaky}')")
endif()
check("EXISTS \"${run}/test-probe.log\"" "the test step log is kept")

gate_run(MG-998 "pass-probe" run2)
check("NOT EXISTS \"${run2}/known-flaky.txt\"" "no known-flaky.txt without a test step")

if(failures GREATER 0)
    message(FATAL_ERROR "r6_gate_known_flaky: FAIL (${failures})")
endif()
message("r6_gate_known_flaky: OK")
