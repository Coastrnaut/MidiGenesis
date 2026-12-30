"""MG-3648: experiment.py scaffold derives an indexed edit-list plan that reproduces a step from its parent. Round trip
on the funk-002 dev fixture (no private charts): make a step with the runner, scaffold it back from the parent, check
the plan reproduces the step's sha256 (inside the command and in a separate run); then the $fields block, kit and mix
refusals and the step refusals.

    python -I -B scaffold_test.py [BIN_DIR]      (BIN_DIR or MG_BIN_DIR holds midigenesis and mg_evidence)
"""
import contextlib
import io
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
EXE = ".exe" if os.name == "nt" else ""
FIXTURE = ROOT / "tests/fixtures/chart/funk-002.mgchart"


def refused(text, **kw):
    try:
        ex.scaffold(**dict(base, **kw))
    except ValueError as error:
        assert text in str(error), str(error)
        return str(error)
    raise AssertionError("accepted: " + text)


with tempfile.TemporaryDirectory(prefix="mg-scaffold-") as tmp:
    tmp = Path(tmp)
    pkg = tmp / "package"
    pkg.mkdir()
    for f in HERE.glob("*.py"):
        shutil.copy2(f, pkg / f.name)
    for name in ("midigenesis", "mg_evidence", "midigenesis_studio_core"):
        shutil.copy2(BIN / (name + EXE), pkg / (name + EXE))
    sys.path.insert(0, str(pkg))
    import experiment as ex  # noqa: E402
    ex.q.Pressure.busy = lambda self: False   # the test suite loads the machine; QUIET and every other check stay

    parent = tmp / "in" / "parent.mgchart"   # no parent.mid beside it: the scaffold exports one beside the plan
    parent.parent.mkdir()
    shutil.copyfile(FIXTURE, parent)
    before = {p.name: p.read_bytes() for p in parent.parent.iterdir()}

    # 1. A step made by the runner from the parent: pitch, start, duration and velocity in two lanes and sections.
    notes = {k: ex.chart_notes(parent, "funk", *k)[0] for k in (("BASS", 2), ("CLAV", 3))}
    b, c = notes[("BASS", 2)], notes[("CLAV", 3)]
    bundle = [dict(lane="BASS", section=2, index=1, velocity=b[0]["velocity"] - 3),
              dict(lane="BASS", section=2, index=2, duration=max(1, b[1]["duration"] - 5)),
              dict(lane="CLAV", section=3, index=1, velocity=c[0]["velocity"] - 2, pitch=c[0]["pitch"] + 1),
              dict(lane="CLAV", section=3, index=2, start=c[1]["start"] + 1)]
    mid = tmp / "make" / "parent.mid"
    mid.parent.mkdir()
    subprocess.run([str(pkg / ("midigenesis" + EXE)), "midi-export", str(parent), "--dialect", "funk", "--out", str(mid)],
                   capture_output=True, check=True)
    shutil.copyfile(parent, mid.parent / "parent.mgchart")
    make = dict(schema="mg.experiment/1", question="make a step", budget=dict(workers=1, seconds=300),
                reference=dict(source=dict(path="parent.mgchart", sha256=ex.digest(parent)),
                               midi=dict(path="parent.mid", sha256=ex.digest(mid)), weights="funk", dialect="funk",
                               lead="CLAV", lead_section=3, lane="BASS", section=2, kit="symbolic", mix="symbolic",
                               plan={}),
                choices=[dict(id="s", bundle=bundle)])
    (tmp / "ws0").mkdir()
    made = next(r for r in ex.run(make, mid.parent, tmp / "ws0", 1, 300)["decisions"] if r["id"] == "s")
    assert made["state"] == "completed" and made.get("source_sha256"), str(made)[:600]
    kept = made.get("kept") or {}
    take = tmp / "ws0" / kept["chart"] if kept.get("chart") else None
    if take is None:   # an eligible row keeps its pair as a comparison or hand-off instead
        take = next(p for p in (tmp / "ws0" / "work").rglob("take.mgchart") if ex.digest(p) == made["source_sha256"])
    step = tmp / "in" / "step.mgchart"
    shutil.copyfile(take, step)
    print("step made by the runner:", made["status"], flush=True)

    # 2. Scaffold it back: the plan reproduces the step exactly (AC-1), inside the command and in a separate run (AC-3).
    out = tmp / "plans" / "plan.json"
    out.parent.mkdir()
    base = dict(parent=parent, step=step, lead="CLAV", kit="symbolic", mix="symbolic", out=out)
    report = ex.scaffold(**base)
    assert report["reproduced"] is True and report["candidate_sha256"] == ex.digest(step), report
    plan = json.loads(out.read_text(encoding="utf-8"))
    got = sorted(plan["choices"][0]["bundle"], key=lambda e: (e["section"], e["lane"], e["index"]))
    assert got == plan["choices"][0]["bundle"] == sorted(bundle, key=lambda e: (e["section"], e["lane"], e["index"])), got
    ref = plan["reference"]
    assert (ref["lane"], ref["section"], ref["lead_section"], ref["lead"]) == ("BASS", 2, 2, "CLAV"), ref
    assert ref["source"]["path"] == "../in/parent.mgchart" and ref["midi"]["path"] == "parent.mid", ref
    assert (out.parent / "parent.mid").is_file()   # exported beside the plan
    (tmp / "ws").mkdir()
    rerun = next(r for r in ex.run(plan, out.parent, tmp / "ws", 1, 300)["decisions"] if r["id"] == "step")
    assert rerun["source_sha256"] == ex.digest(step), rerun.get("source_sha256")
    assert {p.name: p.read_bytes() for p in parent.parent.iterdir() if p.name != "step.mgchart"} == before
    print("round trip: %d edits reproduce the step (%s...)" % (report["edits"], report["step_sha256"][:12]), flush=True)

    # 3. $fields documents every field (AC-2); the runner accepted the plan with it present (above).
    assert {"lane", "section", "index", "pitch", "start", "duration", "velocity", "reference.lane",
            "reference.section", "reference.lead", "reference.lead_section", "reference.kit",
            "reference.mix"} <= set(plan["$fields"]), sorted(plan["$fields"])
    assert "symbolic" in plan["$fields"]["reference.kit"] and "64-hex" in plan["$fields"]["reference.mix"]
    # The command line: --kit none is refused with the allowed forms and writes nothing; --no-verify exits 0.
    cmd = [sys.executable, "-I", "-B", str(pkg / "experiment.py"), "scaffold", "--parent", str(parent), "--step",
           str(step), "--lead", "CLAV", "--mix", "symbolic", "--out"]
    p = subprocess.run(cmd + [str(tmp / "plans" / "none.json"), "--kit", "none"], capture_output=True, text=True,
                       timeout=600)
    error = json.loads(p.stderr.strip().splitlines()[-1])["error"]
    assert p.returncode == 2 and '"symbolic"' in error and "64-hex" in error and 'got "none"' in error, p.stderr
    assert not (tmp / "plans" / "none.json").exists()
    p = subprocess.run(cmd + [str(tmp / "plans" / "quick.json"), "--kit", "a" * 64, "--parent-midi",
                              str(out.parent / "parent.mid"), "--no-verify"], capture_output=True, text=True, timeout=600)
    quick = json.loads(p.stdout)
    assert p.returncode == 0 and quick["verified"] is False and quick["reproduced"] is None, (p.returncode, p.stderr[-300:])
    print("$fields, kit/mix refusal and --no-verify OK", flush=True)

    # 4. Refusals (US3): a written --out, an equal step, a dropped note, and the 4096 limit is the runner's.
    refused("--out must be a new file")
    refused("the step equals its parent", step=parent, out=tmp / "plans" / "same.json")
    whole = []
    for section in range(1, 11):
        n, _ = ex.chart_notes(parent, "funk", "BASS", section)
        if n:
            s0 = subprocess.run([str(pkg / ("midigenesis" + EXE)), "chart-extract", str(parent), "--dialect", "funk",
                                 "--lane", "BASS", "--section", str(section), "--boundary-policy", "preserve"],
                                capture_output=True)
            part = json.loads(s0.stdout)
            whole += [dict(x, start=x["start"] + part["begin_tick"]) for x in part["request"]["notes"]]
            whole += [x for x in part["request"]["locked_notes"] if x not in whole]
    s3 = json.loads(subprocess.run([str(pkg / ("midigenesis" + EXE)), "chart-extract", str(parent), "--dialect", "funk",
                                    "--lane", "BASS", "--section", "3", "--boundary-policy", "preserve"],
                                   capture_output=True).stdout)
    gone = next(x for x in whole if s3["begin_tick"] <= x["start"] and x["start"] + x["duration"] <= s3["end_tick"])
    req = tmp / "in" / "req.json"
    req.write_text(json.dumps(dict(schema="mg.chart.replace/1", dialect="funk", source_sha256=ex.digest(parent),
                                   lanes=[dict(lane="BASS", notes=[x for x in whole if x is not gone])])), encoding="utf-8")
    dropped = tmp / "in" / "dropped.mgchart"
    p = subprocess.run([str(pkg / ("midigenesis" + EXE)), "chart-replace", str(req), "--base", str(parent), "--out",
                        str(dropped)], capture_output=True, text=True)
    assert p.returncode == 0, p.stderr[-300:]
    msg = refused("indexed edits cannot add or remove notes", step=dropped, out=tmp / "plans" / "drop.json")
    assert "BASS section 3" in msg, msg
    assert not (tmp / "plans" / "drop.json").exists() and not (tmp / "plans" / "same.json").exists()
    print("refusals OK:", msg, flush=True)

    # 5. FR-008: another number of sections. FR-012: the command guide names every field.
    longer = tmp / "in" / "longer.mgchart"
    longer.write_bytes(parent.read_bytes() + b"\nSECTION \"More\" 1\n")
    refused("section count differs", step=longer, out=tmp / "plans" / "longer.json")
    guide = (ROOT / "docs/cli/README.md").read_text(encoding="utf-8")
    guide = guide[guide.index("##### Plan scaffold from a registered step"):guide.index("#### Experiment lifecycle")]
    unnamed = [k for k in plan["$fields"] if "`%s`" % k.replace("[]", "").split(".")[-1] not in guide]
    assert not unnamed, unnamed

    # 6. Planted notes and planted runs (the true ones take minutes): 4096 changed notes are written and 4097 are not; a run
    # that gives another chart, or none, is reported as false or null with exit 3, and the plan stays (FR-009, FR-010).
    count = 0
    ex.chart_notes = lambda chart, dialect, lane, section: (
        [dict(pitch=40, start=i, duration=1, velocity=60 + (chart.name == step.name)) for i in range(count)]
        if (lane, section) == ("BASS", 1) else [], [])
    given = dict(parent_midi=out.parent / "parent.mid", verify=False)
    count = 4096
    assert ex.scaffold(**dict(base, out=tmp / "plans" / "most.json", **given))["edits"] == 4096
    count = 4097
    refused("4097 changed notes exceed the 4096-edit limit", out=tmp / "plans" / "more.json", **given)
    assert not (tmp / "plans" / "longer.json").exists() and not (tmp / "plans" / "more.json").exists()
    count = 1
    for name, row, want in (("other", dict(source_sha256="0" * 64), False), ("none", dict(reason="stopped early"), None)):
        ex.run = lambda *a, **k: dict(stop="planted stop", decisions=[dict(row, id="step")])
        target, text = tmp / "plans" / ("run-%s.json" % name), io.StringIO()
        with contextlib.redirect_stdout(text):
            code = ex.scaffold_main(["--parent", str(parent), "--step", str(step), "--lead", "CLAV", "--kit", "symbolic", "--mix",
                                      "symbolic", "--parent-midi", str(given["parent_midi"]), "--out", str(target)])
        said = json.loads(text.getvalue())
        assert code == 3 and said["reproduced"] is want and said["stop"] == "planted stop" and target.is_file(), said
        assert (said["step_sha256"], said["candidate_sha256"]) == (ex.digest(step), row.get("source_sha256")), said
    print("sections, field list, 4096 notes and an unproved plan OK", flush=True)
print("scaffold: OK")
