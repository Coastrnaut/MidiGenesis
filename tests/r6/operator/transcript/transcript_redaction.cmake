# MG-737 (R6-184) governance.r6_operator_transcript_redaction: planted secret-like arguments (key prefixes, bearer
# tokens, access key ids, values of credential options, long mixed-case runs) are refused with exit 5 and
# op.validation.secret_like before any child starts; on an existing session only a `rejected` record with the code and
# the argument position is added; the planted value is in no file of the sessions folder; hashes and long paths pass.
# MG-5348: a key-shaped value (all made up) in a program's output or in a placed file is not kept in blobs/, in `op` and in the
# client of studio.py alike; both write the same files, and the sessions still replay.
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

# MG-5348: the kept bytes. The same steps with `op` and with the client, one after the other at the same path (outputs may name it).
file(WRITE "${WORK}/kept_bytes.py" [=[
import json, os, shutil, subprocess, sys
from pathlib import Path
work, bin_dir, lib = Path(sys.argv[1]), sys.argv[2], Path(sys.argv[3])
sys.path.insert(0, str(lib))
from studio import Client, api, sha256
KEYS = ["sk-ant-api03-FAKEplantedVALUE000000000000", "sk-PLANTEDsecretVALUE0000000000", "Bearer PLANTEDsecretVALUE0001", "AKIAFAKEPLANTEDSEC01"]
song = json.loads((work / "song.json").read_text(encoding="utf-8"))
sessions = work / "kept" / "sessions"
sdir = sessions / "s"
bad = []
def check(ok, text):
    if not ok:
        bad.append(text)
        print("problem: " + text)
def op(verb, *args):
    p = subprocess.run([sys.executable, "-I", str(lib / "studio.py"), "op", *verb.split(), *args, "--session", "s", "--sessions", str(sessions),
                        "--root", str(work)], capture_output=True, stdin=subprocess.DEVNULL, timeout=900)
    return json.loads(p.stdout.decode("utf-8"))
def tool(command, **options):
    r = op("studio " + command, *[x for k, v in options.items() for x in ("--" + k, str(v))], "--bin", bin_dir)
    check(r["ok"] and r["result"]["outcome"] == "completed", f"op studio {command}: {json.dumps(r)[:600]}")
def client(command, **options):
    getattr(api, command)(Client(session="s", bin=bin_dir, root=work, sessions=sessions), **options)
def record(run):
    """One session; its files outside the scratch folder: relative path -> bytes."""
    shutil.rmtree(sessions, ignore_errors=True)
    pin = {"clock": "2026-01-01T00:00:00Z", "seed": 7}
    run("info", input=work / "song.json", **pin)
    for i, key in enumerate(KEYS):
        (sdir / "scratch" / f"song{i}.json").write_text(json.dumps(dict(song, title=key)), encoding="utf-8")
    for i in range(len(KEYS)):
        run("info", input=f"song{i}.json", **pin)
    run("snapshot", input="song0.json", out="x.mid", **pin)
    return {f.relative_to(sdir).as_posix(): f.read_bytes() for f in sdir.rglob("*") if f.is_file() and "scratch" not in f.relative_to(sdir).parts[:-1]}
kept = {}
for name, run in (("op", tool), ("client", client)):
    files = kept[name] = record(run)
    for path, data in files.items():
        for i, key in enumerate(KEYS):
            check(key.encode() not in data, f"{name}: planted key {i} is kept in {path.split('/')[0]}")
    children = [r for r in map(json.loads, files["transcript.jsonl"].decode().splitlines()) if r["kind"] == "child" and r["template"] == "studio"]
    check(len(children) == 6 and all(r["exit"] == 0 and r["stdout_bytes"] > 0 for r in children), f"{name}: 6 recorded programs with their output's size")
    held = ["blobs/" + r["stdout_sha256"] in files for r in children[:5]]
    check(held == [True] + [False] * 4, f"{name}: only the output with the ordinary title is kept: {held}")
    if held[0]:
        check(song["title"].encode() in files["blobs/" + children[0]["stdout_sha256"]], f"{name}: the output shows the title")
    placed = [json.loads(x) for x in files["inputs.jsonl"].decode().splitlines()]
    check(sorted(x["path"] for x in placed) == [f"song{i}.json" for i in range(4)] and not any("blobs/" + x["sha256"] in files for x in placed),
          f"{name}: the placed files are listed and not kept")
    r = op("replay", "--fresh", str(work / "kept" / ("fresh-" + name)))
    check(r["ok"] and r["result"]["outcome"] == "replayed", f"{name}: the session replays: {json.dumps(r)[:900]}")
    if name == "client":
        (sdir / "scratch" / "song1.json").unlink()
        r = op("replay", "--fresh", str(work / "kept" / "fresh-missing"))
        check(not r["ok"] and r["error"]["code"] == "op.io.input" and "song1.json" in r["error"]["message"], f"a missing placed file is named: {json.dumps(r)[:600]}")
same = [{k: v for k, v in kept[n].items() if k.startswith("blobs/") or k in ("inputs.jsonl", "scratch-state.json")} for n in ("op", "client")]
check(same[0] == same[1], f"op and the client write the same files: {sorted(k for k in set(same[0]) | set(same[1]) if same[0].get(k) != same[1].get(k))}")
print(f"kept bytes: {'OK' if not bad else 'FAILED'}")
]=])
execute_process(COMMAND "${PYTHON}" -I "${WORK}/kept_bytes.py" "${WORK}" "${BIN}" "${REPO}/scripts/experiments"
                RESULT_VARIABLE kept_code OUTPUT_VARIABLE kept_out ERROR_VARIABLE kept_err TIMEOUT 500)
if(NOT kept_code EQUAL 0 OR NOT kept_out MATCHES "kept bytes: OK")
    mg_op_fail("kept bytes: exit ${kept_code}\n${kept_out}${kept_err}")
endif()

mg_op_report(r6_operator_transcript_redaction "${n_shapes} secret shapes refused on new and existing sessions; nothing stored; 4 key shapes not kept")
