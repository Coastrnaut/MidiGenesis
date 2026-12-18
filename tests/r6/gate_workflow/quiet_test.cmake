# governance.gate_quiet (MG-3465): cmake/gate.cmake refuses to start a gate (run or prepare action) while the quiet
# marker <token dir>/QUIET exists, naming the marker's path and first line, before gate.lock, a run folder, gate.owner or
# any step; a step action (a workflow already started) and the dry commands action are not refused; without the marker,
# and with the token folder switched off, nothing changes. The wrapper side (cmake/build_token.cmake) is
# governance.build_token cases 31-34.
#
#   cmake -DROOT=<repo> -DWORK=<scratch dir> -P quiet_test.cmake
#
# Runs on a private copy of gate.cmake in a temporary git repository with a private token folder: the shared
# .claude/worktrees/build-tokens folder and the repository's .autonomy are never touched.
cmake_minimum_required(VERSION 3.25)
set(ENV{MG_GATE_PRUNE_TEMP} 0)
set(ENV{MG_BUILD_TOKEN_DIR} "")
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

file(REMOVE_RECURSE "${WORK}")
set(R "${WORK}/repo")
set(T "${WORK}/tok")
file(MAKE_DIRECTORY "${R}/cmake" "${T}")
file(COPY "${ROOT}/cmake/gate.cmake" "${ROOT}/cmake/msvc_flags_guard.cmake" DESTINATION "${R}/cmake")
file(WRITE "${R}/.gitignore" ".claude/worktrees/\n.autonomy/\nbuild/\n")
git_in("${R}" init -q -b main)
git_in("${R}" add -A)
git_in("${R}" commit -q -m c1)

# gate(<result var prefix> <args...>): one gate.cmake run in the private repository.
function(gate prefix)
    execute_process(COMMAND "${CMAKE_COMMAND}" ${ARGN} -P "${R}/cmake/gate.cmake"
                    WORKING_DIRECTORY "${R}" RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
    string(REGEX REPLACE "[ \t\r\n]+" " " msg "${o}${e}")
    set(${prefix}_rc ${rc} PARENT_SCOPE)
    set(${prefix}_msg "${msg}" PARENT_SCOPE)
endfunction()

# 1. A run with the marker: refused, path and first line named, nothing written, lock not taken.
file(WRITE "${T}/QUIET" "timing E06, planted\nsecond line not shown\n")
gate(a -DGATE_ACTION=run -DGATE_FEATURE=MG-996 -DGATE_STEPS=pass-probe "-DGATE_TOKEN_DIR=${T}")
check("NOT a_rc EQUAL 0" "a run with the marker exits non-zero (exit ${a_rc})")
string(FIND "${a_msg}" "quiet stretch: ${T}/QUIET exists (timing E06, planted)" p)
check("p GREATER -1" "the refusal names the marker's path and first line")
string(FIND "${a_msg}" "second line not shown" p2)
check("p2 EQUAL -1" "only the first line is shown")
check("NOT EXISTS \"${R}/.autonomy/evidence/MG-996\"" "no run folder is written")
check("NOT EXISTS \"${T}/gate.owner\"" "no gate.owner is written")
string(FIND "${a_msg}" "[gate] holding" p3)
check("p3 EQUAL -1" "gate.lock is not taken")

# 2. A prepare action with the marker: refused.
gate(b -DGATE_ACTION=prepare -DGATE_FEATURE=MG-996 -DGATE_STEPS=pass-probe "-DGATE_TOKEN_DIR=${T}")
string(FIND "${b_msg}" "quiet stretch" p)
check("NOT b_rc EQUAL 0 AND p GREATER -1" "a prepare action with the marker is refused (exit ${b_rc})")

# 3. An empty marker still refuses and names the path.
file(WRITE "${T}/QUIET" "")
gate(c -DGATE_ACTION=run -DGATE_FEATURE=MG-996 -DGATE_STEPS=pass-probe "-DGATE_TOKEN_DIR=${T}")
string(FIND "${c_msg}" "quiet stretch: ${T}/QUIET exists;" p)
check("NOT c_rc EQUAL 0 AND p GREATER -1" "an empty marker refuses and names the path (exit ${c_rc})")

# 4. A step action (a workflow already started) is not refused by the marker.
file(WRITE "${T}/QUIET" "timing E06, planted\n")
gate(d -DGATE_ACTION=step -DGATE_STEP=pass-probe -DGATE_FEATURE=MG-995 "-DGATE_TOKEN_DIR=${T}")
string(FIND "${d_msg}" "quiet stretch" p)
check("p EQUAL -1" "a step action is not refused by the marker")

# 5. The dry commands action is not refused.
gate(e -DGATE_ACTION=commands "-DGATE_TOKEN_DIR=${T}")
string(FIND "${e_msg}" "quiet stretch" p)
check("e_rc EQUAL 0 AND p EQUAL -1" "the commands action is not refused (exit ${e_rc})")

# 6. The token folder switched off: no marker is read.
gate(f -DGATE_ACTION=run -DGATE_FEATURE=MG-994 -DGATE_STEPS=pass-probe -DGATE_TOKEN_DIR=OFF)
string(FIND "${f_msg}" "quiet stretch" p)
check("f_rc EQUAL 0 AND p EQUAL -1" "GATE_TOKEN_DIR=OFF is not refused (exit ${f_rc})")

# 7. Without the marker the same run passes and writes its run folder.
file(REMOVE "${T}/QUIET")
gate(g -DGATE_ACTION=run -DGATE_FEATURE=MG-996 -DGATE_STEPS=pass-probe "-DGATE_TOKEN_DIR=${T}")
check("g_rc EQUAL 0" "without the marker the pass-probe run passes (exit ${g_rc}): ${g_msg}")
check("EXISTS \"${R}/.autonomy/evidence/MG-996\"" "without the marker the run folder is written")

if(failures GREATER 0)
    message(FATAL_ERROR "gate_quiet: ${failures} of ${checks} checks failed")
endif()
message("gate_quiet: OK (${checks} checks)")
