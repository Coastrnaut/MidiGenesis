# MG-740 (R6-185): helpers shared by the replay checks (`cmake -P`). Inputs: PYTHON, REPO, BIN, WS, WORK. Builds on the
# MG-737 transcript helpers (mg_tr_*) and the MG-729 wrapper helpers (mg_op, mg_op_expect, mg_op_fail, mg_op_report).
include("${CMAKE_CURRENT_LIST_DIR}/../transcript/transcript_common.cmake")
set(MG_RP_CLOCK --clock 2026-01-01T00:00:00Z --seed 7)
set(D "${WORK}/sessions")

# mg_rp_session(<name> <input>): a recorded session in ${WORK}/sessions/<name>. The operator first places
# scratch/placed.json (an operator-placed input); then studio info on <input> (outside the scratch), a snapshot of
# placed.json writing x.mid, a failing step (missing file, exit 3 recorded) and a refused request (`rejected` record).
function(mg_rp_session name input)
    file(MAKE_DIRECTORY "${D}/${name}/scratch")
    file(COPY_FILE "${input}" "${D}/${name}/scratch/placed.json")
    set(S --session ${name} --sessions "${D}" --root "${WORK}")
    mg_op(a studio info --input "${input}" ${MG_RP_CLOCK} ${S} --bin "${BIN}")
    mg_op_expect(a 0 completed "op studio info")
    mg_op(b studio snapshot --input placed.json --out x.mid ${MG_RP_CLOCK} ${S})
    mg_op_expect(b 0 completed "op studio snapshot")
    mg_op(c studio info --input "${WORK}/missing.json" ${MG_RP_CLOCK} ${S})
    mg_op_expect(c 0 step_unexpected_exit "op studio info on a missing file")
    mg_op(d studio nope ${S})
    mg_op_expect(d 2 - "op studio nope")
    set(MG_OP_FAILURES "${MG_OP_FAILURES}" PARENT_SCOPE)
endfunction()

# mg_rp_replay(<prefix> <session> [args...]): `op replay` on a session of ${WORK}/sessions (root from session.json).
function(mg_rp_replay prefix session)
    mg_op(${prefix} replay --session ${session} --sessions "${D}" ${ARGN})
    set(${prefix}_CODE "${${prefix}_CODE}" PARENT_SCOPE)
    set(${prefix}_OUT "${${prefix}_OUT}" PARENT_SCOPE)
    set(${prefix}_ERR "${${prefix}_ERR}" PARENT_SCOPE)
endfunction()

# mg_rp_get(<var> <prefix> <path...>): a value of the result of <prefix>_OUT ("" when absent).
function(mg_rp_get var prefix)
    string(JSON v ERROR_VARIABLE jerr GET "${${prefix}_OUT}" result ${ARGN})
    if(jerr)
        set(v "")
    endif()
    set(${var} "${v}" PARENT_SCOPE)
endfunction()

# mg_rp_check(<label> <got> <expected>): records a failure when they differ.
function(mg_rp_check label got expected)
    if(NOT "${got}" STREQUAL "${expected}")
        mg_op_fail("${label}: '${got}', expected '${expected}'")
    endif()
    set(MG_OP_FAILURES "${MG_OP_FAILURES}" PARENT_SCOPE)
endfunction()

# mg_rp_refused(<prefix> <code> <label>): exit 7 with error code <code>.
function(mg_rp_refused prefix code label)
    string(JSON got ERROR_VARIABLE jerr GET "${${prefix}_OUT}" error code)
    if(NOT "${${prefix}_CODE}" STREQUAL "7" OR NOT "${got}" STREQUAL "${code}")
        mg_op_fail("${label}: exit ${${prefix}_CODE} code '${got}', expected 7 ${code} (${${prefix}_ERR})")
    endif()
    set(MG_OP_FAILURES "${MG_OP_FAILURES}" PARENT_SCOPE)
endfunction()

# mg_rp_step(<var> <prefix> <seq>): the report step object for record <seq> ("" when absent).
function(mg_rp_step var prefix seq)
    set(found "")
    string(JSON n ERROR_VARIABLE jerr LENGTH "${${prefix}_OUT}" result steps)
    if(NOT jerr AND n GREATER 0)
        math(EXPR last "${n} - 1")
        foreach(i RANGE ${last})
            string(JSON st GET "${${prefix}_OUT}" result steps ${i})
            string(JSON s GET "${st}" seq)
            if(s EQUAL seq)
                set(found "${st}")
            endif()
        endforeach()
    endif()
    set(${var} "${found}" PARENT_SCOPE)
endfunction()

# mg_rp_relink(<session dir>): recomputes prev_sha256 and sha256 of every record in order and the head file (a
# planted edit that keeps the chain valid, so only the replay can tell).
function(mg_rp_relink dir)
    mg_tr_lines(lines "${dir}/transcript.jsonl")
    set(prev "0000000000000000000000000000000000000000000000000000000000000000")
    set(out "")
    foreach(l IN LISTS lines)
        string(JSON old GET "${l}" prev_sha256)
        string(REPLACE "\"prev_sha256\":\"${old}\"" "\"prev_sha256\":\"${prev}\"" l "${l}")
        mg_tr_rehash(l "${l}")
        string(JSON prev GET "${l}" sha256)
        list(APPEND out "${l}")
    endforeach()
    mg_tr_write("${dir}" ${out})
    file(WRITE "${dir}/chain-head.txt" "${prev}")
endfunction()

# mg_rp_seq(<var> <transcript> <regex>): seq of the last record matching <regex>.
function(mg_rp_seq var transcript regex)
    mg_tr_lines(lines "${transcript}")
    set(found "")
    foreach(l IN LISTS lines)
        if(l MATCHES "${regex}")
            string(JSON found GET "${l}" seq)
        endif()
    endforeach()
    set(${var} "${found}" PARENT_SCOPE)
endfunction()
