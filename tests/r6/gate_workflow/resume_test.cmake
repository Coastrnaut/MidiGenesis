# governance.r6_gate_workflow_resume (MG-841, R6-265): the `gate` workflow preset and resume of cmake/gate.cmake.
#
#   cmake -DROOT=<repo> -DWORK=<scratch dir> -P resume_test.cmake
#
# Runs on private git repositories with copies of CMakeLists.txt, CMakePresets.json and cmake/gate.cmake; only probe
# steps run, no product tree is configured or built.
# Cases: default step list (six steps in order); missing feature id fails at configure without evidence; unknown step
# refused; workflow stops after a failing step and resumes with MG_GATE_RESUME; interrupted run resumed; failed run
# resumed with its recorded list; different step list refused; stale source refused; repro PASS/FAIL; preflight.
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

# run <dir> <out_rc> <out_text> <command...>
function(run dir out_rc out_text)
    execute_process(COMMAND ${ARGN} WORKING_DIRECTORY "${dir}" RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
    set(${out_rc} "${rc}" PARENT_SCOPE)
    # FATAL_ERROR messages are wrapped at about 80 columns: join wrapped lines so messages match as one line
    string(REGEX REPLACE "[\r\n]+  +" " " t "${o}${e}")
    set(${out_text} "${t}" PARENT_SCOPE)
endfunction()

function(new_repo dir)
    file(REMOVE_RECURSE "${dir}")
    file(MAKE_DIRECTORY "${dir}/cmake")
    file(COPY "${ROOT}/cmake/gate.cmake" "${ROOT}/cmake/msvc_flags_guard.cmake" DESTINATION "${dir}/cmake")
    file(COPY "${ROOT}/CMakeLists.txt" "${ROOT}/CMakePresets.json" DESTINATION "${dir}")
    file(WRITE "${dir}/.gitignore" ".claude/worktrees/\n.autonomy/\nbuild/\n")
    file(WRITE "${dir}/file.txt" "one\n")
    git_in("${dir}" init -q -b main)
    git_in("${dir}" add -A)
    git_in("${dir}" commit -q -m c1)
endfunction()

function(manifest_text dir feature run out)
    set(m "${dir}/.autonomy/evidence/${feature}/${run}/manifest.json")
    if(EXISTS "${m}")
        file(READ "${m}" t)
    else()
        set(t "")
    endif()
    set(${out} "${t}" PARENT_SCOPE)
endfunction()

file(REMOVE_RECURSE "${WORK}")
set(R "${WORK}/main")
new_repo("${R}")
set(GATE "${R}/cmake/gate.cmake")

# --- workflow: default list, missing feature id, unknown step --------------------------------------------------
foreach(v MG_GATE_FEATURE MG_GATE_STEPS MG_GATE_RESUME MG_GATE_COMMIT MG_GATE_WORKTREE MG_GATE_TEST_REGEX MG_GATE_PRESET_FAMILY)
    unset(ENV{${v}})
endforeach()
run("${R}" rc out "${CMAKE_COMMAND}" --preset gate)
check("NOT rc EQUAL 0 AND out MATCHES \"MG_GATE_FEATURE is missing or malformed\"" "missing feature id stops at configure")
check("NOT EXISTS \"${R}/.autonomy\"" "no evidence written without a feature id")

set(ENV{MG_GATE_FEATURE} MG-997)
run("${R}" rc out "${CMAKE_COMMAND}" --preset gate)
check("rc EQUAL 0" "gate driver configures with a feature id")
run("${R}" rc out "${CMAKE_CTEST_COMMAND}" --preset gate -N)
string(REGEX MATCHALL "Test +#[0-9]+: [^\r\n]+" listed "${out}")
string(REGEX REPLACE "Test +#[0-9]+: " "" listed "${listed}")
string(REPLACE ";" "," listed "${listed}")
check("listed STREQUAL \"gate.prepare,gate.configure,gate.build-release,gate.test-governance,gate.test-product\""
      "default workflow lists the four fast-gate steps in order (owner decision 96, fail-fast test-governance): ${listed}")
check("NOT EXISTS \"${R}/.autonomy\"" "listing the steps runs nothing")

set(ENV{MG_GATE_STEPS} "pass-probe,no-such-step")
run("${R}" rc out "${CMAKE_COMMAND}" --preset gate)
check("NOT rc EQUAL 0 AND out MATCHES \"Unknown step 'no-such-step'\"" "unknown step refused before any step")

# --- workflow end to end: stop after a failing step, resume with MG_GATE_RESUME ---------------------------------
set(ENV{MG_GATE_STEPS} "pass-probe,fail-probe,pass-probe2")
run("${R}" rc out "${CMAKE_COMMAND}" --preset gate)
check("NOT rc EQUAL 0" "pass-probe2 is not a step name (refused)")
# a three-step chain where the middle step fails: the last step must not run
set(ENV{MG_GATE_STEPS} "pass-probe,fail-probe,configure")
run("${R}" rc out "${CMAKE_COMMAND}" --workflow --preset gate)
check("NOT rc EQUAL 0" "workflow exits non-zero when a step fails")
check("out MATCHES \"gate.fail-probe [.]+[*]+Failed\"" "fail-probe reported as failed")
check("out MATCHES \"gate.configure [.]+[*]+Not Run\"" "the step after the failure does not run")
check("out MATCHES \"MG_GATE_RESUME=[0-9]+T[0-9]+Z cmake --workflow --preset gate\"" "resume command printed")
string(REGEX MATCH "MG_GATE_RESUME=([0-9]+T[0-9]+Z)" _m "${out}")
set(RUN1 "${CMAKE_MATCH_1}")
manifest_text("${R}" MG-997 "${RUN1}" m1)
check("m1 MATCHES \"\\\"name\\\": \\\"pass-probe\\\"[^}]*\\\"exit_code\\\": 0\"" "pass-probe recorded as passed")
check("m1 MATCHES \"\\\"name\\\": \\\"fail-probe\\\"[^}]*\\\"exit_code\\\": 7\"" "fail-probe recorded with exit code 7")
check("NOT m1 MATCHES \"\\\"name\\\": \\\"configure\\\"\"" "configure never recorded")
unset(ENV{MG_GATE_STEPS})
set(ENV{MG_GATE_RESUME} "${RUN1}")
run("${R}" rc out "${CMAKE_COMMAND}" --workflow --preset gate)
check("NOT rc EQUAL 0" "resumed workflow still fails at fail-probe")
check("out MATCHES \"steps pass-probe,fail-probe,configure\"" "resumed workflow registers the recorded step list")
check("out MATCHES \"\\\\[skip\\\\] pass-probe already passed in run ${RUN1}\"" "resumed workflow skips the passed step")
check("out MATCHES \"\\\\[run \\\\] cmake -DGATE_ACTION=probe -DGATE_PROBE_EXIT=7\"" "resumed workflow re-runs the failed step")
unset(ENV{MG_GATE_RESUME})
unset(ENV{MG_GATE_FEATURE})

# --- direct runner: interrupted run ------------------------------------------------------------------------------
set(RUN2 20990101T000010Z)
run("${R}" rc out "${CMAKE_COMMAND}" -DGATE_FEATURE=MG-996 -DGATE_RUN_ID=${RUN2} -DGATE_STEPS=pass-probe,fail-probe
    "-DGATE_STATE=${WORK}/state.cmake" -DGATE_ACTION=prepare -P "${GATE}")
check("rc EQUAL 0" "prepare of an interrupted run")
run("${R}" rc out "${CMAKE_COMMAND}" "-DGATE_STATE=${WORK}/state.cmake" -DGATE_ACTION=step -DGATE_STEP=pass-probe -P "${GATE}")
check("rc EQUAL 0" "first step of the interrupted run passes; the run then stops (interruption)")
manifest_text("${R}" MG-996 "${RUN2}" m2)
check("m2 MATCHES \"\\\"requested_steps\\\": \\\\[[^]]*pass-probe[^]]*fail-probe\" AND NOT m2 MATCHES \"\\\"name\\\": \\\"fail-probe\\\"\""
      "interrupted manifest: both steps requested, one recorded")
run("${R}" rc out "${CMAKE_COMMAND}" -DGATE_FEATURE=MG-996 -DGATE_RESUME=${RUN2} -P "${GATE}")
check("rc EQUAL 7" "resumed interrupted run runs the missing step (exit 7)")
check("out MATCHES \"\\\\[resume\\\\] run ${RUN2} steps: pass-probe,fail-probe\"" "resume reuses the recorded step list")
check("out MATCHES \"\\\\[skip\\\\] pass-probe already passed\" AND NOT out MATCHES \"DGATE_PROBE_EXIT=0\"" "resume re-runs 0 passed steps")

# --- direct runner: failed run, list mismatch, older manifest -----------------------------------------------------
run("${R}" rc out "${CMAKE_COMMAND}" -DGATE_FEATURE=MG-996 -DGATE_RESUME=${RUN2} -DGATE_STEPS=pass-probe -P "${GATE}")
check("NOT rc EQUAL 0 AND out MATCHES \"was started with steps 'pass-probe,fail-probe' but steps is 'pass-probe'\"" "a different step list is refused")
run("${R}" rc out "${CMAKE_COMMAND}" -DGATE_FEATURE=MG-996 -DGATE_RESUME=${RUN2} -DGATE_STEPS=pass-probe,fail-probe -P "${GATE}")
check("rc EQUAL 7 AND out MATCHES \"\\\\[skip\\\\] pass-probe\"" "the same explicit list is accepted")
# --- attempts: a re-run step keeps its earlier logs and the manifest lists every attempt (2026-12-25) -------------
set(D2 "${R}/.autonomy/evidence/MG-996/${RUN2}")
manifest_text("${R}" MG-996 "${RUN2}" ma)
check("EXISTS \"${D2}/fail-probe-attempt-1.log\" AND EXISTS \"${D2}/fail-probe.log\" AND NOT EXISTS \"${D2}/fail-probe-attempt-2.log\""
      "the first attempt's log is kept as fail-probe-attempt-1.log; the newest attempt writes fail-probe.log")
check("NOT EXISTS \"${D2}/pass-probe-attempt-1.log\"" "a skipped step keeps its one log")
check("ma MATCHES \"\\\"step\\\": \\\"fail-probe\\\",[^}]*\\\"attempt\\\": 1,[^}]*\\\"exit_code\\\": 7,[^}]*fail-probe-attempt-1[.]log\"
      AND ma MATCHES \"\\\"attempt\\\": 2,[^}]*\\\"exit_code\\\": 7,[^}]*/fail-probe[.]log\" AND NOT ma MATCHES \"\\\"attempt\\\": 3\"
      AND NOT ma MATCHES \"\\\"step\\\": \\\"pass-probe\\\"\""
      "step_attempts lists both attempts of fail-probe with exit codes and logs, and no step that ran once")
check("ma MATCHES \"\\\"name\\\": \\\"fail-probe\\\",[^}]*\\\"log\\\": \\\"[^\\\"]*/fail-probe[.]log\\\"\"" "the steps entry still names fail-probe.log")
file(SHA256 "${D2}/fail-probe-attempt-1.log" s1)
check("ma MATCHES \"fail-probe-attempt-1[.]log\\\",[^}]*\\\"log_sha256\\\": \\\"${s1}\\\"\"" "the kept log matches its recorded hash")
# A run stopped during the step: attempt 3 had moved attempt 2's log aside, wrote part of its own log and never
# reached the manifest, which still names fail-probe.log for attempt 2.
file(RENAME "${D2}/fail-probe.log" "${D2}/fail-probe-attempt-2.log")
file(WRITE "${D2}/fail-probe.log" "stopped during the step\n")
run("${R}" rc out "${CMAKE_COMMAND}" -DGATE_FEATURE=MG-996 -DGATE_RESUME=${RUN2} -P "${GATE}")
manifest_text("${R}" MG-996 "${RUN2}" ma)
check("rc EQUAL 7 AND EXISTS \"${D2}/fail-probe-attempt-2.log\" AND EXISTS \"${D2}/fail-probe-attempt-3.log\" AND EXISTS \"${D2}/fail-probe.log\""
      "the recorded attempt 2 and the unrecorded attempt 3 are both kept")
check("ma MATCHES \"\\\"attempt\\\": 3,[^}]*\\\"exit_code\\\": null,[^}]*fail-probe-attempt-3[.]log[^}]*\\\"duration_s\\\": null\"
      AND ma MATCHES \"\\\"attempt\\\": 4,[^}]*\\\"exit_code\\\": 7\" AND ma MATCHES \"\\\"attempt\\\": 2,[^}]*fail-probe-attempt-2[.]log\""
      "the stopped attempt is listed with a null exit code; attempt 4 is the newest")
file(READ "${D2}/fail-probe-attempt-3.log" a3)
check("a3 STREQUAL \"stopped during the step\\n\"" "the stopped attempt's log is kept unchanged")
manifest_text("${R}" MG-996 "${RUN2}" m3)
string(REGEX REPLACE "  \"requested_steps\": \\[[^]]*\\],\n" "" m3old "${m3}")
file(WRITE "${R}/.autonomy/evidence/MG-996/${RUN2}/manifest.json" "${m3old}")
run("${R}" rc out "${CMAKE_COMMAND}" -DGATE_FEATURE=MG-996 -DGATE_RESUME=${RUN2} -P "${GATE}")
check("rc EQUAL 7 AND out MATCHES \"\\\\[skip\\\\] pass-probe\" AND NOT out MATCHES \"preset windows-msvc\""
      "an older manifest without requested_steps resumes with its recorded steps, never the default list")

# --- stale source ----------------------------------------------------------------------------------------------
file(WRITE "${R}/file.txt" "two\n")
git_in("${R}" commit -q -am c2)
run("${R}" rc out "${CMAKE_COMMAND}" -DGATE_FEATURE=MG-996 -DGATE_RESUME=${RUN2} -P "${GATE}")
check("NOT rc EQUAL 0 AND out MATCHES \"Resume refused: run ${RUN2} tested [0-9a-f]+ but HEAD is [0-9a-f]+ \\\\(stale source\\\\)\""
      "resume at another commit refused (stale source)")

# --- repro on small languages-free projects ---------------------------------------------------------------------
set(P "${WORK}/repro")
file(MAKE_DIRECTORY "${P}")
file(WRITE "${P}/stamp.cmake" "string(TIMESTAMP t \"%s%f\" UTC)\nfile(WRITE \"\${OUT}\" \"\${t}\")\n")
file(WRITE "${P}/CMakeLists.txt" "cmake_minimum_required(VERSION 3.25)\nproject(repro LANGUAGES NONE)\n"
    "add_custom_command(OUTPUT \"\${CMAKE_BINARY_DIR}/fixed.txt\" COMMAND \"\${CMAKE_COMMAND}\" -E copy \"\${CMAKE_SOURCE_DIR}/stamp.cmake\" \"\${CMAKE_BINARY_DIR}/fixed.txt\" DEPENDS \"\${CMAKE_SOURCE_DIR}/stamp.cmake\")\n"
    "add_custom_target(fixed ALL DEPENDS \"\${CMAKE_BINARY_DIR}/fixed.txt\")\n"
    "add_custom_target(stamp ALL COMMAND \"\${CMAKE_COMMAND}\" \"-DOUT=\${CMAKE_BINARY_DIR}/stamp.txt\" -P \"\${CMAKE_SOURCE_DIR}/stamp.cmake\")\n")
file(WRITE "${P}/CMakePresets.json" "{\"version\": 6, \"configurePresets\": [{\"name\": \"p\", \"binaryDir\": \"\${sourceDir}/build/p\"}],
 \"buildPresets\": [{\"name\": \"p-release\", \"configurePreset\": \"p\", \"configuration\": \"Release\"}]}\n")
run("${P}" rc out "${CMAKE_COMMAND}" --preset p)
check("rc EQUAL 0" "repro fixture project configures")
run("${P}" rc out "${CMAKE_COMMAND}" -DGATE_ACTION=repro -DGATE_REPRO_PRESET=p-release "-DGATE_REPRO_DIR=${P}"
    -DGATE_REPRO_TARGETS=build/p/fixed.txt -P "${ROOT}/cmake/gate.cmake")
check("rc EQUAL 0 AND out MATCHES \"IDENTICAL build/p/fixed.txt\" AND out MATCHES \"reproducible: PASS\"" "repro passes for identical outputs: ${out}")
run("${P}" rc out "${CMAKE_COMMAND}" -DGATE_ACTION=repro -DGATE_REPRO_PRESET=p-release "-DGATE_REPRO_DIR=${P}"
    "-DGATE_REPRO_TARGETS=build/p/fixed.txt,build/p/stamp.txt" -P "${ROOT}/cmake/gate.cmake")
check("rc EQUAL 1 AND out MATCHES \"DIFFERENT build/p/stamp.txt\" AND out MATCHES \"reproducible: FAIL\"" "repro fails for differing outputs: ${out}")

# --- preflight ---------------------------------------------------------------------------------------------------
run("${WORK}" rc out "${CMAKE_COMMAND}" -DGATE_ACTION=preflight "-DGATE_REPO=${ROOT}" "-DGATE_PREFLIGHT_DIR=${WORK}/pf"
    "-DGATE_OUT=${WORK}/preflight.json" -P "${ROOT}/cmake/gate.cmake")
file(READ "${WORK}/preflight.json" pf)
check("rc EQUAL 0 AND pf MATCHES \"\\\"ok\\\": true\" AND pf MATCHES \"\\\"cxx_compiler\\\": \\\"[A-Za-z]+ [0-9]\" AND pf MATCHES \"\\\"qt_kit\\\": \\\".+\\\"\""
      "preflight finds compiler, CMake, Git and the Qt kit: ${pf}")
run("${WORK}" rc out "${CMAKE_COMMAND}" -DGATE_PREFLIGHT_GENERATOR=NoSuchGenerator -DGATE_ACTION=preflight
    "-DGATE_REPO=${ROOT}" "-DGATE_PREFLIGHT_DIR=${WORK}/pf2" -DGATE_PREFLIGHT_NO_QT=ON -P "${ROOT}/cmake/gate.cmake")
check("rc EQUAL 1 AND out MATCHES \"no C[+][+]20 compiler found\"" "preflight fails and names the missing compiler: ${out}")

file(REMOVE_RECURSE "${WORK}")
if(failures GREATER 0)
    message(FATAL_ERROR "r6_gate_workflow_resume: ${failures} failure(s)")
endif()
message("r6_gate_workflow_resume: OK")
