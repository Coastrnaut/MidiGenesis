# MG-737 (R6-184) governance.r6_operator_transcript_redaction: planted secret-like arguments (key prefixes, bearer
# tokens, access key ids, values of credential options, long mixed-case runs) are refused with exit 5 and
# op.validation.secret_like before any child starts; on an existing session only a `rejected` record with the code and
# the argument position is added; the planted value is in no file of the sessions folder; hashes and long paths pass.
# MG-5348: a key-shaped value (all made up) in a program's output or in a placed file is not kept in blobs/, in `op` and in the
# client of studio.py alike; both write the same files, and the sessions still replay.
# Ruling 624: a planted song whose text holds an access key the way MG-5023 recognises it (ws.plan.key_text) is refused by the
# program; that refusal is the safer behaviour. Each planted song is therefore refused with ws.plan.key_text (its kept output then
# names the refusal and holds no key) or completed with its output withheld. The snapshot and the script use song 2, which MG-5023
# does not refuse, so the withholding of a completed output stays tested. Nothing is loosened: no key may be kept anywhere.
# Redaction, not access control. `cmake -P` with -DPYTHON (or -DOP_EXE: then without the client) -DREPO -DBIN -DWORK; offline.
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

# MG-5348: the kept bytes. The same steps with `op` and then, where Python is given, with the client of studio.py, both at the
# same path (an output may name it). Neither may leave a planted key in a file of the session outside the scratch folder.
set(kept "${WORK}/kept")
set(session "${kept}/sessions/s")
set(K --session s --sessions "${kept}/sessions" --root "${WORK}")
set(keys "sk-ant-api03-FAKEplantedVALUE000000000000" "sk-PLANTEDsecretVALUE0000000000" "Bearer PLANTEDsecretVALUE0001" "AKIAFAKEPLANTEDSEC01")
file(READ "${WORK}/song.json" song)
foreach(i RANGE 3)
    list(GET keys ${i} key)
    string(REPLACE "\"Original Study\"" "\"${key}\"" planted "${song}")
    if(planted STREQUAL song)
        mg_op_fail("the fixture's title is not Original Study: no key was planted")
    endif()
    file(WRITE "${kept}/song${i}.json" "${planted}")
endforeach()

# mg_no_key(<who> <session folder>): no planted key in any file outside scratch/, a replay's own folders included.
function(mg_no_key who folder)
    file(GLOB_RECURSE files RELATIVE "${folder}" "${folder}/*")
    list(FILTER files EXCLUDE REGEX "^scratch/")
    foreach(f IN LISTS files)
        file(READ "${folder}/${f}" hex HEX)
        foreach(i RANGE 3)
            list(GET keys ${i} key)
            string(HEX "${key}" key_hex)
            string(FIND "${hex}" "${key_hex}" at)
            if(NOT at EQUAL -1)
                get_filename_component(where "${f}" DIRECTORY)
                mg_op_fail("${who}: planted key ${i} is kept in ${where}/")
            endif()
        endforeach()
    endforeach()
    set(MG_OP_FAILURES "${MG_OP_FAILURES}" PARENT_SCOPE)
endfunction()

# mg_kept_check(<who>): the finished session of `op` or of the client: no key in it, the right outputs kept, and it replays.
function(mg_kept_check who)
    mg_no_key("${who}" "${session}")
    # Six recorded programs: info on the ordinary song, info on the four planted ones, snapshot (song 2).
    file(STRINGS "${session}/transcript.jsonl" records REGEX "\"template\":\"studio\"")
    list(LENGTH records n)
    if(NOT n EQUAL 6)
        mg_op_fail("${who}: ${n} recorded programs, expected 6")
    endif()
    set(at 0)
    foreach(r IN LISTS records)
        string(JSON digest GET "${r}" stdout_sha256)
        string(JSON size GET "${r}" stdout_bytes)
        if(NOT digest MATCHES "^[0-9a-f]+$" OR NOT size GREATER 0)
            mg_op_fail("${who}: program ${at} has no hash or size of its output")
        endif()
        if(at EQUAL 0)
            set(text "")
            if(EXISTS "${session}/blobs/${digest}")
                file(READ "${session}/blobs/${digest}" text)
            endif()
            if(NOT text MATCHES "Original Study")
                mg_op_fail("${who}: the output with the ordinary title is not kept")
            endif()
        elseif(at LESS 5)
            math(EXPR planted "${at} - 1")
            if(planted IN_LIST planted_refused)  # ruling 624: refused; the kept output names the refusal (mg_no_key: no key)
                set(text "")
                if(EXISTS "${session}/blobs/${digest}")
                    file(READ "${session}/blobs/${digest}" text)
                endif()
                if(NOT text MATCHES "ws\\.plan\\.key_text")
                    mg_op_fail("${who}: the refusal of planted song ${planted} is not named in its kept output")
                endif()
            elseif(EXISTS "${session}/blobs/${digest}")
                mg_op_fail("${who}: the output of planted song ${planted} is kept")
            endif()
        endif()
        math(EXPR at "${at} + 1")
    endforeach()
    file(STRINGS "${session}/inputs.jsonl" placed)
    list(LENGTH placed n)
    if(NOT n EQUAL 4)
        mg_op_fail("${who}: ${n} placed files listed, expected 4")
    endif()
    mg_op(r replay ${K} --fresh "${kept}/fresh-${who}")
    mg_op_expect(r 0 replayed "${who}: replay of the session with withheld outputs")
    set(MG_OP_FAILURES "${MG_OP_FAILURES}" PARENT_SCOPE)
endfunction()

mg_op(r studio info --input "${WORK}/song.json" ${MG_TR_CLOCK} ${K} --bin "${BIN}")
mg_op_expect(r 0 completed "info on the ordinary song")
foreach(i RANGE 3)
    file(COPY "${kept}/song${i}.json" DESTINATION "${session}/scratch")
endforeach()
set(planted_refused "")
foreach(i RANGE 3)
    mg_op(r studio info --input song${i}.json ${MG_TR_CLOCK} ${K})
    string(JSON outcome ERROR_VARIABLE jerr GET "${r_OUT}" result outcome)
    if(r_CODE EQUAL 0 AND outcome STREQUAL "step_unexpected_exit")
        list(APPEND planted_refused ${i})  # ruling 624: checked in mg_kept_check (the refusal is named, no key kept)
    else()
        mg_op_expect(r 0 completed "info on planted song ${i}")
    endif()
endforeach()
if(NOT planted_refused STREQUAL "0;1")
    mg_op_fail("planted songs refused by the key rule: '${planted_refused}', expected the two sk- keys (0;1)")
endif()
mg_op(r studio snapshot --input song2.json --out x.mid ${MG_TR_CLOCK} ${K})
mg_op_expect(r 0 completed "snapshot of a planted song")
file(COPY "${session}/" DESTINATION "${kept}/op")
mg_kept_check(op)
# A placed file that was changed later, or is gone, has no kept copy: the replay names it.
foreach(how changed gone)
    file(REMOVE "${session}/scratch/song1.json")
    if(how STREQUAL "changed")
        file(WRITE "${session}/scratch/song1.json" "{}")
    endif()
    mg_op(r replay ${K} --fresh "${kept}/fresh-${how}")
    string(JSON code ERROR_VARIABLE jerr GET "${r_OUT}" error code)
    if(NOT code STREQUAL "op.io.input" OR NOT r_OUT MATCHES "song1\\.json")
        mg_op_fail("a placed file that is ${how} is not named: ${r_OUT}")
    endif()
endforeach()

# A replay in the session's own folders (replay-scratch/, and replay-check/ for a script's transcript) leaves no key there.
set(R --session r --sessions "${kept}/sessions" --root "${WORK}")
set(script_session "${kept}/sessions/r")
mg_op(r studio info --input "${WORK}/song.json" ${MG_TR_CLOCK} ${R} --bin "${BIN}")
mg_op_expect(r 0 completed "info in the script session")
file(COPY "${kept}/song2.json" DESTINATION "${script_session}/scratch")
# A script's transcript keeps each line as it was given and of an answer only its hash, so the key is planted in the line: in a
# field that no command reads.
list(GET keys 0 key)
file(WRITE "${script_session}/scratch/script.jsonl" "{\"command\":\"info\",\"note\":\"${key}\"}\n")
mg_op(r studio run --script script.jsonl --transcript t.jsonl --input song2.json ${MG_TR_CLOCK} ${R})
mg_op_expect(r 0 completed "a script on a planted song")
file(READ "${script_session}/scratch/t.jsonl" text)
string(FIND "${text}" "${key}" at)
if(at EQUAL -1)
    mg_op_fail("the script's transcript does not hold the planted key: nothing is tested")
endif()
mg_op(r replay ${R})
mg_op_expect(r 0 replayed "replay in the session's own folders")
if(NOT r_OUT MATCHES "\"script_replay\": *{" OR NOT EXISTS "${script_session}/replay-scratch/replay-report.json")
    mg_op_fail("the replay did not check the script's transcript in the session's own folders: ${r_OUT}")
endif()
mg_no_key("replay" "${script_session}")

if(DEFINED PYTHON)
    file(REMOVE_RECURSE "${session}")
    file(WRITE "${WORK}/kept_bytes.py" [=[
import json, shutil, sys
from pathlib import Path
kept, bin_dir, lib = Path(sys.argv[1]), sys.argv[2], sys.argv[3]
sys.path.insert(0, lib)
from studio import Client, StudioError, api
session = kept / "sessions" / "s"
pin = {"clock": "2026-01-01T00:00:00Z", "seed": 7}
def client():
    return Client(session="s", bin=bin_dir, root=kept.parent, sessions=kept / "sessions")
api.info(client(), input=kept.parent / "song.json", **pin)
for i in range(4):
    shutil.copyfile(kept / f"song{i}.json", session / "scratch" / f"song{i}.json")
for i in range(4):  # ruling 624: the songs with an sk- key are refused (ws.plan.key_text), as with `op`
    try:
        api.info(client(), input=f"song{i}.json", **pin)
    except StudioError as e:
        print(f"planted {i} refused: {e.code}")
api.snapshot(client(), input="song2.json", out="x.mid", **pin)
try:  # an unknown command with a key: refused for the key, and its words are not written down
    client().call("no.such", "sk-ant-api03-FAKEplantedVALUE000000000000")
except StudioError as e:
    print("refused: " + str(e.code))
def files(folder):
    found = [f for f in (folder / "blobs").iterdir()] + [folder / "inputs.jsonl", folder / "scratch-state.json"]
    return {f.name: f.read_bytes() for f in found}
op, mine = files(kept / "op"), files(session)
print("differ: " + ", ".join(sorted(k for k in op.keys() | mine.keys() if op.get(k) != mine.get(k))))
]=])
    execute_process(COMMAND "${PYTHON}" -I "${WORK}/kept_bytes.py" "${kept}" "${BIN}" "${REPO}/scripts/experiments"
                    RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 300)
    if(NOT out MATCHES "planted 0 refused: [^\n]*key_text" OR NOT out MATCHES "planted 1 refused: [^\n]*key_text" OR out MATCHES "planted [23] refused")
        mg_op_fail("the client's planted songs were not refused as with op (ruling 624): ${out}${err}")
    endif()
    if(NOT out MATCHES "refused: op\\.validation\\.secret_like")
        mg_op_fail("the client did not refuse an unknown command with a key as a key: ${out}${err}")
    endif()
    if(NOT code EQUAL 0 OR NOT out MATCHES "differ: \r?\n")
        mg_op_fail("op and the client do not write the same files (exit ${code}): ${out}${err}")
    endif()
    mg_kept_check(client)
endif()

mg_op_report(r6_operator_transcript_redaction "${n_shapes} secret shapes refused on new and existing sessions; nothing stored; 4 key shapes not kept")
