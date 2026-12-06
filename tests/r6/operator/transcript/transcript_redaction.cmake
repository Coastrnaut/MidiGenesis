# MG-737 (R6-184) governance.r6_operator_transcript_redaction: planted secret-like arguments (key prefixes, bearer
# tokens, access key ids, values of credential options, long mixed-case runs) are refused with exit 5 and
# op.validation.secret_like before any child starts; on an existing session only a `rejected` record with the code and
# the argument position is added; the planted value is in no file of the sessions folder; hashes and long paths pass.
# Redaction, not access control. `cmake -P` with -DPYTHON -DREPO -DBIN -DWORK; offline.
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
include("${CMAKE_CURRENT_LIST_DIR}/transcript_common.cmake")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
mg_tr_session(base)
set(D "${WORK}/sessions")
set(S --session base --sessions "${D}" --root "${WORK}")
set(T "${D}/base/transcript.jsonl")

# <label>|<value>|<how>: how = input (the --input value), option:<name> (an option with the value), op (a positional word of an op verb).
set(shapes
    "anthropic key|sk-ant-api03-FAKEplantedVALUE000000000000|input"
    "generic key|sk-PLANTEDsecretVALUE0000000000|input"
    "bearer token|Bearer PLANTEDsecretVALUE0001|input"
    "access key id|AKIAFAKEPLANTEDSEC01|input"
    "api-key option|plantedsecretvalue0002|option:api-key"
    "key option|plantedsecretvalue0007|option:key"
    "token option|plantedsecretvalue0003|option:token"
    "password option|plantedsecretvalue0004|option:password"
    "long mixed run|PLANTEDsecretVALUE0005abcdefGHIJKLmnopqrSTUVwxyz|input"
    "op positional value|sk-ant-FAKEplantedVALUE0006|op")
set(n_shapes 0)
foreach(sh IN LISTS shapes)
    string(REPLACE "|" ";" parts "${sh}")
    list(GET parts 0 label)
    list(GET parts 1 value)
    list(GET parts 2 how)
    mg_op_children(before "${T}")
    file(STRINGS "${T}" rej_before REGEX "\"kind\":\"rejected\"")
    list(LENGTH rej_before rb)
    foreach(where existing new)
        if(where STREQUAL "existing")
            set(SS ${S})
        else()
            set(SS --session fresh --sessions "${D}" --root "${WORK}" --bin "${BIN}")
        endif()
        if(how STREQUAL "input")
            mg_op(r studio info --input "${value}" ${MG_TR_CLOCK} ${SS})
        elseif(how STREQUAL "op")
            mg_op(r status ${SS} "${value}")
        else()
            string(REPLACE "option:" "" opt "${how}")
            mg_op(r studio info --input "${WORK}/song.json" --${opt} "${value}" ${MG_TR_CLOCK} ${SS})
        endif()
        mg_op_expect(r 5 - "${label} (${where} session)")
        string(JSON code ERROR_VARIABLE jerr GET "${r_OUT}" error code)
        if(NOT code STREQUAL "op.validation.secret_like")
            mg_op_fail("${label} (${where} session): error code '${code}'")
        endif()
        string(FIND "${r_OUT}${r_ERR}" "${value}" at)
        if(NOT at EQUAL -1)
            mg_op_fail("${label} (${where} session): the value is echoed in the output")
        endif()
    endforeach()
    if(EXISTS "${D}/fresh")
        mg_op_fail("${label}: a refused call on a new session created it")
        file(REMOVE_RECURSE "${D}/fresh")
    endif()
    mg_op_children(after "${T}")
    if(NOT after EQUAL before)
        mg_op_fail("${label}: ${after} children after the refusal, expected ${before}")
    endif()
    file(STRINGS "${T}" rej_after REGEX "\"kind\":\"rejected\"")
    list(LENGTH rej_after ra)
    math(EXPR added "${ra} - ${rb}")
    if(NOT added EQUAL 1)
        mg_op_fail("${label}: ${added} rejected records added, expected 1")
    else()
        list(GET rej_after -1 last)
        string(JSON code GET "${last}" code)
        string(JSON pos GET "${last}" arg_index)
        if(NOT code STREQUAL "op.validation.secret_like" OR NOT pos MATCHES "^[0-9]+$")
            mg_op_fail("${label}: rejected record ${last}")
        endif()
    endif()
    # The value is in no file of the sessions folder.
    file(GLOB_RECURSE files "${D}/*")
    foreach(f IN LISTS files)
        file(READ "${f}" content)
        string(FIND "${content}" "${value}" at)
        if(NOT at EQUAL -1)
            mg_op_fail("${label}: the value is stored in ${f}")
        endif()
    endforeach()
    math(EXPR n_shapes "${n_shapes} + 1")
endforeach()

# Not secret-like: a 64-digit hash in a path and a long path are accepted.
set(hexdir "${WORK}/0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef/a-rather-long-folder-name/x")
file(MAKE_DIRECTORY "${hexdir}")
file(COPY "${WORK}/song.json" DESTINATION "${hexdir}")
mg_op(ok studio info --input "${hexdir}/song.json" ${MG_TR_CLOCK} ${S})
mg_op_expect(ok 0 completed "a hash and a long path are not secret-like")
mg_tr_verify(v base verified - - "the session still verifies after the refusals" --chain --schema)

mg_op_report(r6_operator_transcript_redaction "${n_shapes} secret shapes refused on new and existing sessions; nothing stored")
