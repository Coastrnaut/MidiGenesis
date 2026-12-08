# MG-740 (R6-185) governance.r6_operator_replay_detects: planted defects are reported, never hidden: (a) a studio step
# recorded without --clock (the host stamps its revision with the current time) is a mismatch at that step on
# stdout_sha256 or envelope_revision; (b) an input edited after recording is a mismatch at the first step that reads it;
# (c) a rejected request that is now valid is a rejection mismatch; (d) a difference only in volatile keys and paths
# compares equal and any other difference does not (mg_evidence op-normalize, MG-963). `cmake -P` with -DPYTHON
# -DREPO -DBIN -DWS -DWORK; offline; writes only below WORK.
include("${CMAKE_CURRENT_LIST_DIR}/replay_common.cmake")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
file(COPY_FILE "${REPO}/tests/fixtures/mgl/valid/reference_plan.json" "${WORK}/song.json")
set(n_plants 0)

# (a) A step without --clock.
set(S --session clockless --sessions "${D}" --root "${WORK}")
mg_op(a studio info --input "${WORK}/song.json" --seed 7 ${S} --bin "${BIN}")
mg_op_expect(a 0 completed "op studio info without --clock")
mg_rp_seq(seq_a "${D}/clockless/transcript.jsonl" "\"info\"")
mg_rp_replay(ra clockless --fresh "${WORK}/fresh-a")
mg_op_expect(ra 0 replay_mismatch "replay of a step without --clock")
mg_rp_get(first ra first_mismatch)
mg_rp_check("(a) first_mismatch" "${first}" "${seq_a}")
mg_rp_step(st ra ${seq_a})
string(JSON field ERROR_VARIABLE jerr GET "${st}" field)
if(NOT field MATCHES "^(stdout_sha256|envelope_revision)$")
    mg_op_fail("(a) differing field '${field}', expected stdout_sha256 or envelope_revision")
endif()
math(EXPR n_plants "${n_plants} + 1")

# (b) An input edited after recording.
file(COPY_FILE "${WORK}/song.json" "${WORK}/song_b.json")
set(S --session edited --sessions "${D}" --root "${WORK}")
mg_op(b studio info --input "${WORK}/song_b.json" ${MG_RP_CLOCK} ${S} --bin "${BIN}")
mg_op_expect(b 0 completed "op studio info on song_b.json")
mg_rp_seq(seq_b "${D}/edited/transcript.jsonl" "\"info\"")
file(READ "${WORK}/song_b.json" song)
string(REPLACE "\"bpm\": 128.0" "\"bpm\": 132.0" song2 "${song}")
if(song2 STREQUAL song)
    mg_op_fail("(b) the fixture has no tempo 128.0 to edit")
endif()
file(WRITE "${WORK}/song_b.json" "${song2}")
mg_rp_replay(rb edited --fresh "${WORK}/fresh-b")
mg_op_expect(rb 0 replay_mismatch "replay after editing the input")
mg_rp_get(first rb first_mismatch)
mg_rp_check("(b) first_mismatch" "${first}" "${seq_b}")
mg_rp_step(st rb ${seq_b})
string(JSON field ERROR_VARIABLE jerr GET "${st}" field)
if(NOT field MATCHES "^(stdout_sha256|envelope_content_hash)$")
    mg_op_fail("(b) differing field '${field}', expected stdout_sha256 or envelope_content_hash")
endif()
math(EXPR n_plants "${n_plants} + 1")

# (c) A rejected request that is valid today (its kept argv corrected): a rejection mismatch.
mg_rp_session(base "${WORK}/song.json")
mg_rp_seq(seq_c "${D}/base/transcript.jsonl" "\"kind\":\"rejected\"")
mg_tr_copy(base nowvalid)
file(READ "${D}/nowvalid/rejected.jsonl" side)
string(REPLACE "[\"nope\"," "[\"info\"," side2 "${side}")
if(side2 STREQUAL side)
    mg_op_fail("(c) the rejected sidecar does not hold the request 'nope'")
endif()
file(WRITE "${D}/nowvalid/rejected.jsonl" "${side2}")
mg_rp_replay(rc nowvalid --fresh "${WORK}/fresh-c")
mg_op_expect(rc 0 replay_mismatch "replay with a request that is valid today")
mg_rp_get(first rc first_mismatch)
mg_rp_check("(c) first_mismatch" "${first}" "${seq_c}")
mg_rp_get(rv rc rejections 0 verdict)
mg_rp_check("(c) rejection verdict" "${rv}" "mismatch")
mg_rp_get(steps rc counts steps)
mg_rp_get(same rc counts identical)
mg_rp_check("(c) steps stay identical" "${same}" "${steps}")
math(EXPR n_plants "${n_plants} + 1")

# (d) The comparison: volatile keys and anchored paths only -> equal; any other difference -> not equal. MG-963: the
# comparison is mg_evidence's (op-normalize, the Normalizer of op_replay.cpp); studio.py no longer holds a copy.
file(WRITE "${WORK}/normalizer_check.py" [=[
import json, subprocess, sys
from pathlib import Path
sys.path.insert(0, sys.argv[1])
import studio
tool, vol_file, work = studio.evidence_tool(), sys.argv[2], Path(sys.argv[3])
vol = json.load(open(vol_file, encoding="utf-8"))
ANCHORS = ["--anchor", "{scratch}=C:/w/sessions/s/scratch", "--anchor", "{scratch}=D:/fresh"]
def norm(data, n=[0]):
    n[0] += 1
    f = work / f"norm-{n[0]}.json"
    f.write_bytes(data)
    p = subprocess.run([str(tool), "op-normalize", str(f), "--volatile", vol_file, *ANCHORS, "--json"],
                       capture_output=True, timeout=120)
    if p.returncode != 0:
        raise SystemExit(f"op-normalize exited {p.returncode}: {p.stderr.decode(errors='replace')}")
    return json.loads(p.stdout)["result"]["normalized"]
a = {"result": {"x": 1, "file": "C:/w/sessions/s/scratch/o.mid"}, "started_utc": "t1", "pid": 5, "duration_ms": 3}
b = {"result": {"x": 1, "file": "d:" + chr(92) + "fresh" + chr(92) + "o.mid"}, "started_utc": "t2", "pid": 9, "duration_ms": 4}
c = {"result": {"x": 2, "file": "C:/w/sessions/s/scratch/o.mid"}, "started_utc": "t1", "pid": 5, "duration_ms": 3}
d = {"result": {"x": 1, "file": "C:/w/sessions/s/scratch/o.mid", "revision": "r2"}, "started_utc": "t1"}
enc = lambda v: json.dumps(v).encode("utf-8")
ok = tool is not None and norm(enc(a)) == norm(enc(b)) and norm(enc(a)) != norm(enc(c)) and norm(enc(a)) != norm(enc(d)) \
    and norm(b"not json") is None and "presence_only_files" in vol and vol["schema"] == "mg.r6.volatile/1"
print("normalizer: " + ("OK" if ok else "FAILED"))
]=])
execute_process(COMMAND "${PYTHON}" -I "${WORK}/normalizer_check.py" "${REPO}/scripts/experiments"
                        "${REPO}/scripts/experiments/studio_volatile.json" "${WORK}"
                RESULT_VARIABLE nc OUTPUT_VARIABLE nout ERROR_VARIABLE nerr TIMEOUT 300)
if(NOT nc EQUAL 0 OR NOT nout MATCHES "normalizer: OK")
    mg_op_fail("(d) volatile comparison: ${nout}${nerr}")
endif()
math(EXPR n_plants "${n_plants} + 1")

mg_op_report(r6_operator_replay_detects "${n_plants} planted defects reported at the expected step and field")
