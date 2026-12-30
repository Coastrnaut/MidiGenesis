"""MG-3647: coverage records and receipts. Fixture rows for lead changed, lead untouched, empty scope, no-op and
refused; arm status and merge; then one Morph run and one experiment run on the funk-002 dev fixture (no private charts).

    python -I -B coverage_test.py [BIN_DIR]      (BIN_DIR or MG_BIN_DIR holds midigenesis and mg_evidence)
"""
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

HERE = Path(__file__).resolve().parents[1]
ROOT = HERE.parents[2]
BIN = Path(sys.argv[1] if len(sys.argv) > 1 else os.environ["MG_BIN_DIR"]).resolve()
os.environ["MG_BIN_DIR"] = str(BIN)
sys.path.insert(0, str(HERE))
import coverage as cov  # noqa: E402
import review_evidence as ev  # noqa: E402

FIXTURE = ROOT / "tests/fixtures/chart/funk-002.mgchart"
EXE = ".exe" if os.name == "nt" else ""


def event(i, *fields):
    return dict(index=i, id="%064x" % i, changed_fields=list(fields))


def note(start, pitch=60, velocity=80, duration=100):
    return dict(start=start, duration=duration, pitch=pitch, velocity=velocity)


def row(blocks, status="eligible"):
    return dict(scores=dict(chart=.9, midi=.9), status=status, evidence=blocks)


# Fixture 1: lead changed (two CLAV pitch changes, one CLAV note removed, one added) in an eligible row.
asked = cov.requested([dict(lane="CLAV", section=2, index=i, pitch=60) for i in (1, 2, 3)], "BASS", 2)
assert asked == {("CLAV", 2, "pitch"): 3}, asked
clav = dict(lane="CLAV", section=2, events=[event(1, "pitch"), event(2, "pitch")], omissions=[dict(index=3, id="c" * 64)],
            added=[note(0, 60, 81), note(500)], removed=[note(0, 60, 80)])   # one in-place velocity change, one added
changed = cov.record("lead-changed", asked, cov.actual(row([clav]), "CLAV"), True, True)
pitch = next(c for c in changed["counts"] if c["field"] == "pitch")
assert (pitch["requested"], pitch["applicable"], pitch["changed"], pitch["scored"], pitch["accepted"]) == (3, 3, 2, 2, 2)
assert changed["outcome"] == "tested" and changed["lead_changed"] and changed["lead_added"] == 1
assert changed["lead_counts"] == dict(changed=3, added=1, removed=1), changed["lead_counts"]   # gross, never netted
assert changed["lead_event_ids"] == sorted(["%064x" % 1, "%064x" % 2, "c" * 64]), changed["lead_event_ids"]

# Fixture 1b (eng-r7-p1 row 13f): a lane replace that only re-pitches or re-voices notes in place is tested, never a
# no-op. The replace reports the rewritten notes as one removed and one added (index None); an indexed event that
# already explains a pair is not counted twice; notes far apart stay a gross add and remove.
repitch = dict(lane="BASS", section=2, events=[dict(index=None, after=note(10, 62))], added=[note(10, 62)],
               removed=[note(10, 60)])
got = cov.record("replace-repitch", {}, cov.actual(row([repitch]), "CLAV"), True, False)
assert got["outcome"] == "tested" and [(c["field"], c["changed"]) for c in got["counts"]] == [("pitch", 1)], got
moved = dict(lane="BASS", section=2, events=[], added=[note(12, 60, 70, 90)], removed=[note(10, 60, 80, 100)])
fields = {c[2]: c[3] for c in cov.actual(row([moved]), "CLAV")["counts"]}
assert fields == dict(onset=1, duration=1, velocity=1), fields
indexed = dict(lane="BASS", section=2, events=[dict(event(1, "pitch"), before=note(10, 60), after=note(10, 62))],
               added=[note(10, 62)], removed=[note(10, 60)])
assert cov.actual(row([indexed]), "CLAV")["counts"] == [["BASS", 2, "pitch", 1]]
apart = dict(lane="BASS", section=2, events=[], added=[note(400)], removed=[note(10)])
assert cov.actual(row([apart]), "CLAV")["counts"] == [["BASS", 2, "added", 1], ["BASS", 2, "removed", 1]]

# Lead replace with the same note count (one lead note re-pitched, one moved far away) and a tied chord re-pitch
# (two notes at one onset, both re-pitched to one pitch class each: pair_events leaves the tie unpaired): gross counts.
same = dict(lane="CLAV", section=2, events=[], added=[note(10, 62), note(900)], removed=[note(10, 60), note(400)])
lc = cov.record("lead-same-count", {}, cov.actual(row([same]), "CLAV"), True, False)
assert lc["lead_changed"] and lc["lead_counts"] == dict(changed=1, added=1, removed=1), lc["lead_counts"]
chord = dict(lane="CLAV", section=2, events=[], added=[note(10, 63), note(10, 66)], removed=[note(10, 60), note(10, 64)])
lc = cov.record("lead-chord", {}, cov.actual(row([chord]), "CLAV"), True, False)
assert lc["lead_changed"] and lc["outcome"] == "tested" and sum(lc["lead_counts"].values()) >= 2, lc["lead_counts"]

# MG-3649: a traced block counts from its occurrences (gross); a reverted occurrence is never counted, a trimmed one
# counts with its changed fields; the lead ids are the occurrence ids.
occ = lambda oid, kind, *fields: dict(occurrence_id=oid, kind=kind, changed_fields=list(fields), ids=dict(scope_index=1))
trace = dict(schema="mg.edit.trace/1", occurrences=[occ("a", "changed", "pitch"), occ("b", "trimmed", "pitch", "duration"),
             occ("c", "reverted", "pitch"), occ("d", "added"), occ("e", "removed")])
got = cov.actual(row([dict(lane="CLAV", section=2, events=[event(9, "velocity")], edit_trace=trace)]), "CLAV")
assert got["counts"] == [["CLAV", 2, "added", 1], ["CLAV", 2, "duration", 1], ["CLAV", 2, "pitch", 2],
                         ["CLAV", 2, "removed", 1]], got["counts"]
assert got["lead_counts"] == dict(changed=2, added=1, removed=1) and got["lead_event_ids"] == ["a", "b", "d", "e"], got
assert got["matchers"] == [], got["matchers"]   # MG-3676: a trace without a matcher names none
named = cov.actual(row([dict(lane="CLAV", section=2, events=[], edit_trace=dict(trace, matcher=cov.ev.MATCH_INDEX)),
                        dict(lane="BASS", section=2, events=[event(1, "velocity")])]), "CLAV")
assert named["matchers"] == [cov.ev.MATCH_EDIT, cov.ev.MATCH_INDEX], named["matchers"]   # sorted by their JSON form
assert cov.record("named", {}, named, True, False)["matchers"] == named["matchers"]
reverted_only = cov.actual(row([dict(lane="CLAV", section=2, events=[], edit_trace=dict(trace, occurrences=[
    occ("c", "reverted", "pitch")]))]), "CLAV")
assert reverted_only["counts"] == [] and reverted_only["lead_sections"] == [], reverted_only

# Fixture 2: lead untouched (BASS velocity only), scored but not accepted.
bass_asked = cov.requested([dict(index=i, velocity=50) for i in (1, 2)], "BASS", 2)
untouched = cov.record("lead-untouched", bass_asked,
                       cov.actual(row([dict(lane="BASS", section=2, events=[event(1, "velocity")])], "loss"), "CLAV"),
                       True, False)
assert untouched["outcome"] == "tested" and not untouched["lead_changed"] and untouched["lead_event_ids"] == []
assert untouched["counts"][0]["changed"] == 1 and untouched["counts"][0]["accepted"] == 0

# Fixtures 3-5: empty scope, no-op and refused are listed with reasons and never count as tested.
empty = cov.record("empty", {("TPT", 1, "other"): 0}, outcome="empty-scope", reason="Expected 1 to 4096 section notes")
noop = cov.record("noop", bass_asked, cov.actual(row([dict(lane="BASS", section=2, events=[])]), "CLAV"), True, True)
refused = cov.record("refused", {("CLAV", 2, "pitch"): 1}, cov.actual(dict(status="refused"), "CLAV"), False, False,
                     reason="bundle refused: locked field")
assert (empty["outcome"], noop["outcome"], refused["outcome"]) == ("empty-scope", "no-op", "refused")
assert all(r["reason"] and not r["lead_changed"] and not any(c["changed"] for c in r["counts"]) for r in (empty, noop, refused))
assert refused["counts"][0]["applicable"] == 0

lanes = lambda *names: dict(sections=[2], other_lanes=["05 Toms"], lanes=[
    dict(lane=n, track=n, section=2, notes=0 if n == "LOCK" else 4, locked=4 if n == "LOCK" else 0, eligible=n != "LOCK")
    for n in names])
expect = lanes("BASS", "CLAV", "LOCK")
untested = cov.receipt([untouched, noop, refused, empty], expect, "CLAV", "a" * 64)
assert untested["status"] == "COMPLETE" and not untested["lead_tested"], untested["summary"]
assert "LEAD-NOT-TESTED CLAV" in untested["summary"] and untested["tested_lanes"] == ["BASS"]
assert untested["accounting"]["CLAV"].startswith("untested: refused") and untested["accounting"]["LOCK"] == "not eligible"
assert {u["outcome"] for u in untested["untested"]} == {"no-op", "refused", "empty-scope"}
lone = cov.receipt([untouched], expect, "CLAV", "a" * 64)
assert lone["arm"] == "single-lane" and lone["status"] == "INCOMPLETE" and lone["accounting"]["CLAV"] == "missing"
assert "missing CLAV" in lone["summary"]

# Arms: single-lane runs of one parent merge to COMPLETE; a lead test clears the flag; other parents are refused.
lead_run = cov.receipt([changed], expect, "CLAV", "a" * 64)
assert lead_run["lead_tested"] and "LEAD-NOT-TESTED" not in lead_run["summary"] and "lead CLAV tested (5 events)" in lead_run["summary"]
arm = cov.merge([lone, lead_run], ["bass", "clav"])
assert arm["status"] == "COMPLETE" and arm["lead_tested"] and arm["tested_lanes"] == ["BASS", "CLAV"], arm["summary"]
assert [r["id"] for r in arm["records"]] == ["bass/lead-untouched", "clav/lead-changed"]
try:
    cov.merge([lone, dict(lead_run, parent_sha256="b" * 64)])
except ValueError:
    pass
else:
    raise AssertionError("merged receipts of different parents")
pending = cov.receipt([changed, untouched, cov.record("late", bass_asked, outcome="pending", reason="deadline")],
                      expect, "CLAV", "a" * 64)
assert pending["status"] == "INCOMPLETE" and pending["open"] == ["late"]
both = cov.record("both", {**asked, **bass_asked}, cov.actual(row([clav, dict(lane="BASS", section=2,
                  events=[event(4, "start", "duration")])]), "CLAV"), True, True)
part = cov.receipt([both], expect, "CLAV", "a" * 64)
assert part["arm"] == "all-part" and part["changed_lanes"] == ["BASS", "CLAV"] and part["status"] == "COMPLETE"
assert {c["field"] for c in both["counts"] if c["lane"] == "BASS" and c["changed"]} == {"onset", "duration"}
assert part["sha256"] == ev.fingerprint({k: v for k, v in part.items() if k != "sha256"})
print("records, outcomes, arms and merge OK", flush=True)

# A real Morph run: BASS edited with lead CLAV (LEAD-NOT-TESTED), CLAV edited (lead tested), and an empty scope.
with tempfile.TemporaryDirectory(prefix="mg-3647-") as tmp:
    tmp = Path(tmp)
    sha = ev.file_hash(FIXTURE)

    def morph(lane, section, out, *more):
        args = [sys.executable, "-I", "-B", str(HERE / "morph.py"), str(FIXTURE), "--sha256", sha, "--dialect", "funk",
                "--weights", "funk", "--lane", lane, "--section", str(section), "--lead", "CLAV", "--bin-dir", str(BIN),
                "--seconds", "20", "--coverage-out", str(out)] + list(more)
        return subprocess.run(args, capture_output=True, text=True, timeout=300)

    p = morph("BASS", 2, tmp / "bass.json")
    assert p.returncode == 0, p.stderr[-500:]
    bass = json.loads((tmp / "bass.json").read_text(encoding="utf-8"))
    assert "LEAD-NOT-TESTED CLAV" in p.stderr and json.loads(p.stdout)["coverage"]["summary"] == bass["summary"]
    assert bass["tested_lanes"] == ["BASS"] and bass["status"] == "INCOMPLETE" and "CLAV" in bass["accounting"]
    assert {"BASS", "CLAV", "KICK"} <= {e["lane"] for e in bass["expected"]}, bass["expected"]
    p = morph("CLAV", 2, tmp / "clav.json")
    assert p.returncode == 0, p.stderr[-500:]
    clav_run = json.loads((tmp / "clav.json").read_text(encoding="utf-8"))
    assert clav_run["lead_tested"] and "LEAD-NOT-TESTED" not in p.stderr, clav_run["summary"]
    assert all(r["lead_changed"] == bool(r["lead_event_ids"]) for r in clav_run["records"] if r["outcome"] == "tested")
    # FR-004: strategies skipped before scoring, here by a lock on every field, are listed as untested with their reason.
    locks = tmp / "locks.json"
    locks.write_text(json.dumps(dict(all_lanes=["start", "release", "duration", "velocity", "pitch"])), encoding="utf-8")
    p = morph("BASS", 2, tmp / "locked.json", "--plan", str(locks))
    assert p.returncode == 0, p.stderr[-500:]
    skipped = json.loads((tmp / "locked.json").read_text(encoding="utf-8"))
    assert skipped["untested"] == [dict(id="strategy-" + name, outcome="refused", reason="field locked")
                                   for name in ("ex_accent_shaping", "ex_phrase_crescendo")], skipped["untested"]
    assert skipped["requests"]["tested"] == 0 and skipped["tested_lanes"] == [], skipped["summary"]
    assert {(c["field"], c["changed"], c["scored"]) for r in skipped["records"] for c in r["counts"]} == {("velocity", 0, 0)}
    p = morph("TPT", 1, tmp / "empty.json")
    assert p.returncode == 2 and "LEAD-NOT-TESTED CLAV" in p.stderr, p.stderr[-500:]
    assert json.loads((tmp / "empty.json").read_text(encoding="utf-8"))["requests"]["empty-scope"] == 1
    # Supplied bundles (--edits): a BASS morph change and a CLAV bundle; the CLAV one is the lead test.
    mid = tmp / "parent.mid"
    subprocess.run([str(BIN / ("midigenesis" + EXE)), "midi-export", str(FIXTURE), "--dialect", "funk", "--out", str(mid)],
                   capture_output=True, check=True)
    edits = tmp / "edits.json"
    edits.write_text(json.dumps([dict(morph=dict(changes=[dict(index=1, velocity=40)])),
                                 dict(bundle=[dict(lane="CLAV", section=2, index=1, velocity=41)])]), encoding="utf-8")
    p = subprocess.run([sys.executable, "-I", "-B", str(HERE / "morph.py"), str(FIXTURE), "--sha256", sha, "--dialect",
                        "funk", "--weights", "funk", "--lane", "BASS", "--section", "2", "--lead", "CLAV", "--bin-dir",
                        str(BIN), "--edits", str(edits), "--reference-midi", str(mid), "--midi-sha256", ev.file_hash(mid),
                        "--compact", "--coverage-out", str(tmp / "edits-cov.json")], capture_output=True, text=True, timeout=300)
    assert p.returncode == 0, p.stderr[-500:]
    supplied = json.loads((tmp / "edits-cov.json").read_text(encoding="utf-8"))
    assert [(r["id"], r["outcome"], r["lead_changed"]) for r in supplied["records"]] == [
        ("edit-1", "tested", False), ("edit-2", "tested", True)], supplied["records"]
    assert supplied["lead_tested"] and supplied["tested_lanes"] == ["BASS", "CLAV"], supplied["summary"]
    m = subprocess.run([sys.executable, "-I", "-B", str(HERE / "coverage.py"), "merge", str(tmp / "bass.json"),
                        str(tmp / "clav.json"), "--out", str(tmp / "arm.json")], capture_output=True, text=True, timeout=120)
    assert m.returncode == 0 and "lead CLAV tested" in m.stdout, (m.stdout, m.stderr)
    print("Morph receipts OK:", bass["summary"], flush=True)

    # The experiment runner writes coverage.json: one BASS velocity choice (lead CLAV untouched) and one refused choice.
    pkg = tmp / "package"
    pkg.mkdir()
    for f in HERE.glob("*.py"):
        shutil.copy2(f, pkg / f.name)
    for name in ("midigenesis", "mg_evidence", "midigenesis_studio_core"):
        shutil.copy2(BIN / (name + EXE), pkg / (name + EXE))
    inputs = tmp / "inputs"
    inputs.mkdir()
    src = inputs / "parent.mgchart"
    shutil.copyfile(FIXTURE, src)
    mid = inputs / "parent.mid"
    subprocess.run([str(BIN / ("midigenesis" + EXE)), "midi-export", str(src), "--dialect", "funk", "--out", str(mid)],
                   capture_output=True, check=True)
    plan = dict(schema="mg.experiment/1", budget=dict(seconds=600, workers=1), question="Is the lead tested?",
                reference=dict(source=dict(path=src.name, sha256=ev.file_hash(src)),
                               midi=dict(path=mid.name, sha256=ev.file_hash(mid)), kit="KIT", mix="MIX", weights="funk",
                               dialect="funk", lead="CLAV", lead_section=2, lane="BASS", section=2, plan={}),
                choices=[dict(id="soft", bundle=[dict(lane="BASS", section=2, index=1, velocity=40)]),
                         dict(id="bad", bundle=[dict(lane="BASS", section=2, index=1, seed=3)])])
    sys.path.insert(0, str(pkg))
    import experiment as ex  # noqa: E402  (the copy beside the binaries, as mg_offline_experiment installs it)
    ex.q.Pressure.busy = lambda self: False   # the test suite loads the machine; QUIET and every other check stay
    (tmp / "ws").mkdir()
    result = ex.run(plan, inputs, tmp / "ws", 1, 600)
    receipt = json.loads((tmp / "ws" / "coverage.json").read_text(encoding="utf-8"))
    assert result["coverage"]["sha256"] == receipt["sha256"] and "LEAD-NOT-TESTED CLAV" in receipt["summary"], receipt["summary"]
    outcomes = {r["id"]: r["outcome"] for r in receipt["records"]}
    assert outcomes["bad"] == "refused" and outcomes["soft"] in ("tested", "no-op"), (outcomes, [r.get("reason") for r in result["decisions"]])
    assert receipt["requests"]["refused"] == 1 and "CLAV" not in receipt["tested_lanes"]
    print("experiment receipt OK:", receipt["summary"], flush=True)
print("coverage: OK")
