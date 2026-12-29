# governance.r6_gate_workflow_manifest_equal (MG-841, R6-265): the manifest written by cmake/gate.cmake has the keys,
# key order and step fields of run-gates.ps1 manifests, and its commands for the default steps are the old ones.
#
#   cmake -DROOT=<repo> -DWORK=<scratch dir> -P manifest_equal_test.cmake
#
# Cases: (1) shape of a new worktree-mode manifest equals the recorded run-gates.ps1 gate manifest (fixture);
# (2) the default step commands equal the old ones, and CMAKE_BUILD_PARALLEL_LEVEL sets the build jobs;
# (3) two new runs of the same probe steps compare strictly equal (names, exit codes, logs, log hashes, commands);
# (4) negative: a reordered key, a missing key and a tampered log are each detected.
cmake_minimum_required(VERSION 3.25)
set(ENV{MG_GATE_PRUNE_TEMP} 0)  # chore C49: a planted gate never prunes the real temporary folder
set(ENV{MG_BUILD_TOKEN_DIR} "")  # and never takes the gate lock of the real token folder
set(FIX "${CMAKE_CURRENT_LIST_DIR}/fixtures")
set(CMP "${CMAKE_CURRENT_LIST_DIR}/compare_manifests.cmake")
set(GATE "${ROOT}/cmake/gate.cmake")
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

function(gate dir out_rc out_text)
    execute_process(COMMAND "${CMAKE_COMMAND}" ${ARGN} -P "${dir}/cmake/gate.cmake" WORKING_DIRECTORY "${dir}"
                    RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
    set(${out_rc} "${rc}" PARENT_SCOPE)
    set(${out_text} "${o}${e}" PARENT_SCOPE)
endfunction()

function(compare out_rc out_text)
    execute_process(COMMAND "${CMAKE_COMMAND}" ${ARGN} -P "${CMP}" RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
    set(${out_rc} "${rc}" PARENT_SCOPE)
    set(${out_text} "${o}${e}" PARENT_SCOPE)
endfunction()

function(only_run dir feature out)
    file(GLOB runs LIST_DIRECTORIES true RELATIVE "${dir}/.autonomy/evidence/${feature}" "${dir}/.autonomy/evidence/${feature}/*")
    list(SORT runs)
    set(${out} "${runs}" PARENT_SCOPE)
endfunction()

# A private repository with gate.cmake and a planted Release build cache (so cxx_compiler/qt6_dir appear, as in the
# recorded gate manifest, which ran with an existing build tree).
file(REMOVE_RECURSE "${WORK}")
set(R "${WORK}/main")
file(MAKE_DIRECTORY "${R}/cmake" "${R}/build/windows-msvc")
file(COPY "${GATE}" "${ROOT}/cmake/msvc_flags_guard.cmake" "${ROOT}/cmake/host_platform.cmake" DESTINATION "${R}/cmake")
# Cases (1) and (2) compare with the recorded Windows run-gates.ps1 manifest and commands, so they simulate a Windows host
# (cmake/host_platform.cmake, MG_SIMULATE_HOST); on Windows this equals the real host.
set(SIM_WIN -DMG_SIMULATE_HOST=windows)
file(WRITE "${R}/.gitignore" ".claude/worktrees/\n.autonomy/\n")
file(WRITE "${R}/build/windows-msvc/CMakeCache.txt" "Qt6_DIR:PATH=C:/Qt/6.11.1/msvc2022_64/lib/cmake/Qt6\n")
file(WRITE "${R}/file.txt" "one\n")
git_in("${R}" init -q -b main)
git_in("${R}" add -A)
git_in("${R}" commit -q -m c1)

# (1) shape against the recorded run-gates.ps1 manifest
gate("${R}" rc out ${SIM_WIN} -DGATE_FEATURE=MG-999 -DGATE_WORKTREE=ON -DGATE_STEPS=pass-probe,pass-probe -DGATE_RUN_ID=20990101T000001Z)
check("rc EQUAL 0" "new runner passes probe steps in worktree mode (${rc})")
set(NEW1 "${R}/.autonomy/evidence/MG-999/20990101T000001Z/manifest.json")
check("EXISTS \"${NEW1}\"" "new manifest mirrored into the invoking checkout")
compare(rc out -DMODE=shape "-DOLD=${FIX}/run-gates-ps1-gate-manifest.json" "-DNEW=${NEW1}" "-DREPO_NEW=${R}")
check("rc EQUAL 0" "same keys and key order as the recorded run-gates.ps1 manifest: ${out}")

# (2) default commands, job limit
execute_process(COMMAND "${CMAKE_COMMAND}" -E env --unset=CMAKE_BUILD_PARALLEL_LEVEL "${CMAKE_COMMAND}" ${SIM_WIN} -DGATE_ACTION=commands
                -P "${GATE}" OUTPUT_VARIABLE o ERROR_VARIABLE e)
file(READ "${FIX}/default-step-commands.txt" want)
string(REPLACE "\r\n" "\n" want "${want}")
string(STRIP "${want}" want)
string(STRIP "${o}${e}" got)
check("got STREQUAL want" "default step commands equal run-gates.ps1's:\n${got}")
execute_process(COMMAND "${CMAKE_COMMAND}" -E env CMAKE_BUILD_PARALLEL_LEVEL=8 "${CMAKE_COMMAND}" ${SIM_WIN} -DGATE_ACTION=commands
                -DGATE_STEPS=build-release,core-build-release -P "${GATE}" OUTPUT_VARIABLE o ERROR_VARIABLE e)
string(STRIP "${o}${e}" got)
check("got MATCHES \"windows-msvc-release -j 8.*windows-msvc-core-release -j 8$\""
      "CMAKE_BUILD_PARALLEL_LEVEL=8 limits build jobs: ${got}")

# (3) strict equality of two runs of the same steps (identical empty logs -> equal hashes), commands included
gate("${R}" rc out -DGATE_FEATURE=MG-998 -DGATE_STEPS=pass-probe,fail-probe -DGATE_RUN_ID=20990101T000002Z)
check("rc EQUAL 7" "run A stops at fail-probe with its exit code 7 (${rc})")
gate("${R}" rc out -DGATE_FEATURE=MG-998 -DGATE_STEPS=pass-probe,fail-probe -DGATE_RUN_ID=20990101T000003Z)
set(A "${R}/.autonomy/evidence/MG-998/20990101T000002Z/manifest.json")
set(B "${R}/.autonomy/evidence/MG-998/20990101T000003Z/manifest.json")
compare(rc out "-DOLD=${A}" "-DNEW=${B}" -DSTRICT_LOGS=ON -DCOMMANDS=ON "-DREPO_OLD=${R}" "-DREPO_NEW=${R}")
check("rc EQUAL 0" "two runs of the same steps are equal (strict, logs, commands): ${out}")
file(READ "${B}" btxt)
check("btxt MATCHES \"\\\"exit_code\\\": 7\"" "failed step recorded with exit code 7")

# (4) negative cases
string(REGEX REPLACE "(  \"feature\": [^\n]*\n)(  \"run_id\": [^\n]*\n)" "\\2\\1" swapped "${btxt}")
file(WRITE "${WORK}/swapped.json" "${swapped}")
compare(rc out "-DOLD=${A}" "-DNEW=${WORK}/swapped.json")
check("NOT rc EQUAL 0 AND out MATCHES \"key #0: 'feature' \\\\(old\\\\) vs 'run_id' \\\\(new\\\\)\"" "reordered key detected: ${out}")
string(REGEX REPLACE "  \"kind\": [^\n]*\n" "" missing "${btxt}")
file(WRITE "${WORK}/missing.json" "${missing}")
compare(rc out "-DOLD=${A}" "-DNEW=${WORK}/missing.json")
check("NOT rc EQUAL 0 AND out MATCHES \"'kind' \\\\(old\\\\)\"" "missing key detected: ${out}")
compare(rc out -DMODE=shape "-DOLD=${FIX}/run-gates-ps1-gate-manifest.json" "-DNEW=${WORK}/missing.json")
check("NOT rc EQUAL 0" "missing key detected in shape mode too")
file(APPEND "${R}/.autonomy/evidence/MG-998/20990101T000003Z/pass-probe.log" "tampered\n")
compare(rc out "-DOLD=${A}" "-DNEW=${B}" "-DREPO_NEW=${R}")
check("NOT rc EQUAL 0 AND out MATCHES \"log hash mismatch\"" "tampered log detected: ${out}")

file(REMOVE_RECURSE "${WORK}")
if(failures GREATER 0)
    message(FATAL_ERROR "r6_gate_workflow_manifest_equal: ${failures} failure(s)")
endif()
message("r6_gate_workflow_manifest_equal: OK")
