"""MG-3641 (lead scope, owner decision 175): morph.py scores its settings through the one-process batch scorer
(--batch-score), writes experiment.py morph_batches items (--emit-edits), and allows up to 900 s on the local CLI
while the MCP/stdio path keeps 90 s. Dev fixture funk-002 only."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time

folder = Path(sys.argv[1]).resolve()
os.environ.setdefault("MG_BIN_DIR", str(folder))
here = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(here))
from review_evidence import bytes_hash as sha, fingerprint  # noqa: E402

src = (here.parents[2]/"tests/fixtures/chart/funk-002.mgchart").resolve()
original = src.read_bytes()
cmd = [sys.executable, "-I", "-B", here/"morph.py", src, "--sha256", sha(original), "--dialect", "funk",
       "--lane", "BASS", "--section", "3", "--lead", "GTL", "--weights", "funk", "--bin-dir", folder]


def trial(*args, code=0):
    t0 = time.perf_counter()
    p = subprocess.run(cmd + list(args), capture_output=True, timeout=960)
    assert p.returncode == code, (p.returncode, p.stderr[:400])
    assert src.read_bytes() == original
    return (json.loads(p.stdout) if code == 0 else p.stderr.decode()), time.perf_counter() - t0


if sys.argv[2:] == ["deep"]:   # CTest cli.morph_score_deep: the one run that checks a default wall-clock budget
    with tempfile.TemporaryDirectory() as tmp:
        # --deep: experiment.py's deep budget, up to 200 distinct settings and 300 s by default.
        deep, deep_s = trial("--batch-score", "--deep", "--emit-edits", str(Path(tmp)/"deep.json"))
        assert deep["requested"] == 200 and deep["budget_seconds"] == 300 and 50 < deep["proposed"] <= 200, (deep["requested"], deep["budget_seconds"], deep["proposed"])
        assert deep["scorer_starts"] == 1 and deep["scored"] == deep["proposed"]
        assert len({fingerprint(d["setting"]) for d in deep["decisions"]}) == deep["proposed"]
        assert deep["emitted_edits"]["count"] == deep["scored"]
        print("morph_score_batch_test: --deep %d settings in %.1f s" % (deep["proposed"], deep_s))
    print("morph_score_batch_test: deep OK")
    raise SystemExit(0)

# CTest cli.morph_score_batch runs beside other tests: the runs that must finish get the 900 s local limit.
with tempfile.TemporaryDirectory() as tmp:
    tmp = Path(tmp)
    # Batch screen: every setting scored from one scorer start; edits emitted for experiment.py.
    fast, fast_s = trial("--batch-score", "--seconds", "900", "--emit-edits", str(tmp/"edits.json"),
                         "--emit-charts", str(tmp/"charts"))
    assert fast["scoring"] == "batch" and fast["scorer_starts"] == 1 and fast["recommendation"] is None
    assert fast["proposed"] == 50 and fast["scored"] == 50 and fast["primary_complete"], fast["scored"]
    assert all(d["e1"]["term"] == "melody.interval_entropy" for d in fast["decisions"])
    assert set(fast["shortlist"]) == {d["index"] for d in fast["decisions"] if d["status"] == "dual gain"}
    # MG-3647 coverage on the batch path: one record per setting, from chart-morph's event changes.
    rc = fast["coverage"]["receipt"]
    setting_records = [r for r in rc["records"] if r["id"].startswith("setting-")]
    assert len(setting_records) == fast["proposed"] and rc["requests"]["tested"] >= 1, rc["requests"]
    assert "BASS" in rc["changed_lanes"] and fast["coverage"]["summary"].startswith("COVERAGE"), rc["changed_lanes"]
    emitted = json.loads((tmp/"edits.json").read_text(encoding="utf-8"))
    assert fast["emitted_edits"]["count"] == len(emitted) == 50 and fast["emitted_edits"]["sha256"] == sha(
        (tmp/"edits.json").read_bytes())
    assert all(set(e) == {"morph"} and set(e["morph"]) == {"changes"} and e["morph"]["changes"] for e in emitted)

    err, _ = trial("--deep", "--edits", str(tmp/"edits.json"), code=2)

    # The full review of the same settings: same exports, same CHART and MIDI scores; its output gains only the
    # emitted_edits field (backward compatible).
    full, full_s = trial("--seconds", "900", "--emit-edits", str(tmp/"full.json"), "--emit-charts", str(tmp/"fullcharts"))
    # The batch path's per-setting coverage agrees with the full review's on what was requested and tested.
    full_rec = {r["id"]: r for r in full["coverage"]["receipt"]["records"]}
    for r in setting_records:
        f = full_rec[r["id"]]
        assert r["outcome"] == f["outcome"] and [(c["lane"], c["field"], c["requested"], c["changed"]) for c in r["counts"]] == \
            [(c["lane"], c["field"], c["requested"], c["changed"]) for c in f["counts"]], (r, f)
    assert full["complete"] and "scoring" not in full and full["emitted_edits"]["count"] == full["scored"]
    by = {d["index"]: d for d in full["decisions"]}
    for d in fast["decisions"]:
        f = by[d["index"]]
        assert d["setting"] == f["setting"] and d["midi_sha256"] == f["midi_sha256"], d["index"]
        assert abs(d["chart"] - f["chart"]) <= 1e-12 and abs(d["midi"] - f["midi"]) <= 1e-12, (d, f)
    assert json.loads((tmp/"full.json").read_text(encoding="utf-8")) == emitted
    # --emit-charts: NN.mgchart and NN.mid per scored alternative, hashes in the rows, equal on both paths.
    assert fast["emitted_charts"]["count"] == full["emitted_charts"]["count"] == 50
    for d in fast["decisions"]:
        e, f = d["emitted_chart"], by[d["index"]]["emitted_chart"]
        assert Path(e["path"]).name == "%02d.mgchart" % d["index"] and sha(Path(e["path"]).read_bytes()) == e["sha256"]
        assert e["sha256"] == d["source_sha256"] == f["sha256"] and e["midi_sha256"] == d["midi_sha256"] == f["midi_sha256"]
    # A winner goes straight into an accept.py contract (final = the emitted pair, parent = original = O).
    o_mid = tmp/"O.mid"
    subprocess.check_call([folder/"midigenesis.exe", "midi-export", src, "--dialect", "funk", "--out", o_mid],
                          stdout=subprocess.DEVNULL)
    win = fast["decisions"][(fast["shortlist"] or [1])[0] - 1]["emitted_chart"]
    pair = lambda c, m: {"source": {"path": str(c), "sha256": sha(Path(c).read_bytes())},
                         "midi": {"path": str(m), "sha256": sha(Path(m).read_bytes())}}
    o = pair(src, o_mid)
    contract = dict(schema="mg.accept.contract/1", title="fixture", weights="funk", dialect="funk", lead="GTL",
                    final=pair(win["path"], win["midi_path"]), parent=o, original=o)
    (tmp/"c.json").write_text(json.dumps(contract), encoding="utf-8")
    p = subprocess.run([sys.executable, "-I", "-B", here/"accept.py", tmp/"c.json", "--bin-dir", folder],
                       capture_output=True)
    verdict = json.loads(p.stdout)
    assert verdict["verdict"] != "error" and verdict["hashes"]["final"]["source"] == win["sha256"], verdict.get("causes")
    print("morph_score_batch_test: 50 settings, batch %.1f s, full review %.1f s" % (fast_s, full_s))

    # experiment.py accepts the emitted list as a morph_batches entry (the shape check of expand()).
    import experiment
    ref = dict(lane="BASS", section=3)
    choices = experiment.expand(dict(reference=ref, morph_batches=[dict(id="m50", edits=emitted)]), tmp, True)
    assert len(choices) == 50 and all(c["batch"] == "m50" for c in choices)

    # --seconds defaults to 90; a transpose policy scoped by match.indices moves only the chosen notes.
    part = json.loads(subprocess.check_output([folder/"midigenesis.exe", "chart-extract", src, "--dialect", "funk",
                                               "--lane", "BASS", "--section", "3", "--boundary-policy", "preserve"]))
    total = len(part["request"]["notes"])
    scoped, _ = trial("--strategy", "prime_degrees", "--max-strength", "0.08",
                      "--policy", json.dumps({"scope": "selection", "transpose": -1, "match": {"indices": [1, 2]}}))
    assert scoped["budget_seconds"] == 90 and scoped["scored"]
    rows = [r for r in scoped["decisions"] if r.get("chart") is not None]
    assert rows and all(r["policy_targets"] == 2 and r["pitch_changes"] > 0 for r in rows), rows[:2]
    wide, _ = trial("--strategy", "prime_degrees", "--max-strength", "0.08", "--seconds", "900",
                    "--policy", json.dumps({"scope": "selection", "transpose": -1, "match": {"pitch": [0, 127]}}))
    assert wide["budget_seconds"] == 900 and all(r["policy_targets"] == total for r in wide["decisions"]
                                                 if r.get("chart") is not None) and total > 2
    # Bad indices: chart-morph refuses every setting with chart.morph.policy (rows refused, nothing scored).
    for bad in ([0], [total + 1], [1, 1], []):
        out, _ = trial("--strategy", "prime_degrees", "--max-strength", "0.08", "--seconds", "900",
                       "--policy", json.dumps({"transpose": -1, "match": {"indices": bad}}))
        assert out["scored"] == 0 and out["decisions"] and all(
            r["status"] == "refused" and "match.indices" in str(r["reason"]) for r in out["decisions"]), (bad, out)

    # Local CLI: up to 900 s; above it, refused. Policy runs cannot emit plain edits.
    err, _ = trial("--batch-score", "--seconds", "901", code=2)
    assert "(0,900]" in err
    err, _ = trial("--seconds", "30", "--policy", json.dumps({"transpose": -1, "match": {"pitch": [0, 127]}}),
                   "--strategy", "prime_degrees", "--emit-edits", str(tmp/"x.json"), code=2)
    assert "emit-edits" in err and not (tmp/"x.json").exists()

# The MCP/stdio path keeps 90 s.
args = dict(source=original.decode(), sha256=sha(original), dialect="funk", lane="BASS", section=3, lead="GTL",
            weights="funk", seconds=120)
lines = [json.dumps(dict(jsonrpc="2.0", id=1, method="initialize", params=dict(protocolVersion="2025-11-25"))),
         json.dumps(dict(jsonrpc="2.0", id=2, method="tools/call", params=dict(name="morph", arguments=args)))]
r = subprocess.run([sys.executable, "-I", "-B", here/"morph_stdio.py", "--bin-dir", folder],
                   input=("\n".join(lines) + "\n").encode(), capture_output=True, timeout=120)
assert json.loads(r.stdout.splitlines()[1])["result"]["isError"], r.stdout[:300]
print("morph_score_batch_test: OK")
