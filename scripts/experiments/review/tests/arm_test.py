"""MG-3651: the arm driver. A two-item single-lane arm (BASS, CLAV; lead CLAV) on the funk-002 dev fixture: a cap stops it
after item 1 (INCOMPLETE, item 2 pending), a resume runs item 2 only, --rerun keeps attempt 1, a planted started item
resumes in its own workspace, a changed declaration and a merge of two arms are refused (arm.mixed), QUIET starts no
item; receipt rules on planted MG-3647 receipts (COMPLETE only with every item finished and every lane accounted for).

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
    assert r["stop"] == "cap" and [i["state"] for i in r["items"]] == ["finished", "pending"], r["items"]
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

    r = A.run_arm(decl, inputs, ws, rerun="clav")   # attempt 2 beside attempt 1
    rec = json.loads((ws / "items/clav/item.json").read_text())
    assert [a["attempt"] for a in rec["attempts"]] == [1, 2] and (ws / "items/clav/run-1").is_dir() and (ws / "items/clav/run-2").is_dir()
    refused("", A.run_arm, decl, inputs, ws, "nobody")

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
