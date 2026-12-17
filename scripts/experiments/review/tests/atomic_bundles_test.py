"""MG-3644: lane replace entries, generator steps that add or remove notes, auto-split bundles over 512 changes and
final-state overlap checks, end to end on the funk-002 dev fixture (no private charts)."""
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

folder = Path(sys.argv[1]).resolve()
here = Path(__file__).resolve().parents[1]
root = here.parents[2]
sys.path.insert(0, str(here))
import review_evidence as ev  # noqa: E402

cli = folder/"midigenesis.exe"
sha = ev.file_hash


def call(*args, ok=True):
    p = subprocess.run([str(cli)] + [str(a) for a in args], capture_output=True, timeout=300)
    assert (p.returncode == 0) == ok, (args[:2], p.returncode, p.stderr.decode(errors="replace")[:400])
    return json.loads(p.stdout) if ok and p.stdout.strip() else p.stderr.decode(errors="replace")


def experiment(plan, base, workspace):
    """Run the experiment runner from the binary folder in this process. The CPU-pressure pause is switched off here
    only, because the test suite itself loads the machine; QUIET and every other check stay."""
    sys.path.insert(0, str(folder))
    import experiment as ex
    ex.q.Pressure.busy = lambda self: False
    workspace.mkdir()
    return ex.run(plan, base, workspace, 1, 900)


def lane_notes(chart, lane):
    """The lane's full notes in absolute ticks, from the per-section extracts (crossing notes once)."""
    notes, part = [], None
    count = sum(line.startswith("SECTION ") for line in Path(chart).read_text(encoding="utf-8").splitlines())
    for section in range(1, count + 1):
        p = subprocess.run([str(cli), "chart-extract", str(chart), "--dialect", "funk", "--lane", lane, "--section",
                            str(section), "--boundary-policy", "preserve"], capture_output=True)
        if p.returncode:
            err = p.stderr.decode(errors="replace")
            assert "section notes" in err, err[:300]   # an empty section of this lane
            continue
        part = json.loads(p.stdout)
        notes += [dict(n, start=n["start"]+part["begin_tick"]) for n in part["request"]["notes"]]
        notes += [n for n in part["request"]["locked_notes"] if n not in notes]
    return sorted(notes, key=lambda n: (n["start"], n["pitch"], n["duration"], n["velocity"])), part


import chart_review  # noqa: E402
one = dict(lane="BASS", section=3, index=1, velocity=60)
assert len(chart_review.groups({"bundle": [one]*4096}, 3, "BASS")[0][2]["morph"]["changes"]) == 4096
try:
    chart_review.groups({"bundle": [one]*4097}, 3, "BASS")
except ValueError as error:
    assert "4096" in str(error)
else:
    raise AssertionError("a 4097-change bundle was accepted")

with tempfile.TemporaryDirectory(prefix="mg-3644-") as tmp:
    tmp = Path(tmp)
    inputs = tmp/"inputs"
    inputs.mkdir()
    src = inputs/"parent.mgchart"
    shutil.copyfile(root/"tests/fixtures/chart/funk-002.mgchart", src)
    mid = inputs/"parent.mid"
    call("midi-export", src, "--dialect", "funk", "--out", mid)
    parent_bytes = src.read_bytes()

    # 1. chart-replace on the whole BASS lane: one note removed, one repitched, one added in section 3.
    bass, _ = lane_notes(src, "BASS")
    s3 = call("chart-extract", src, "--dialect", "funk", "--lane", "BASS", "--section", "3", "--boundary-policy", "preserve")
    begin = s3["begin_tick"]
    inside = [n for n in bass if begin <= n["start"] and n["start"]+n["duration"] <= s3["end_tick"]]
    gone, moved = inside[0], inside[1]
    new = [n for n in bass if n is not gone]
    new[new.index(moved)] = dict(moved, pitch=moved["pitch"]+12)
    new.append(dict(start=begin, duration=30, pitch=101, velocity=90))
    doc = dict(schema="mg.lane.replace/1", lanes=[dict(lane="BASS", notes=new)])
    rfile = inputs/"bass.replace.json"
    rfile.write_text(json.dumps(doc), encoding="utf-8")
    req = tmp/"req.json"
    req.write_text(json.dumps(dict(schema="mg.chart.replace/1", dialect="funk", source_sha256=sha(src),
                                   lanes=doc["lanes"])), encoding="utf-8")
    out = tmp/"child.mgchart"
    answer = call("chart-replace", req, "--base", src, "--out", out)
    assert [s["section"] for s in answer["scopes"]] == [3], answer["scopes"]
    assert len(answer["scopes"][0]["added"]) == 2 and len(answer["scopes"][0]["removed"]) == 2
    back, _ = lane_notes(out, "BASS")
    assert sorted(map(ev.tuple4, back)) == sorted(map(ev.tuple4, new)), "lane replace readback"
    print("chart-replace whole lane: add, remove, repitch OK", flush=True)

    # 2. Final state, not edit by edit: two notes trade places (each would overlap the other on the way).
    a, b = inside[2], inside[3]
    swap = [n for n in bass if n not in (a, b)] + [dict(a, start=b["start"], duration=b["duration"]),
                                                   dict(b, start=a["start"], duration=a["duration"])]
    req.write_text(json.dumps(dict(schema="mg.chart.replace/1", dialect="funk", source_sha256=sha(src),
                                   lanes=[dict(lane="BASS", notes=swap)])), encoding="utf-8")
    call("chart-replace", req, "--base", src)
    # 3. A real final-state overlap is refused with the notes named, and nothing is written.
    clash = new + [dict(start=begin+10, duration=30, pitch=101, velocity=90)]
    req.write_text(json.dumps(dict(schema="mg.chart.replace/1", dialect="funk", source_sha256=sha(src),
                                   lanes=[dict(lane="BASS", notes=clash)])), encoding="utf-8")
    out.unlink()
    err = call("chart-replace", req, "--base", src, "--out", out, ok=False)
    assert "chart.replace.overlap" in err and "pitch 101" in err and str(begin+10) in err and not out.exists(), err
    assert src.read_bytes() == parent_bytes
    print("final-state swap applies; real overlap refused and named; no partial output", flush=True)

    # 4. The experiment runner: a batch mixing a lane replace and a supplied morph, and a stale replace.
    grow = inputs/"grow.replace.json"   # one added note only: the lane's note count changes (decision 181)
    grow.write_text(json.dumps(dict(doc, lanes=[dict(lane="BASS", notes=bass + [dict(start=begin, duration=30, pitch=101,
                                                                                    velocity=90)])])), encoding="utf-8")
    shrink = inputs/"shrink.replace.json"   # one removed note only (a generator that drops a note)
    shrink.write_text(json.dumps(dict(doc, lanes=[dict(lane="BASS", notes=[n for n in bass if n is not gone])])),
                      encoding="utf-8")
    stale = inputs/"stale.replace.json"
    stale.write_text(json.dumps(doc), encoding="utf-8")
    stale_ref = dict(path=stale.name, sha256=sha(stale))
    stale.write_text(json.dumps(dict(doc, lanes=[dict(lane="BASS", notes=new[:-1])])), encoding="utf-8")
    plan = dict(schema="mg.experiment/1", budget=dict(seconds=900, workers=1), question="Does a whole-lane replace score and pass the guards?",
                reference=dict(source=dict(path=src.name, sha256=sha(src)), midi=dict(path=mid.name, sha256=sha(mid)),
                               kit="KIT", mix="MIX", weights="funk", dialect="funk", lead="GTL", lead_section=3,
                               lane="BASS", section=3, plan={}),
                morph_batches=[dict(id="R", section=3, edits=[
                    dict(replace=dict(path=rfile.name, sha256=sha(rfile))),
                    dict(morph=dict(changes=[dict(index=1, velocity=max(1, s3["request"]["notes"][0]["velocity"]-1))])),
                    dict(replace=stale_ref),
                    dict(replace=dict(path=grow.name, sha256=sha(grow))),
                    dict(replace=dict(path=shrink.name, sha256=sha(shrink)))])])
    # 5. Auto-split: 600 velocity edits (parts of 512 and 88) and a two-note swap, each one row.
    sn = s3["request"]["notes"]
    big = []   # 600 distinct notes over several lanes and sections, each one step softer
    for code in ("BASS", "CLAV", "GTL", "KICK", "SNARE", "HAT"):
        for number in range(1, 11):
            q = subprocess.run([str(cli), "chart-extract", str(src), "--dialect", "funk", "--lane", code, "--section",
                                str(number), "--boundary-policy", "preserve"], capture_output=True)
            if q.returncode:
                continue
            for i, n in enumerate(json.loads(q.stdout)["request"]["notes"], 1):
                if len(big) < 600 and n["velocity"] > 1:
                    big.append(dict(lane=code, section=number, index=i, velocity=n["velocity"]-1))
    assert len(big) == 600, len(big)
    x, y = sn[2], sn[3]
    swap_bundle = [dict(lane="BASS", section=3, index=3, start=y["start"], duration=y["duration"]),
                   dict(lane="BASS", section=3, index=4, start=x["start"], duration=x["duration"])]
    plan["morph_batches"].append(dict(id="S", section=3, edits=[dict(bundle=big), dict(bundle=swap_bundle)]))
    pfile = inputs/"plan.json"
    pfile.write_text(json.dumps(plan), encoding="utf-8")
    result = experiment(plan, inputs, tmp/"ws")
    print("stop:", result.get("stop"), flush=True)
    rows = {r["id"]: r for r in result["decisions"]}
    r1, r2, r3 = rows["R-01"], rows["R-02"], rows["R-03"]
    assert r1["state"] == "completed" and r1.get("kind") == "lane replace", str(r1)[:3000]
    assert r1["replaced_lanes"] == ["BASS"] and r1["notes_added"] == 2 and r1["notes_removed"] == 2, str(r1)[:600]
    assert r1["acceptance"]["verdict"] in ("strict pass", "retained reference", "inconclusive", "pending", "error", "not run")
    assert r1["acceptance"]["verdict"] == "strict pass" or not r1.get("eligible"), "eligible only on a strict pass"
    assert r2["state"] == "completed" and "acceptance" not in r2, str(r2)[:400]
    assert r3["state"] == "invalid" and "stale" in r3["reason"], str(r3)[:400]
    r4 = rows["R-04"]
    assert r4["state"] == "completed" and r4["notes_added"] == 1 and r4["notes_removed"] == 0, str(r4)[:600]
    # Decision 181: every row carries its category next to its verdict.
    assert r4["category"] == "171-add-remove" and r1["category"] == r2["category"] == "171-none", (r4["category"], r1["category"])
    r5 = rows["R-05"]
    assert r5["state"] == "completed" and r5["notes_added"] == 0 and r5["notes_removed"] == 1, str(r5)[:600]
    assert r5["category"] == "171-add-remove" and "acceptance" in r4 and "acceptance" in r5
    assert r3["category"] == "171-none" and all("category" in r for r in result["decisions"])
    assert all("category" in v for v in result["verified"] + result.get("finalists", []))
    assert rows["S-01"]["state"] == "completed" and rows["S-01"]["parts"] == [512, 88], str(rows["S-01"])[:400]
    assert rows["S-02"]["state"] == "completed", str(rows["S-02"])[:400]
    # 6. A bundle whose final state overlaps is refused with its bundle positions named.
    clash_bundle = [dict(lane="BASS", section=3, index=2, pitch=x["pitch"], start=x["start"]+1)]
    plan2 = dict(plan, morph_batches=[dict(id="O", section=3, edits=[dict(bundle=clash_bundle)])])
    pfile.write_text(json.dumps(plan2), encoding="utf-8")
    o1 = {r["id"]: r for r in experiment(plan2, inputs, tmp/"ws2")["decisions"]}["O-01"]
    assert o1["status"] == "refused" and "overlap" in o1["reason"] and "bundle positions 1 (part 1)" in o1["reason"], str(o1)[:500]
    assert src.read_bytes() == parent_bytes
    print("auto-split [512, 88], swap applies, final overlap named", flush=True)
    # The acceptance call itself (decisions 171-173): a pair equal to its parent is a tie, never a strict pass.
    import experiment as ex
    proof = tmp/"acc"/"work"/"p1"
    proof.mkdir(parents=True)
    shutil.copyfile(src, proof/"take.mgchart")
    shutil.copyfile(mid, proof/"take.mid")
    (proof/"manifest.json").write_text(json.dumps(dict(handoff=[dict(chart="take.mgchart", midi="take.mid")],
                                                       comparisons=[])), encoding="utf-8")
    ref = dict(source=dict(path=str(src)), midi=dict(path=str(mid)), weights="funk", dialect="funk", lead="GTL")
    verdict = ex.acceptance(dict(proof="p1"), tmp/"acc", ref, dict(title="fixture"), inputs)
    assert verdict["verdict"] == "retained reference" and verdict["rules_stamp"], verdict
    print("experiment: lane replace scored with acceptance", r1["acceptance"]["verdict"], "; stale refused", flush=True)
print("cli.experiment_atomic_bundles: OK")
