"""MG-3641: batch scoring with the decision-154 guards on dev fixtures (funk-002 and variants made here).

AC-1 parts per candidate and one scorer start; AC-2 byte identity with suggest, studio chart analyze and single
acceptance; AC-3 guard-first refusal by RG7; AC-4 timing of 50 candidates (printed)."""
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import time

folder = Path(sys.argv[1]).resolve()
here = Path(__file__).resolve().parents[1]
root = here.parents[2]
sys.path.insert(0, str(here))
import accept

ev = accept.ev
cli = folder/"midigenesis.exe"
studio = folder/"midigenesis_studio_core.exe"
sha = ev.file_hash
canon = lambda x: ev.canonical(x)
GUARDS = ["HD1", "RG7", "bass_line", "held_ratio", "legato", "length", "pcset30", "silent"]


def accept_batch(path, *extra):
    p = subprocess.run([sys.executable, "-I", "-B", str(here/"accept.py"), "--batch", str(path), "--bin-dir", str(folder)]
                       + list(extra), capture_output=True)
    assert p.stdout, p.stderr.decode(errors='replace')[-3000:]
    return p.returncode, json.loads(p.stdout)


def make(tmp, name, text):
    src = tmp/(name + ".mgchart")
    src.write_text(text, encoding="utf-8", newline="\n")
    mid = tmp/(name + ".mid")
    subprocess.check_call([cli, "midi-export", src, "--out", mid, "--dialect", "funk", "--credit", "Pair A"],
                          stdout=subprocess.DEVNULL)
    return {"source": {"path": src.name, "sha256": sha(src)}, "midi": {"path": mid.name, "sha256": sha(mid)}}


def lane_notes(text, lane, fn):
    """Rewrite every note name of one lane's patterns with fn(match)."""
    out, inside = [], False
    for line in text.split("\n"):
        if line.startswith("PAT "):
            inside = line.split()[2] == lane
        elif inside and " : " in line:
            head, notes = line.split(" : ", 1)
            line = head + " : " + re.sub(r"([A-G][#b]?)(\d)", fn, notes)
        elif not line.strip():
            inside = False
        out.append(line)
    return "\n".join(out)


def bass_up(text):
    """Every BASS pattern one octave up: a planted RG7 median shift of 12 semitones."""
    return lane_notes(text, "BASS", lambda m: m.group(1) + str(int(m.group(2)) + 1))


def flat_lead(text):
    """The CLAV lead alternating C#4 and E4 only: a planted drop of its interval entropy (E1)."""
    k = iter(range(10 ** 6))
    return lane_notes(text, "CLAV", lambda m: "C#4" if next(k) % 2 == 0 else "E4")


with tempfile.TemporaryDirectory() as tmp:
    tmp = Path(tmp)
    base = (root/"tests/fixtures/chart/funk-002.mgchart").read_text(encoding="utf-8")
    o = make(tmp, "O", base)
    cands = {"same": o, "tempo": make(tmp, "tempo", base.replace("TEMPO 102", "TEMPO 104", 1)),
             "bassup": make(tmp, "bassup", bass_up(base)), "flat": make(tmp, "flat", flat_lead(base)),
             "drop": make(tmp, "drop", base.replace("-.gx : A3 C#4 D4 E4 E3 [G3 C#4 E4]", "-.g. : A3 C#4 D4 E4 E3", 1))}
    batch = dict(schema="mg.suggest.score_batch.input/1", dialect="funk", weights="funk", lead="CLAV", title="fixture",
                 original=o, candidates=[dict(id=k, **v) for k, v in cands.items()])
    (tmp/"b.json").write_text(json.dumps(batch), encoding="utf-8")
    km = {"schema": "mg.kit.keymap/1", "lanes": {"CLAV": {"ranges": [[0, 127]]}}}
    (tmp/"k.json").write_text(json.dumps(km), encoding="utf-8")

    # AC-1: every part per candidate, one scorer start, input order.
    rc, v = accept_batch(tmp/"b.json", "--keymap", str(tmp/"k.json"))
    assert rc == 0 and v["schema"] == "mg.accept.batch/1" and v["scorer_starts"] == 1 and v["probe_starts"] == 0, v
    assert [r["id"] for r in v["candidates"]] == list(cands) and v["mode"] == "score-all"
    assert v["rules_stamp"] == accept.RULES_STAMP + "+E1" and v["lead_track"] == "13 Clavinet", (v["rules_stamp"], v["lead_track"])
    for r in v["candidates"]:
        assert r["status"] == "scored", r
        assert sorted(r["guards"]) == GUARDS and set(r["scores"]) == {"chart", "midi"}
        assert r["v1_terms"]["chart"] and r["chart_v2"]["version"] == "mg.chart.v2/1"
        assert r["e1"]["term"] == "melody.interval_entropy"
    same = v["candidates"][0]
    assert same["e1"]["delta"] == 0 and all(g["verdict"] == "pass" for g in same["guards"].values()), same["guards"]
    assert same["refused_by"] is None and same["scores"] == v["original"]["scores"]
    up = v["candidates"][2]
    assert up["guards"]["RG7"]["verdict"] == "fail" and up["refused_by"] == "RG7", up["guards"]
    assert v["analyze_starts"] == len(cands), v["analyze_starts"]   # O once (shared), then each distinct candidate MIDI

    # MG-4755: older files are replaced by whole new ones, never emptied first: a second name of each keeps the older bytes.
    (tmp/"made").mkdir()
    olds = {tmp/"old_report": tmp/"r.json", tmp/"old_midi": tmp/"made/tempo.mid"}
    for old, name in olds.items():
        old.write_bytes(b"older")
        os.link(old, name)
    made = dict(batch, candidates=[dict(id="tempo", source=cands["tempo"]["source"])])
    (tmp/"made.json").write_text(json.dumps(made), encoding="utf-8")
    subprocess.check_call([cli, "suggest", "--score-batch", tmp/"made.json", "--midi-dir", tmp/"made", "--out", tmp/"r.json"],
                          stdout=subprocess.DEVNULL)
    assert all(old.read_bytes() == b"older" for old in olds), "an older file was emptied and written into"
    assert (tmp/"made/tempo.mid").read_bytes()[:4] == b"MThd" and json.loads((tmp/"r.json").read_bytes())["counts"]["scored"] == 1

    # AC-2: byte identity with the single commands.
    subprocess.check_call([cli, "suggest", "--score-batch", tmp/"b.json", "--out", tmp/"r.json", "--json"],
                          stdout=subprocess.DEVNULL)
    report = json.loads((tmp/"r.json").read_text(encoding="utf-8"))
    assert report["schema"] == "mg.suggest.score_batch/1" and report["counts"] == dict(candidates=5, scored=5, error=0)
    for row in report["candidates"]:
        pair = cands[row["id"]]
        src, mid = tmp/pair["source"]["path"], tmp/pair["midi"]["path"]
        single = json.loads(subprocess.check_output([cli, "suggest", src, "--reference-midi", mid, "--dialect", "funk",
                                                     "--weights", "funk", "--lead", "CLAV", "--source-sha256",
                                                     pair["source"]["sha256"], "--midi-sha256", pair["midi"]["sha256"],
                                                     "--json"]))
        single.pop("elapsed_seconds")
        assert canon(single) == canon(row["suggest"]), row["id"]
        env = json.loads(subprocess.check_output([studio, "studio", "chart", "analyze", src, "--dialect", "funk",
                                                  "--weights", "funk", "--lead-lane", "CLAV", "--original",
                                                  tmp/"O.mgchart", "--json"], stdin=subprocess.DEVNULL))
        assert env["ok"] and canon(env["result"]) == canon(row["analysis"]), row["id"]
        c = dict(schema="mg.accept.contract/1", title="fixture", weights="funk", dialect="funk", lead="CLAV",
                 final=dict(id=row["id"], **pair), parent=o, original=o)
        (tmp/"c.json").write_text(json.dumps(c), encoding="utf-8")
        p = subprocess.run([sys.executable, "-I", "-B", str(here/"accept.py"), str(tmp/"c.json"), "--bin-dir", str(folder),
                            "--keymap", str(tmp/"k.json")], capture_output=True)
        one = json.loads(p.stdout)
        rec = next(r for r in v["candidates"] if r["id"] == row["id"])
        for part in ("register", "harmony_drift", "legato", "lengths", "silent"):
            assert canon(one[part]) == canon(rec[part]), (row["id"], part)
        assert rec["scores"] == one["scores"]["final"], row["id"]
        # Decision 146: the batch's strict verdict and causes are accept.py's for the same contract, exactly.
        strict = dict(verdict=one["verdict"], causes=one["causes"], rules_stamp=one["rules_stamp"], category=one["category"],
                      witness=one["witness"],
                      e1_flags=one["e1"]["flags"], e1_registration=one["e1"]["registration"]["status"])
        assert canon(rec["strict"]) == canon(strict), (row["id"], rec["strict"], strict)
        print("score_batch_test: strict parity %s: %s %s" % (row["id"], one["verdict"], [x[:40] for x in one["causes"]]))
    # Decision 181: added or removed notes against the parent (O here) are their own category, from lane counts.
    cat = {r["id"]: r["category"] for r in v["candidates"]}
    # (flat's repeated chord tones merge, so it changes the CLAV count too)
    assert cat == dict(same="171-none", tempo="171-none", bassup="171-none", flat="171-add-remove",
                       drop="171-add-remove"), cat
    assert all(r["strict"]["category"] == r["category"] for r in v["candidates"])
    flat = next(r for r in v["candidates"] if r["id"] == "flat")
    assert any(x.startswith("e1_entropy_drop") for x in flat["strict"]["causes"]), flat["strict"]
    assert any("(RG7)" in x for x in up["strict"]["causes"]), up["strict"]
    # Witness fields (eng-r7-p2): margins with their boundary, five-state guard status, binding guards, a stable id.
    byid = {r["id"]: r["strict"]["witness"] for r in v["candidates"]}
    assert all(len(w["id"]) == 64 and w["parent"]["parent_is_O"] for w in byid.values())
    assert len({w["id"] for w in byid.values()}) == len(byid)
    assert byid["flat"]["guard_status"]["E1"] == "failed" and "E1" in byid["flat"]["binding_guards"], byid["flat"]["binding_guards"]
    assert byid["bassup"]["guard_status"]["RG7"] == "failed" and any(
        not x["passes"] for x in byid["bassup"]["margins"]["RG7"] if x["lane"].startswith("08"))
    g0 = byid["same"]["margins"]["gain"][0]   # delta 0 against the 1e-9 floor: exclusive, a fail, slack -1e-9
    assert g0["boundary"] == "exclusive" and not g0["passes"] and g0["slack"] < 0 and byid["same"]["guard_status"]["gain"] == "failed"
    assert byid["same"]["margins"]["E1"][0]["boundary"] == "inclusive" and byid["same"]["margins"]["E1"][0]["slack"] == 0.2
    # Decision 184: a step.json registered before E1_SINCE no longer grandfathers; the batch verdict inherits it.
    sub = tmp/"reg"
    sub.mkdir()
    for part in ("source", "midi"):
        shutil.copy(tmp/cands["flat"][part]["path"], sub/Path(cands["flat"][part]["path"]).name)
    (sub/"step.json").write_text(json.dumps(dict(step="flat", midi_sha256=cands["flat"]["midi"]["sha256"],
                                                 utc="2026-12-01T00:00:00Z")), encoding="utf-8")
    moved = {k: dict(x, path="reg/" + x["path"]) for k, x in cands["flat"].items()}
    (tmp/"r184.json").write_text(json.dumps(dict(batch, candidates=[dict(id="flat", **moved)])), encoding="utf-8")
    rc, r184 = accept_batch(tmp/"r184.json")
    s184 = r184["candidates"][0]["strict"]
    assert s184["e1_registration"] == "new" and any(x.startswith("e1_entropy_drop") for x in s184["causes"]), s184
    print("score_batch_test: AC-2 identical on %d candidates" % len(report["candidates"]))

    # A stale candidate hash is that candidate's error only; a stale O stops the batch.
    stale = dict(batch, candidates=batch["candidates"][:2] + [dict(batch["candidates"][2], midi=dict(
        cands["bassup"]["midi"], sha256="0" * 64))])
    (tmp/"s.json").write_text(json.dumps(stale), encoding="utf-8")
    rc, s = accept_batch(tmp/"s.json")
    assert rc == 0 and [r["status"] for r in s["candidates"]] == ["scored", "scored", "error"], s["candidates"]
    assert "sha256" in s["candidates"][2]["reason"] and s["candidates"][1]["silent"].startswith("not measured")
    (tmp/"s.json").write_text(json.dumps(dict(batch, original=dict(o, midi=dict(o["midi"], sha256="0" * 64)))),
                              encoding="utf-8")
    rc, s = accept_batch(tmp/"s.json")
    assert rc == 3 and s["verdict"] == "error"
    for bad in (dict(batch, schema="x"), dict(batch, candidates=[]),
                dict(batch, candidates=batch["candidates"][:1] * 2)):
        (tmp/"s.json").write_text(json.dumps(bad), encoding="utf-8")
        assert accept_batch(tmp/"s.json")[0] == 3
        p = subprocess.run([cli, "suggest", "--score-batch", tmp/"s.json", "--out", tmp/"x.json"], capture_output=True)
        assert p.returncode == 5 and not (tmp/"x.json").exists(), p
    p = subprocess.run([cli, "suggest", "--score-batch", tmp/"b.json", "--out", tmp/"b.json"], capture_output=True)
    assert p.returncode == 5 and b"--out names a file it reads" in p.stderr
    p = subprocess.run([cli, "suggest", "--score-batch", tmp/"b.json", "--out", tmp/"x.json", "--lead", "CLAV"],
                       capture_output=True)
    assert p.returncode == 5 and b"not accepted with --score-batch" in p.stderr

    # AC-3: guard-first refuses the planted candidate before scoring; report-only RG7 lets it through.
    rc, g = accept_batch(tmp/"b.json", "--guard-first")
    assert rc == 0 and g["mode"] == "guard-first" and g["scorer_starts"] == 1
    up = g["candidates"][2]
    assert up["status"] == "refused" and up["refused_by"] == "RG7" and up["scores"] is None and up["e1"] is None
    assert up["strict"] is None and up["category"] == "171-none"
    assert [r["status"] for r in g["candidates"][:2]] == ["scored", "scored"]
    (tmp/"u.json").write_text(json.dumps(dict(batch, candidates=batch["candidates"][2:3])), encoding="utf-8")
    rc, g = accept_batch(tmp/"u.json", "--guard-first")
    assert g["scorer_starts"] == 0 and g["candidates"][0]["status"] == "refused" and g["original"]["scores"] is None
    rc, g = accept_batch(tmp/"u.json", "--guard-first", "--register-report-only")
    up = g["candidates"][0]
    assert up["guards"]["RG7"]["verdict"] == "report_only" and up["refused_by"] != "RG7", up["guards"]
    print("score_batch_test: AC-3 RG7 refusal recorded, unscored in guard-first")

    # AC-4: 50 candidates in one start against 5 single scorer runs.
    many = []
    for i in range(50):
        many.append(dict(id="t%02d" % i, **make(tmp, "t%02d" % i, base.replace("TEMPO 102", "TEMPO %d" % (80 + i), 1))))
    (tmp/"m.json").write_text(json.dumps(dict(batch, candidates=many)), encoding="utf-8")
    t0 = time.perf_counter()
    rc, m = accept_batch(tmp/"m.json")
    wall = time.perf_counter() - t0
    assert rc == 0 and m["scorer_starts"] == 1 and m["counts"]["scored"] == 50, m.get("counts")
    t0 = time.perf_counter()
    for row in many[:5]:
        subprocess.check_call([cli, "suggest", tmp/row["source"]["path"], "--reference-midi", tmp/row["midi"]["path"],
                               "--dialect", "funk", "--weights", "funk", "--lead", "CLAV", "--json"],
                              stdout=subprocess.DEVNULL)
    single = (time.perf_counter() - t0) / 5
    # The batch gives each candidate its full strict verdict (decision 146), so the like-for-like cost is one
    # single accept.py run per candidate.
    t0 = time.perf_counter()
    for row in many[:3]:
        c = dict(schema="mg.accept.contract/1", title="fixture", weights="funk", dialect="funk", lead="CLAV",
                 final=row, parent=o, original=o)
        (tmp/"c.json").write_text(json.dumps(c), encoding="utf-8")
        subprocess.run([sys.executable, "-I", "-B", str(here/"accept.py"), str(tmp/"c.json"), "--bin-dir", str(folder)],
                       capture_output=True)
    single_accept = (time.perf_counter() - t0) / 3
    print("score_batch_test: AC-4 50 candidates with strict verdicts, scorer_starts 1, analyze_starts %d, batch %.2f s; "
          "single suggest %.2f s, single accept.py %.2f s each (50 projected %.2f s)" % (
              m["analyze_starts"], wall, single, single_accept, 50 * single_accept))
    assert wall < 50 * single_accept, (wall, single_accept)
print("score_batch_test: OK")
