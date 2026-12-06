# MG-729 (R6-182) governance.r6_operator_wrapper_schema: `op studio` checks the command words and parameters against
# the session's catalog before any process starts: an unknown command or op option exits 2, an invalid parameter exits
# 5 naming the field, and the transcript gains no child. `cmake -P` with -DPYTHON -DREPO -DBIN -DWORK; offline.
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
include("${CMAKE_CURRENT_LIST_DIR}/op_common.cmake")
foreach(v PYTHON REPO BIN WORK)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "r6_operator_wrapper_schema: -D${v} is required")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(S --session schema --sessions "${WORK}/sessions" --root "${WORK}")
set(T "${WORK}/sessions/schema/transcript.jsonl")
file(READ "${REPO}/tests/fixtures/mgl/valid/reference_plan.json" song)
file(WRITE "${WORK}/song.json" "${song}")

# A valid call creates the session (catalog, version, studio children).
mg_op(ok studio info --input "${WORK}/song.json" --clock 2026-01-01T00:00:00Z --seed 7 ${S} --bin "${BIN}")
mg_op_expect(ok 0 completed "op studio info")
mg_op_children(before "${T}")

set(cases
    "nope|2|op.usage.unknown_request|unknown studio command"
    "info --input song.json --bogus-op|5|op.validation.params|field bogus-op"
    "info --nope 1|5|op.validation.params|field nope"
    "analyze seeds --n abc --spec plan.mgl|5|op.validation.params|field n"
    "analyze seeds --n 3|5|op.validation.params|field spec"
    "snapshot --format wav --out x.wav|5|op.validation.params|field format"
    "info --branch|5|op.validation.params|field branch")
set(n_cases 0)
foreach(c IN LISTS cases)
    string(REPLACE "|" ";" parts "${c}")
    list(GET parts 0 words)
    list(GET parts 1 code)
    list(GET parts 2 ecode)
    list(GET parts 3 diag)
    separate_arguments(words UNIX_COMMAND "${words}")
    mg_op(r studio ${words} ${S})
    mg_op_expect(r ${code} - "op studio ${c}")
    string(JSON got ERROR_VARIABLE jerr GET "${r_OUT}" error code)
    if(NOT got STREQUAL ecode)
        mg_op_fail("op studio ${c}: error code '${got}', expected ${ecode}")
    endif()
    string(FIND "${r_ERR}" "${diag}" at)
    if(at EQUAL -1)
        mg_op_fail("op studio ${c}: stderr does not name '${diag}': ${r_ERR}")
    endif()
    math(EXPR n_cases "${n_cases} + 1")
endforeach()
# An unknown option of another verb is a usage error.
mg_op(r verify ${S} --frob 1)
mg_op_expect(r 2 - "op verify --frob")
math(EXPR n_cases "${n_cases} + 1")
mg_op(r studio info ${S} --expect x)
mg_op_expect(r 2 - "op studio --expect x")
math(EXPR n_cases "${n_cases} + 1")
mg_op(r studio info --session "bad name" --sessions "${WORK}/sessions")
mg_op_expect(r 5 - "op studio with an invalid session name")
math(EXPR n_cases "${n_cases} + 1")

mg_op_children(after "${T}")
if(NOT after EQUAL before)
    mg_op_fail("refused requests started processes: ${before} children before, ${after} after")
endif()
mg_op_report(r6_operator_wrapper_schema "${n_cases} refused requests, 0 processes started")
