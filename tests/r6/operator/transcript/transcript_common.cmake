# MG-737: helpers shared by the transcript checks (`cmake -P`). Inputs: PYTHON or OP_EXE, REPO, BIN, WORK. Builds on the
# MG-729 helpers (mg_op, mg_op_expect, mg_op_fail, mg_op_report).
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
include("${CMAKE_CURRENT_LIST_DIR}/../wrapper/op_common.cmake")
foreach(v REPO BIN WORK)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "transcript check: -D${v} is required")
    endif()
endforeach()
if(NOT DEFINED PYTHON AND NOT DEFINED OP_EXE)
    message(FATAL_ERROR "transcript check: -DPYTHON or -DOP_EXE is required")
endif()
set(MG_TR_CLOCK --clock 2026-01-01T00:00:00Z --seed 7)

# mg_tr_session(<name>): a recorded session in ${WORK}/sessions/<name>: catalog and version children, studio info, a
# snapshot that writes scratch/x.mid, a failing step and a refused request (a `rejected` record).
function(mg_tr_session name)
    file(READ "${REPO}/tests/fixtures/mgl/valid/reference_plan.json" song)
    file(WRITE "${WORK}/song.json" "${song}")
    set(S --session ${name} --sessions "${WORK}/sessions" --root "${WORK}")
    mg_op(a studio info --input "${WORK}/song.json" ${MG_TR_CLOCK} ${S} --bin "${BIN}")
    mg_op_expect(a 0 completed "op studio info")
    mg_op(b studio snapshot --input "${WORK}/song.json" --out x.mid ${MG_TR_CLOCK} ${S})
    mg_op_expect(b 0 completed "op studio snapshot")
    mg_op(c studio info --input "${WORK}/missing.json" ${MG_TR_CLOCK} ${S})
    mg_op_expect(c 0 step_unexpected_exit "op studio info on a missing file")
    mg_op(d studio nope ${S})
    mg_op_expect(d 2 - "op studio nope")
    set(MG_OP_FAILURES "${MG_OP_FAILURES}" PARENT_SCOPE)
    set(a_OUT "${a_OUT}" PARENT_SCOPE)
endfunction()

# mg_tr_lines(<var> <transcript>): the transcript's lines as a list (records hold no ';').
function(mg_tr_lines var transcript)
    file(READ "${transcript}" text)
    string(REGEX MATCHALL "[^\n]+" lines "${text}")
    set(${var} "${lines}" PARENT_SCOPE)
endfunction()

# mg_tr_write(<session dir> <lines>): writes the lines back as transcript.jsonl.
function(mg_tr_write dir)
    list(JOIN ARGN "\n" text)
    # LF bytes as the wrapper writes them (a CRLF copy is not canonical and does not verify).
    file(CONFIGURE OUTPUT "${dir}/transcript.jsonl" CONTENT "${text}\n" @ONLY NEWLINE_STYLE UNIX)
endfunction()

# mg_tr_rehash(<var> <line>): the line with its own sha256 recomputed (the field always follows "seq" and
# "prev_sha256" in sorted order, so it is never the first key).
function(mg_tr_rehash var line)
    string(JSON old GET "${line}" sha256)
    string(REPLACE ",\"sha256\":\"${old}\"" "" body "${line}")
    string(SHA256 new "${body}")
    string(REPLACE ",\"sha256\":\"${old}\"" ",\"sha256\":\"${new}\"" out "${line}")
    set(${var} "${out}" PARENT_SCOPE)
endfunction()

# mg_tr_copy(<from> <to>): a copy of a session folder under ${WORK}/sessions.
function(mg_tr_copy from to)
    file(REMOVE_RECURSE "${WORK}/sessions/${to}")
    file(COPY "${WORK}/sessions/${from}/" DESTINATION "${WORK}/sessions/${to}")
endfunction()

# mg_tr_verify(<prefix> <session> <outcome> <step> <reason> <label> [flags...]): `op verify` and its result.
function(mg_tr_verify prefix session outcome step reason label)
    mg_op(${prefix} verify --session ${session} --sessions "${WORK}/sessions" --root "${WORK}" ${ARGN})
    mg_op_expect(${prefix} 0 ${outcome} "${label}")
    set(failures "${MG_OP_FAILURES}")
    string(JSON got_step ERROR_VARIABLE jerr GET "${${prefix}_OUT}" result step)
    if(NOT step STREQUAL "-" AND NOT got_step STREQUAL step)
        list(APPEND failures "${label}: step '${got_step}', expected ${step}")
    endif()
    string(JSON got_reason ERROR_VARIABLE jerr GET "${${prefix}_OUT}" result reason)
    if(NOT reason STREQUAL "-" AND NOT got_reason STREQUAL reason)
        list(APPEND failures "${label}: reason '${got_reason}', expected ${reason}")
    endif()
    foreach(f IN LISTS failures)
        if(NOT f IN_LIST MG_OP_FAILURES)
            message(STATUS "error: ${f}")
        endif()
    endforeach()
    set(MG_OP_FAILURES "${failures}" PARENT_SCOPE)
    set(${prefix}_OUT "${${prefix}_OUT}" PARENT_SCOPE)
endfunction()
