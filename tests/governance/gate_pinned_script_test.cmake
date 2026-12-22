cmake_minimum_required(VERSION 3.29)
# governance.gate_pinned_script (MG-1285): in worktree mode the pinned commit's own cmake/gate.cmake carries out the gate,
# handed over exactly once, and the manifest names the hash of the script that ran.
#
#   cmake -DROOT=<repo> -DWORK=<scratch dir> [-DGATE_SOURCE=<gate.cmake>] -P gate_pinned_script_test.cmake
#
# Planted only: a miniature git repository with copies of the gate script, its own worktree folder and no token folder
# (GATE_TOKEN_DIR=OFF). Only probe steps run. The machine's gate worktree, gate.lock and evidence are never touched.
# Commits: c1 the gate script as it is (the caller); c2 the candidate: a step "marker-probe" that c1 does not know, and
# another default step list; c0 a gate script from before MG-1285.
# GATE_SOURCE replaces the script under test; the planted faults at the end use the same checks on broken copies.
set(ENV{MG_GATE_PRUNE_TEMP} 0)
set(ENV{MG_SYSTEM_TEMP} 1)
set(failures 0)
set(checks 0)
find_program(GIT git REQUIRED)
if(NOT DEFINED GATE_SOURCE)
    set(GATE_SOURCE "${ROOT}/cmake/gate.cmake")
endif()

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

function(git_in dir out)
    execute_process(COMMAND "${GIT}" -c user.name=fixture -c user.email=fixture@invalid -c core.autocrlf=false ${ARGN}
                    WORKING_DIRECTORY "${dir}" RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE err
                    OUTPUT_STRIP_TRAILING_WHITESPACE)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "git ${ARGN} failed: ${err}")
    endif()
    set(${out} "${o}" PARENT_SCOPE)
endfunction()

# run_gate(<repo> <out rc> <out text> <script> [options]): one gate call; wrapped error text is joined to one line.
function(run_gate R out_rc out_text script)
    execute_process(COMMAND "${CMAKE_COMMAND}" -DGATE_FEATURE=MG-997 -DGATE_JOB_RUNNER=OFF -DGATE_TOKEN_DIR=OFF ${ARGN}
                            -P "${script}"
                    WORKING_DIRECTORY "${R}" RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
    string(REGEX REPLACE "[\r\n]+  +" " " t "${o}${e}")
    set(${out_rc} "${rc}" PARENT_SCOPE)
    set(${out_text} "${t}" PARENT_SCOPE)
endfunction()

function(count_text out text what)
    string(REGEX MATCHALL "${what}" hits "${text}")
    list(LENGTH hits n)
    set(${out} ${n} PARENT_SCOPE)
endfunction()

# The steps ("a,b") and the script hash of a manifest; "none" without one.
function(manifest_facts out_steps out_sha R run)
    set(m "${R}/.autonomy/evidence/MG-997/${run}/manifest.json")
    set(steps "none")
    set(sha "none")
    if(EXISTS "${m}")
        file(READ "${m}" t)
        string(JSON n LENGTH "${t}" steps)
        set(steps "")
        if(n GREATER 0)
            math(EXPR last "${n} - 1")
            foreach(i RANGE ${last})
                string(JSON s GET "${t}" steps ${i} name)
                list(APPEND steps "${s}")
            endforeach()
        endif()
        string(REPLACE ";" "," steps "${steps}")
        string(JSON sha ERROR_VARIABLE err GET "${t}" build gate_script_sha256)
    endif()
    set(${out_steps} "${steps}" PARENT_SCOPE)
    set(${out_sha} "${sha}" PARENT_SCOPE)
endfunction()

function(text_sha out path)
    file(READ "${path}" t)
    string(REPLACE "\r\n" "\n" t "${t}")
    string(SHA256 h "${t}")
    set(${out} "${h}" PARENT_SCOPE)
endfunction()

# make_repo(<dir> <gate script>): commits c0 (old script), c1 (the script) and c2 (the candidate); main stays on c1.
function(make_repo R source)
    file(REMOVE_RECURSE "${R}")
    file(MAKE_DIRECTORY "${R}/cmake")
    file(COPY "${ROOT}/cmake/msvc_flags_guard.cmake" "${ROOT}/cmake/host_platform.cmake" DESTINATION "${R}/cmake")
    file(WRITE "${R}/.gitignore" ".claude/\n.autonomy/\nbuild/\n")
    file(WRITE "${R}/.gitattributes" "* text=auto\n")  # committed with LF, as in the real repository
    file(READ "${source}" t)
    string(REPLACE "\r\n" "\n" t "${t}")
    git_in("${R}" _ init -q -b main)
    string(REPLACE "GATE_SCRIPT_PINNED" "GATE_OLD_NAME" old "${t}")
    file(WRITE "${R}/cmake/gate.cmake" "${old}")
    git_in("${R}" _ add -A)
    git_in("${R}" _ commit -q -m c0)
    git_in("${R}" c0 rev-parse HEAD)
    string(REPLACE "pass-probe fail-probe test-probe)" "pass-probe fail-probe test-probe marker-probe)" cand "${t}")
    string(REPLACE "elseif(step STREQUAL \"pass-probe\")" "elseif(step MATCHES \"^(pass|marker)-probe$\")" cand "${cand}")
    string(REPLACE "set(_GATE_DEFAULT_STEPS configure build-release test-governance test-product)"
                   "set(_GATE_DEFAULT_STEPS marker-probe pass-probe)" cand "${cand}")
    git_in("${R}" _ checkout -q -b candidate)
    file(WRITE "${R}/cmake/gate.cmake" "${cand}")
    git_in("${R}" _ commit -q -a -m c2)
    git_in("${R}" c2 rev-parse HEAD)
    git_in("${R}" _ checkout -q main)
    file(WRITE "${R}/cmake/gate.cmake" "${t}")
    git_in("${R}" _ commit -q -a -m c1)
    foreach(v c0 c2)
        set(${v} "${${v}}" PARENT_SCOPE)
    endforeach()
    text_sha(h1 "${R}/cmake/gate.cmake")
    string(SHA256 h2 "${cand}")
    set(caller_sha "${h1}" PARENT_SCOPE)
    set(candidate_sha "${h2}" PARENT_SCOPE)
endfunction()

file(REMOVE_RECURSE "${WORK}")
set(R "${WORK}/repo")
make_repo("${R}" "${GATE_SOURCE}")
set(G "${R}/cmake/gate.cmake")
check("NOT caller_sha STREQUAL candidate_sha" "the planted candidate's gate script differs from the caller's")

# ---- US1: the candidate's own steps, defaults, hash and exit code
run_gate("${R}" rc o "${G}" -DGATE_COMMIT=${c2} -DGATE_RUN_ID=20990101T000001Z -DGATE_STEPS=marker-probe,pass-probe)
manifest_facts(steps sha "${R}" 20990101T000001Z)
check("rc EQUAL 0 AND steps STREQUAL \"marker-probe,pass-probe\"" "a step only the candidate knows runs (${rc}: ${steps})")
check("sha STREQUAL candidate_sha" "the manifest names the candidate's script (${sha})")
execute_process(COMMAND "${GIT}" cat-file blob "${c2}:cmake/gate.cmake" WORKING_DIRECTORY "${R}"
                OUTPUT_FILE "${WORK}/blob.cmake")
file(SHA256 "${WORK}/blob.cmake" blob_sha)
check("sha STREQUAL blob_sha" "the hash equals that of the committed file")
count_text(n "${o}" "handing over to ")
count_text(ran "${o}" "\\[run \\]")
check("n EQUAL 1 AND ran EQUAL 2" "one hand-over, each step ran once (${n}, ${ran})")

run_gate("${R}" rc o "${G}" -DGATE_COMMIT=${c2} -DGATE_RUN_ID=20990101T000002Z)
manifest_facts(steps sha "${R}" 20990101T000002Z)
check("rc EQUAL 0 AND steps STREQUAL \"marker-probe,pass-probe\"" "no step list: the candidate's default list runs (${steps})")

run_gate("${R}" rc o "${G}" -DGATE_COMMIT=${c2} -DGATE_RUN_ID=20990101T000003Z -DGATE_STEPS=marker-probe,fail-probe)
check("rc EQUAL 7" "a failing step's exit code reaches the caller (${rc})")
run_gate("${R}" rc o "${G}" -DGATE_WORKTREE=ON -DGATE_RESUME=20990101T000003Z)
count_text(n "${o}" "handing over to ")
check("rc EQUAL 7 AND n EQUAL 1 AND o MATCHES \"\\\\[skip\\\\] marker-probe already passed\""
      "a resumed run goes to its own commit's script and skips the passed step (${rc}, ${n})")

# An option with a semicolon and a space arrives unchanged.
run_gate("${R}" rc o "${G}" -DGATE_COMMIT=${c2} -DGATE_RUN_ID=20990101T000004Z "-DGATE_STEPS=marker-probe\; pass-probe")
manifest_facts(steps sha "${R}" 20990101T000004Z)
check("rc EQUAL 0 AND steps STREQUAL \"marker-probe,pass-probe\"" "options are handed over word for word (${steps})")

# The workflow actions: prepare, then step.
set(st "-DGATE_STATE=${WORK}/state.cmake")
run_gate("${R}" rc o "${G}" -DGATE_ACTION=prepare -DGATE_COMMIT=${c2} -DGATE_RUN_ID=20990101T000005Z ${st} -DGATE_STEPS=marker-probe)
count_text(n "${o}" "handing over to ")
check("rc EQUAL 0 AND n EQUAL 1" "prepare is handed over once (${rc}, ${n})")
run_gate("${R}" rc o "${G}" -DGATE_ACTION=step -DGATE_STEP=marker-probe ${st})
count_text(n "${o}" "handing over to ")
manifest_facts(steps sha "${R}" 20990101T000005Z)
check("rc EQUAL 0 AND n EQUAL 1 AND steps STREQUAL \"marker-probe\" AND sha STREQUAL candidate_sha"
      "a step action is handed over once and recorded with the candidate's hash (${rc}, ${n}, ${steps})")

# An old commit is refused before any step, with the remedy.
run_gate("${R}" rc o "${G}" -DGATE_COMMIT=${c0} -DGATE_RUN_ID=20990101T000006Z -DGATE_STEPS=pass-probe)
check("NOT rc EQUAL 0 AND o MATCHES \"the gate script of ${c0} cannot take over\" AND o MATCHES \"from a checkout at that commit\" AND NOT o MATCHES \"\\\\[run \\\\]\""
      "a commit from before the hand-over is refused with the remedy")

# ---- US2: the guard
set(W "${R}/.claude/worktrees/gate")
git_in("${W}" _ checkout -q --detach ${c2})
run_gate("${R}" rc o "${W}/cmake/gate.cmake" "-DGATE_REPO=${R}" -DGATE_COMMIT=${c2} -DGATE_RUN_ID=20990101T000007Z
         -DGATE_STEPS=marker-probe -DGATE_SCRIPT_PINNED=ON)
count_text(n "${o}" "handing over to ")
count_text(ran "${o}" "\\[run \\]")
check("rc EQUAL 0 AND n EQUAL 0 AND ran EQUAL 1" "with the guard the pinned script runs once itself (${rc}, ${n}, ${ran})")
run_gate("${R}" rc o "${G}" -DGATE_COMMIT=${c2} -DGATE_RUN_ID=20990101T000008Z -DGATE_STEPS=pass-probe -DGATE_SCRIPT_PINNED=ON)
check("NOT rc EQUAL 0 AND o MATCHES \"this script is not the one of ${c2}\" AND NOT o MATCHES \"\\\\[run \\\\]\""
      "the guard on another commit's script is refused before any step")

# ---- no worktree: no hand-over, the hash of the script that ran, also when it has CRLF line ends
run_gate("${R}" rc o "${G}" -DGATE_RUN_ID=20990101T000009Z -DGATE_STEPS=pass-probe)
manifest_facts(steps sha "${R}" 20990101T000009Z)
check("rc EQUAL 0 AND sha STREQUAL caller_sha AND NOT o MATCHES \"handing over\"" "no worktree mode: no hand-over, the caller's own hash")
file(READ "${G}" t)
string(REPLACE "\r\n" "\n" t "${t}")
string(REPLACE "\n" "\r\n" t "${t}")
file(WRITE "${WORK}/crlf.cmake" "${t}")
file(COPY_FILE "${WORK}/crlf.cmake" "${G}")
run_gate("${R}" rc o "${G}" -DGATE_RUN_ID=20990101T000010Z -DGATE_STEPS=pass-probe)
manifest_facts(steps sha "${R}" 20990101T000010Z)
check("rc EQUAL 0 AND sha STREQUAL caller_sha" "CRLF line ends give the same hash")

# ---- planted faults: the checks above fail on broken scripts
file(READ "${GATE_SOURCE}" t)
string(REPLACE "\r\n" "\n" t "${t}")
# (1) no hand-over: the caller judges and runs the steps itself.
string(REPLACE "function(_gate_hand_over)\n" "function(_gate_hand_over)\n    return()\n" bad "${t}")
file(WRITE "${WORK}/bad1.cmake" "${bad}")
make_repo("${WORK}/f1" "${WORK}/bad1.cmake")
run_gate("${WORK}/f1" rc o "${WORK}/f1/cmake/gate.cmake" -DGATE_COMMIT=${c2} -DGATE_RUN_ID=20990101T000001Z -DGATE_STEPS=marker-probe)
run_gate("${WORK}/f1" rc2 o "${WORK}/f1/cmake/gate.cmake" -DGATE_COMMIT=${c2} -DGATE_RUN_ID=20990101T000002Z -DGATE_STEPS=pass-probe)
manifest_facts(steps sha "${WORK}/f1" 20990101T000002Z)
check("NOT bad STREQUAL t AND NOT rc EQUAL 0 AND rc2 EQUAL 0 AND NOT sha STREQUAL candidate_sha"
      "planted fault 1 (no hand-over) is caught by the marker step and by the hash")
# (2) the guard is ignored: the script hands over again; a third generation is stopped by its own refusal here.
string(REPLACE "    if(pinned)\n        _gate_script_sha(own" "    if(FALSE)\n        _gate_script_sha(own" bad "${t}")
string(REPLACE "    set(args \"\")\n    math(EXPR last \"\${CMAKE_ARGC} - 1\")"
               "    math(EXPR depth \"\$ENV{MG_PLANTED_DEPTH} + 1\")\n    set(ENV{MG_PLANTED_DEPTH} \${depth})\n    if(depth GREATER 3)\n        _gate_fail(\"planted loop\")\n    endif()\n    set(args \"\")\n    math(EXPR last \"\${CMAKE_ARGC} - 1\")" bad "${bad}")
file(WRITE "${WORK}/bad2.cmake" "${bad}")
make_repo("${WORK}/f2" "${WORK}/bad2.cmake")
set(ENV{MG_PLANTED_DEPTH} 0)
run_gate("${WORK}/f2" rc o "${WORK}/f2/cmake/gate.cmake" -DGATE_COMMIT=${c2} -DGATE_RUN_ID=20990101T000001Z -DGATE_STEPS=marker-probe)
count_text(n "${o}" "handing over to ")
check("n GREATER 1 AND NOT rc EQUAL 0" "planted fault 2 (guard ignored) is caught by the hand-over count (${n})")

file(REMOVE_RECURSE "${WORK}")
if(failures GREATER 0)
    message(FATAL_ERROR "gate_pinned_script: ${failures} of ${checks} checks failed")
endif()
message("gate_pinned_script: OK (${checks} checks)")
