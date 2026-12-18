"""MG-3651: the arm driver. A two-item single-lane arm (BASS, CLAV; lead CLAV) on the funk-002 dev fixture: a cap stops it
after item 1 (INCOMPLETE, item 2 pending), a resume runs item 2 only, --rerun keeps attempt 1, a planted started item
resumes in its own workspace, a changed declaration and a merge of two arms are refused (arm.mixed), QUIET starts no
item; receipt rules on planted MG-3647 receipts (COMPLETE only with every item finished and every lane accounted for).
MG-3679: every invocation writes envelope.json (treatment morph, nine label fields, one outcome per item); declared
controls (3 unchanged, 3 same-seed) are recorded as controls, never attempts, and a planted differing control is flagged;
a study without its two hashes is refused (study.unpinned).

    python -I -B arm_test.py [BIN_DIR]      (BIN_DIR or MG_BIN_DIR holds midigenesis and mg_evidence)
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
FIXTURE = ROOT / "tests/fixtures/chart/funk-002.mgchart"
EXE = ".exe" if os.name == "nt" else ""


def refused(code, fn, *args):
    try:
        fn(*args)
    except ValueError as error:
        assert str(error).startswith(code), error
        return
    raise AssertionError("expected " + code)


def why_failed(ws):
    """The reason of every failed row in the arm's run results, so that a failure under load says what broke."""
    found = []
    def walk(x):
        if isinstance(x, dict):
            if x.get("state") == "failed" and "reason" in x:
                found.append(x["reason"])
            for v in x.values():
                walk(v)
        elif isinstance(x, list):
            for v in x:
                walk(v)
    for path in sorted(ws.glob("items/*/run-*/result.json")):
        walk(json.loads(path.read_text(encoding="utf-8")))
    return found


with tempfile.TemporaryDirectory(prefix="mg-3651-") as tmp:
    tmp = Path(tmp)
    pkg = tmp / "package"   # the package as mg_offline_experiment installs it beside the binaries
    pkg.mkdir()
    for f in HERE.glob("*.py"):
        shutil.copy2(f, pkg / f.name)
    for name in ("midigenesis", "mg_evidence", "midigenesis_studio_core"):
        shutil.copy2(BIN / (name + EXE), pkg / (name + EXE))
    sys.path.insert(0, str(pkg))
    import arm as A  # noqa: E402
    import coverage as cov  # noqa: E402
    import queue_render  # noqa: E402
    import review_evidence as ev  # noqa: E402
    A.ex.q.Pressure.busy = lambda self: False   # the test suite loads the machine; QUIET and the other checks stay

    # Receipt rules on planted receipts (no experiment run).
    lanes = dict(sections=[2], other_lanes=[], lanes=[dict(lane=n, track=n, section=2, notes=4, locked=0, eligible=True)
                                                      for n in ("BASS", "CLAV")])
    asked = {("BASS", 2, "velocity"): 1}
    rec_b = cov.record("b", asked, outcome="refused", reason="planted")
    pin = dict(label="L" * 64, identity=dict(route="offline", sheet="s", prototype="p"))
    one = cov.receipt([rec_b], lanes, "CLAV", "a" * 64)
    item = lambda st: dict(attempts=[dict(attempt=1, state=st, stop="x")])
    r = A.build_receipt(pin, ["BASS", "CLAV", "TPT"], [("i1", item("finished"), one), ("i2", item("started"), None)], "cap")
    assert r["status"] == "INCOMPLETE" and r["lanes"]["TPT"] == "missing" and [i["state"] for i in r["items"]] == ["finished", "started"]
    assert "open i2" in r["summary"] and r["lanes"]["BASS"].startswith("untested: refused"), r
    r = A.build_receipt(pin, ["BASS"], [("i1", item("finished"), one), ("i2", None, None)], "done")
    assert r["status"] == "INCOMPLETE" and r["items"][1]["state"] == "pending"
    print("receipt rules OK", flush=True)

    # The dev-fixture arm.
    inputs = tmp / "inputs"
    inputs.mkdir()
    src = inputs / "parent.mgchart"
    shutil.copyfile(FIXTURE, src)
    mid = inputs / "parent.mid"
    subprocess.run([str(BIN / ("midigenesis" + EXE)), "midi-export", str(src), "--dialect", "funk", "--out", str(mid)],
                   capture_output=True, check=True)
    template = dict(schema="mg.experiment/1", budget=dict(seconds=300, workers=1), question="Arm: is each lane tested?",
                    reference=dict(source=dict(path=src.name, sha256=ev.file_hash(src)),
                                   midi=dict(path=mid.name, sha256=ev.file_hash(mid)), kit="KIT", mix="MIX",
                                   weights="funk", dialect="funk", lead="CLAV", lead_section=2, lane="BASS", section=2,
                                   plan={}),
                    choices=[dict(id="soft", bundle=[dict(lane="BASS", section=2, index=1, velocity=40)])])
    decl = dict(schema=A.SCHEMA, identity=dict(route="cli", sheet="legacy-funk-1", prototype="proto-1217", model="claude-opus-5-5",
                                  effort="high", output_ceiling=128000, wall_limit_s=3600),
                template=template, lanes=["BASS", "CLAV"], settings=dict(cap=1, max_wait=0),
                items=[dict(id="bass", title="BASS step"),
                       dict(id="clav", title="CLAV step", reference=dict(lane="CLAV"),
                            choices=[dict(id="clav-soft", bundle=[dict(lane="CLAV", section=2, index=1, velocity=41)])])])
    refused("arm.declaration", A.run_arm, dict(decl, items=decl["items"] * 2), inputs, tmp / "bad")
    refused("arm.declaration", A.run_arm, dict(decl, extra=1), inputs, tmp / "bad")
    refused("arm.declaration", A.run_arm, dict(decl, identity=dict(decl["identity"], output_ceiling=0)), inputs, tmp / "bad")
    assert not (tmp / "bad").exists()

    ws = tmp / "arm"
    r = A.run_arm(decl, inputs, ws)   # cap 1: item 1 only
    assert r["stop"] == "cap" and [i["state"] for i in r["items"]] == ["finished", "pending"], (r["items"], why_failed(ws))
    assert r["status"] == "INCOMPLETE" and json.loads((ws / "arm-receipt.json").read_text())["sha256"] == r["sha256"]
    first = (ws / "items/bass/item.json").read_bytes()
    assert json.loads(first)["attempts"][0]["receipt_sha256"] == json.loads((ws / "items/bass/run-1/coverage.json").read_text())["sha256"]
    assert json.loads(first)["attempts"][0]["call"] == dict(model="claude-opus-5-5", effort="high", output_ceiling=128000,
                                                            wall_limit_s=3600)   # parity rows 52, 57, 60
    print("cap stop OK:", r["summary"], flush=True)

    refused("arm.mixed", A.run_arm, dict(decl, identity=dict(decl["identity"], route="api")), inputs, ws)
    refused("arm.mixed", A.run_arm, dict(decl, settings=dict(cap=2, max_wait=0)), inputs, ws)
    refused("arm.mixed", A.run_arm, dict(decl, identity=dict(decl["identity"], output_ceiling=100000)), inputs, ws)

    r = A.run_arm(decl, inputs, ws)   # resume: item 1 is not run again
    assert (ws / "items/bass/item.json").read_bytes() == first and not (ws / "items/bass/run-2").exists()
    assert [i["state"] for i in r["items"]] == ["finished", "finished"] and r["stop"] == "done", r["items"]
    assert [g["items"] for g in r["groups"]] == [["bass", "clav"]] and set(r["lanes"]) == {"BASS", "CLAV"}
    assert r["status"] == ("COMPLETE" if r["groups"][0]["status"] == "COMPLETE" and "missing" not in r["lanes"].values()
                           else "INCOMPLETE"), r
    print("resume OK:", r["summary"], flush=True)

    # MG-3679: the envelope of the arm (no controls declared: a morph arm is flagged controls.incomplete, exit 3).
    envelope = lambda *a: subprocess.run([str(BIN / ("midigenesis" + EXE)), "envelope", *a], capture_output=True, text=True, timeout=120)
    env = json.loads((ws / "envelope.json").read_text())
    assert env["treatment"] == "morph" and env["driver"] == "experiment_arm" and len(env["label"]) == 9, env
    assert [o["cell"] for o in env["outcomes"]] == ["bass", "clav"] and {o["state"] for o in env["outcomes"]} == {"delivered"}
    assert env["cells"][0]["parent_sha256"] == template["reference"]["source"]["sha256"] and env["label"]["dialect"] == "funk"
    assert env["coverage"]["receipt_sha256"] == r["sha256"] and env["controls"] == []
    p = envelope("check", str(ws / "envelope.json"))
    assert p.returncode == 3 and "flag controls.incomplete" in p.stdout, (p.stdout, p.stderr)
    p = envelope("check", str(ws / "envelope.json"), "--study")
    assert p.returncode == 2 and "study." in p.stderr, p.stderr
    refused("study.unpinned", A.run_arm, dict(decl, purpose="study"), inputs, tmp / "study")
    assert not (tmp / "study").exists()
    print("envelope OK", flush=True)

    r = A.run_arm(decl, inputs, ws, rerun="clav")   # attempt 2 beside attempt 1
    rec = json.loads((ws / "items/clav/item.json").read_text())
    assert [a["attempt"] for a in rec["attempts"]] == [1, 2] and (ws / "items/clav/run-1").is_dir() and (ws / "items/clav/run-2").is_dir()
    refused("", A.run_arm, decl, inputs, ws, "nobody")

    # MG-3679: declared controls, 3 unchanged and 3 same-seed on one fixture; never attempts; a planted difference is flagged.
    ws4 = tmp / "arm4"
    ctl = dict(decl, items=decl["items"][:1], settings=dict(max_wait=0),
               controls=[dict(kind="unchanged", item="bass"), dict(kind="same_seed", item="bass")])
    A.run_arm(ctl, inputs, ws4)
    env = json.loads((ws4 / "envelope.json").read_text())
    assert len(env["controls"]) == 6 and env["verdict"]["reasons"] == [], env["controls"]
    assert len(json.loads((ws4 / "items/bass/item.json").read_text())["attempts"]) == 1   # controls are not attempts
    assert envelope("check", str(ws4 / "envelope.json")).returncode == 0
    assert all(c["input_sha256"] == c["output_sha256"] for c in env["controls"] if c["kind"] == "unchanged"), env["controls"]
    planted = json.loads((ws4 / "controls/same_seed-bass-3/control.json").read_text())
    A.atomic(ws4 / "controls/same_seed-bass-3/control.json", dict(planted, output_sha256="0" * 64))
    A.run_arm(ctl, inputs, ws4)   # every item finished: nothing runs again; the envelope is written again
    env = json.loads((ws4 / "envelope.json").read_text())
    assert "controls.disagreement" in env["verdict"]["reasons"], env["verdict"]
    p = envelope("check", str(ws4 / "envelope.json"))
    assert p.returncode == 3 and "flag controls.disagreement" in p.stdout, p.stdout
    edited = ws4 / "edited.json"
    edited.write_text(json.dumps(dict(env, verdict=dict(env["verdict"], reasons=[]))))
    p = envelope("check", str(edited))
    assert p.returncode == 2 and "envelope.edited" in p.stderr, p.stderr
    print("controls OK", flush=True)

    # A planted started item (interrupted mid-run) resumes in its own workspace.
    ws2 = tmp / "arm2"
    one_item = dict(decl, items=decl["items"][:1], settings=dict(max_wait=0))
    A.pin(ws2, one_item)
    (ws2 / "items/bass").mkdir()
    A.atomic(ws2 / "items/bass/item.json", dict(id="bass", title="", attempts=[dict(attempt=1, state="started", started_at=0, plan="x")]))
    r = A.run_arm(one_item, inputs, ws2)
    assert r["items"][0]["state"] == "finished" and r["items"][0]["attempt"] == 1 and not (ws2 / "items/bass/run-2").exists()
    print("interrupted resume OK", flush=True)

    # QUIET starts no item; arms of two labels never merge; one label merges.
    ws3 = tmp / "arm3"
    other = dict(one_item, identity=dict(decl["identity"], prototype="proto-2"))
    saved = queue_render.paused
    queue_render.paused = lambda: True
    try:
        r = A.run_arm(other, inputs, ws3)
    finally:
        queue_render.paused = saved
    assert r["stop"] == "QUIET" and r["items"][0]["state"] == "pending" and not (ws3 / "items/bass").exists(), r
    refused("arm.mixed", A.merge_receipts, [json.loads((ws / "arm-receipt.json").read_text()), r], ["a", "b"])
    same = A.merge_receipts([json.loads((ws / "arm-receipt.json").read_text())] * 2, ["m1", "m2"])
    assert [i["id"] for i in same["items"]] == ["m1/bass", "m1/clav", "m2/bass", "m2/clav"]

    # The command line: `midigenesis experiment arm --status` through the installed entry point.
    p = subprocess.run([sys.executable, "-I", "-B", str(pkg / "experiment.py"), "arm", "--status", "--workspace", str(ws)],
                       capture_output=True, text=True, timeout=120)
    assert p.returncode == 0 and p.stdout.startswith("ARM "), (p.returncode, p.stdout, p.stderr)
    p = subprocess.run([sys.executable, "-I", "-B", str(pkg / "experiment.py"), "arm", "--status", "--workspace", str(tmp)],
                       capture_output=True, text=True, timeout=120)
    assert p.returncode == 2 and "arm.workspace" in p.stderr, p.stderr
print("arm: OK")
