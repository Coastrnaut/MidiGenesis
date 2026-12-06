# MG-892 governance.r6_operator_clock: `op plan` and `op run` take `--clock T`. Two sessions of the same name in two
# session folders, planned and run with the same pinned clock on the MG-666 planted root (entry E93), give
# byte-identical plans, runner files and transcripts; the runner's wall-clock fields equal T; an agent-free replay of a
# pinned session is `replayed`; an invalid clock exits 5 (`op.validation.clock`, field clock) before a session is created
# or a child started; `--clock` without a value exits 2. `cmake -P` with -DPYTHON -DREPO -DBIN -DWORK; offline.
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
include("${CMAKE_CURRENT_LIST_DIR}/op_common.cmake")
foreach(v PYTHON REPO BIN WORK)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "r6_operator_clock: -D${v} is required")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(T 2026-01-01T00:00:00Z)
# One planted root per session (a, b) and one for the replay (x): the runner keeps every song folder and never
# overwrites one, so two runs pinned to the same clock in one root get distinct folders (<utc>, <utc>-2, ...).
foreach(side a b x)
    execute_process(COMMAND "${PYTHON}" -I "${REPO}/tests/r6/runner/plant.py" --write-root "${WORK}/root-${side}"
                    RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT code EQUAL 0)
        message(FATAL_ERROR "r6_operator_clock: planting the runner root ${side} failed: ${out}${err}")
    endif()
endforeach()
set(root "${WORK}/root-a")

# mg_clk_error(<prefix> <code> <label>): the refusal names op.validation.clock and field clock.
function(mg_clk_error prefix want label)
    string(JSON got ERROR_VARIABLE jerr GET "${${prefix}_OUT}" error code)
    string(JSON msg ERROR_VARIABLE jerr2 GET "${${prefix}_OUT}" error message)
    if(NOT got STREQUAL want OR NOT msg MATCHES "field clock")
        mg_op_fail("${label}: error '${got}' '${msg}', expected ${want} naming field clock")
    endif()
    set(MG_OP_FAILURES "${MG_OP_FAILURES}" PARENT_SCOPE)
endfunction()

# 1. Two pinned sessions (same name, two session folders).
foreach(side a b)
    set(S --session clk --sessions "${WORK}/sessions-${side}" --root "${WORK}/root-${side}")
    mg_op(p_${side} plan E93 ${S} --dev-bin "${BIN}" --clock ${T})
    mg_op_expect(p_${side} 0 completed "op plan E93 --clock (${side})")
    mg_op(r_${side} run ${S} --clock ${T})
    mg_op_expect(r_${side} 0 completed "op run --clock (${side})")
endforeach()
set(A "${WORK}/sessions-a/clk")
set(B "${WORK}/sessions-b/clk")
file(GLOB_RECURSE files_a RELATIVE "${A}" "${A}/plan.json" "${A}/transcript.jsonl" "${A}/chain-head.txt"
     "${A}/scratch/plan/*" "${A}/scratch/run/*")
list(SORT files_a)
list(LENGTH files_a n_files)
if(n_files LESS 8)
    mg_op_fail("only ${n_files} files to compare in the pinned session")
endif()
set(n_same 0)
foreach(f IN LISTS files_a)
    if(NOT EXISTS "${B}/${f}")
        mg_op_fail("${f} is missing in the second pinned session")
        continue()
    endif()
    file(SHA256 "${A}/${f}" ha)
    file(SHA256 "${B}/${f}" hb)
    if(ha STREQUAL hb)
        math(EXPR n_same "${n_same} + 1")
    else()
        mg_op_fail("${f} differs between two sessions pinned to the same clock")
    endif()
endforeach()

# 2. The runner's wall-clock fields (manifest.json started_utc/ended_utc) equal the pinned clock; the plan's runner
# argv carries it.
foreach(dir plan run)
    file(READ "${A}/scratch/${dir}/manifest.json" res)
    foreach(field started_utc ended_utc)
        string(JSON v ERROR_VARIABLE jerr GET "${res}" ${field})
        if(NOT v STREQUAL T)
            mg_op_fail("scratch/${dir}/manifest.json ${field} '${v}', expected ${T}")
        endif()
    endforeach()
endforeach()
file(READ "${A}/plan.json" plan)
if(NOT plan MATCHES "\"--clock\",\"${T}\"")
    mg_op_fail("plan.json runner_argv does not carry --clock ${T}")
endif()

# 3. An agent-free replay of a pinned session matches.
mg_op(x replay --session clk --sessions "${WORK}/sessions-a" --root "${WORK}/root-x" --fresh "${WORK}/fresh-a")
mg_op_expect(x 0 replayed "op replay of a pinned session")

# 4. Refusals before anything runs.
set(S --session bad --sessions "${WORK}/sessions-bad" --root "${root}")
mg_op(i1 plan E93 ${S} --dev-bin "${BIN}" --clock 2026-13-01T00:00:00Z)
mg_op_expect(i1 5 - "op plan with an impossible date")
mg_clk_error(i1 op.validation.clock "op plan with an impossible date")
if(EXISTS "${WORK}/sessions-bad/bad")
    mg_op_fail("a refused op plan created its session folder")
endif()
mg_op(i2 plan E93 ${S} --dev-bin "${BIN}" --clock "2026-01-01 00:00:00")
mg_op_expect(i2 5 - "op plan with a malformed clock")
mg_clk_error(i2 op.validation.clock "op plan with a malformed clock")
# The wrapper logs a refusal of an existing session as a `rejected` record (MG-737); no child record is appended.
file(STRINGS "${A}/transcript.jsonl" before_lines)
mg_op(i3 run --session clk --sessions "${WORK}/sessions-a" --root "${root}" --clock yesterday)
mg_op_expect(i3 5 - "op run with an invalid clock")
mg_clk_error(i3 op.validation.clock "op run with an invalid clock")
file(STRINGS "${A}/transcript.jsonl" after_lines)
list(LENGTH before_lines nb)
list(LENGTH after_lines na)
math(EXPR nadd "${na} - ${nb}")
set(last "")
if(na GREATER 0)
    list(GET after_lines -1 last)
endif()
if(NOT nadd EQUAL 1 OR NOT last MATCHES "\"kind\":\"rejected\"" OR NOT last MATCHES "op\\.validation\\.clock")
    mg_op_fail("a refused op run appended ${nadd} record(s), expected one rejected op.validation.clock record and no child record")
endif()
mg_op(i4 run --session clk --sessions "${WORK}/sessions-a" --root "${root}" --clock)
mg_op_expect(i4 2 - "op run --clock without a value")

mg_op_report(r6_operator_clock "${n_same}/${n_files} files identical across two pinned sessions; wall-clock fields = ${T}; replay replayed; 4 refusals")
