"""Experiment runner fixes from research's runner check (prototype 3): a bounded wait under CPU, memory or disk
pressure with a split stop reason; the acceptance rules stamp and rule_hashes at the top of every result.json;
the run's own CPU time; and the kept files of ineligible rows. Synthetic cases first, then runs on the funk-002 dev
fixture (no private charts).

    python -I -B runner_fixes_test.py [BIN_DIR]      (BIN_DIR or MG_BIN_DIR holds midigenesis and mg_evidence)
"""
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import time

HERE = Path(__file__).resolve().parents[1]
ROOT = HERE.parents[2]
BIN = Path(sys.argv[1] if len(sys.argv) > 1 else os.environ["MG_BIN_DIR"]).resolve()
os.environ["MG_BIN_DIR"] = str(BIN)
EXE = ".exe" if os.name == "nt" else ""
FIXTURE = ROOT / "tests/fixtures/chart/funk-002.mgchart"


class FakePressure:
    """busy() answers from a list, then stays at its last answer."""
    def __init__(self, answers):
        self.answers, self.calls, self.unknown = list(answers), 0, False

    def busy(self):
        self.calls += 1
        return self.answers.pop(0) if len(self.answers) > 1 else self.answers[0]


def remove_tree(path):
    """Delete the scratch folder, retrying (8 bounded tries) only Windows' WinError 5: a copied exe may stay locked
    for a moment after its process ends. Any other error is raised at once."""
    for n in range(8):
        try:
            shutil.rmtree(path)
            return
        except PermissionError as e:
            if getattr(e, "winerror", None) != 5 or n == 7:
                raise
            time.sleep(0.25 * (n + 1))


tmp = Path(tempfile.mkdtemp(prefix="mg-runner-fixes-"))
burners = []  # busy sibling processes of part 2; ended in the finally below even when an assertion fails
try:
    # The package folder: this checkout's scripts beside the binaries, as mg_offline_experiment installs them.
    pkg = tmp / "package"
    pkg.mkdir()
    for f in HERE.glob("*.py"):
        shutil.copy2(f, pkg / f.name)
    for name in ("midigenesis", "mg_evidence", "midigenesis_studio_core"):
        shutil.copy2(BIN / (name + EXE), pkg / (name + EXE))
    sys.path.insert(0, str(pkg))
    import experiment as ex  # noqa: E402
    import accept  # noqa: E402
    import queue_render  # noqa: E402

    # 1. Bounded wait. QUIET stops at once; CPU, memory and disk wait with back-off and give up after max_wait.
    slept = []
    capacity = queue_render.capacity
    for message, block in (("QUIET", "QUIET"), ("memory pressure", "memory"), ("low disk space", "disk")):
        queue_render.capacity = lambda path, m=message: ex.require(False, m)
        assert ex.capacity_block(tmp, FakePressure([False])) == block
    queue_render.capacity = lambda path: ex.require(False, "QUIET")
    assert ex.wait_for_capacity(tmp, FakePressure([True]), 600, sleep=slept.append) == ("QUIET", 0) and not slept
    queue_render.capacity = lambda path: None
    assert ex.wait_for_capacity(tmp, FakePressure([False]), 600, sleep=slept.append) == (None, 0) and not slept
    why, waited = ex.wait_for_capacity(tmp, FakePressure([True, True, True, False]), 600, sleep=slept.append)
    assert why is None and slept == [1, 2, 4], slept           # cleared after three polls, doubling back-off
    slept.clear()
    why, waited = ex.wait_for_capacity(tmp, FakePressure([True]), 0.3)   # real sleep: gives up after the bound
    assert why == "CPU" and 0.3 <= waited < 5, (why, waited)
    why, waited = ex.wait_for_capacity(tmp, FakePressure([True]), 0)     # 0 stops at once
    assert why == "CPU" and waited < 1
    why, _ = ex.wait_for_capacity(tmp, FakePressure([True]), 600, cancelled=lambda: True, sleep=slept.append)
    assert why == "CPU" and not slept                          # a cancel never waits
    queue_render.capacity = capacity
    assert ex.STOPS == {"QUIET": "QUIET", "CPU": "CPU pressure", "memory": "memory pressure", "disk": "low disk space"}
    print("bounded wait: QUIET at once, back-off 1/2/4, bound, cancel, split reasons OK", flush=True)

    # 2. End to end on funk-002: one BASS velocity choice.
    inputs = tmp / "inputs"
    inputs.mkdir()
    src = inputs / "parent.mgchart"
    shutil.copyfile(FIXTURE, src)
    mid = inputs / "parent.mid"
    subprocess.run([str(BIN / ("midigenesis" + EXE)), "midi-export", str(src), "--dialect", "funk", "--out", str(mid)],
                   capture_output=True, check=True)
    plan = dict(schema="mg.experiment/1", budget=dict(seconds=600, workers=1), question="Does a softer note help?",
                reference=dict(source=dict(path=src.name, sha256=ex.digest(src)), midi=dict(path=mid.name,
                               sha256=ex.digest(mid)), kit="KIT", mix="MIX", weights="funk", dialect="funk",
                               lead="CLAV", lead_section=2, lane="BASS", section=2, plan={}),
                choices=[dict(id="soft", bundle=[dict(lane="BASS", section=2, index=1, velocity=40)]),
                         dict(id="far", bundle=[dict(lane="BASS", section=2, index=9999, velocity=40)])])

    # Three busy sibling processes started before the runner's first call: the runner's own job object must not
    # count them (prototype 3 read 124.8 CPU seconds for 6.5 s elapsed from the containing job).
    # The runs below fake CPU pressure; the machine's real memory and disk state must not decide them (the test runs in
    # parallel with the rest of the suite, and a loaded machine stopped the run with "memory pressure" instead).
    queue_render.capacity = lambda path: None
    burners += [subprocess.Popen([sys.executable, "-I", "-c", "while True: pass"]) for _ in range(3)]
    # Pressure that never clears and max_wait 0: the run stops with the CPU reason and loses nothing.
    ex.q.Pressure = lambda: FakePressure([True])
    (tmp / "ws-cpu").mkdir()
    stopped = ex.run(plan, inputs, tmp / "ws-cpu", 1, 600, max_wait=0)
    assert stopped["stop"] == "CPU pressure", stopped["stop"]
    # Pressure that clears after two polls: the run waits, records the wait, and finishes.
    ex.q.Pressure = lambda: FakePressure([True, True, False])
    (tmp / "ws").mkdir()
    result = ex.run(plan, inputs, tmp / "ws", 1, 600, max_wait=60)
    assert result["stop"] == "authorized choices exhausted", result["stop"]
    assert result["capacity_waits"] and result["capacity_waits"][0]["reason"] == "cleared", result["capacity_waits"]
    for b in burners:
        b.kill()
        b.wait()
    print("run: CPU pressure stop at max_wait 0; wait then finish", result["capacity_waits"], flush=True)

    # 3b. CPU time: this run's process tree, plus the runner process alone, never the containing job.
    busy = result["elapsed"] - result["capacity_waits"][0]["seconds"]
    assert 0 <= result["cpu_seconds_process"] <= result["cpu_seconds"], (result["cpu_seconds_process"], result["cpu_seconds"])
    if os.name == "nt":
        assert result["cpu_scope"] == "runner process tree (own job object)", result["cpu_scope"]
        assert result["cpu_seconds"] < 2 * busy + 2, (result["cpu_seconds"], busy)   # burners would add about 3 x busy
    print("cpu_seconds %.2f (process %.2f) for %.2f s busy, scope %s" % (result["cpu_seconds"],
          result["cpu_seconds_process"], busy, result["cpu_scope"]), flush=True)

    # 3. The acceptance rules at the top level, whether or not acceptance ran on any row.
    expected = accept.run_rules()
    assert result["rules_stamp"] == expected["rules_stamp"] == "128-142+RG7+HD1+E1", result.get("rules_stamp")
    assert result["rule_hashes"] == expected["rule_hashes"] and stopped["rule_hashes"] == expected["rule_hashes"]
    assert result["rule_hashes"]["files"]["accept.py"] == ex.digest(pkg / "accept.py")
    # A velocity choice never runs acceptance; a scored row says why (R8-9), an unscored row carries nothing.
    skipped = dict(verdict="not run", causes=["guards: not run in the runner (credit needs accept.py)"])
    assert all(r.get("acceptance", skipped) == skipped for r in result["decisions"]), [r.get("acceptance") for r in result["decisions"]]
    assert any("acceptance" in r for r in result["decisions"])
    saved = json.loads((tmp / "ws" / "result.json").read_text(encoding="utf-8"))
    assert saved["rules_stamp"] == result["rules_stamp"] and saved["rule_hashes"] == result["rule_hashes"]
    print("rules stamp and rule_hashes at the top of result.json OK", flush=True)
    # 5. Ineligible rows keep their candidate pair (when one was built) and refusal record (MG-3647 follow-up).
    rows = {r["id"]: r for r in result["decisions"]}
    for r in rows.values():
        if r["state"] == "completed" and not r.get("eligible"):
            kept = r["kept"]
            refusal = json.loads((tmp / "ws" / kept["refusal"]).read_text(encoding="utf-8"))
            assert refusal["status"] == r["status"] and refusal.get("reason") == r.get("reason"), refusal
            if "scores" in r:
                assert ex.digest(tmp / "ws" / kept["chart"]) == r["source_sha256"]
                assert ex.digest(tmp / "ws" / kept["midi"]) == r["scores"]["midi_sha256"] == refusal["scores"]["midi_sha256"]
            else:
                assert kept["chart"] is None and kept["midi"] is None
    assert rows["soft"].get("kept", {}).get("chart") and rows["far"]["kept"]["refusal"], (rows["soft"], rows["far"])
    print("ineligible rows: candidate pair and refusal record kept", flush=True)

    # 4. accept.py --help describes the contract; MG_BIN_DIR stands in for --bin-dir.
    acc = [sys.executable, "-I", "-B", str(pkg / "accept.py")]
    usage = subprocess.run(acc + ["--help"], capture_output=True, text=True, timeout=60).stdout
    assert all(t in usage for t in ('"schema": "mg.accept.contract/1"', '"final"', '"parent"', '"original"', "MG_BIN_DIR"))
    bare = {k: v for k, v in os.environ.items() if k != "MG_BIN_DIR"}
    p = subprocess.run(acc + [str(tmp / "c.json")], capture_output=True, text=True, timeout=60, env=bare)
    assert p.returncode == 2 and "give --bin-dir or set MG_BIN_DIR" in p.stderr, p.stderr[-300:]
    pair = dict(source=dict(path="parent.mgchart", sha256=ex.digest(src)), midi=dict(path="parent.mid", sha256=ex.digest(mid)))
    (inputs / "c.json").write_text(json.dumps(dict(schema="mg.accept.contract/1", title="fixture", weights="funk",
                                   dialect="funk", lead="CLAV", final=pair, parent=pair, original=pair)), encoding="utf-8")
    p = subprocess.run(acc + [str(inputs / "c.json")], capture_output=True, text=True, timeout=300,
                       env=dict(bare, MG_BIN_DIR=str(pkg)))
    assert p.returncode == 3 and json.loads(p.stdout)["verdict"] == "retained reference", (p.returncode, p.stderr[-400:])
    print("accept.py: contract in --help, MG_BIN_DIR default OK", flush=True)
finally:
    for b in burners:
        if b.poll() is None:
            b.kill()
            b.wait()
    remove_tree(tmp)
print("runner fixes: OK")
