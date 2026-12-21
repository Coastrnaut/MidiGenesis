"""MG-3650: write-once run receipts and the paired cold-run speed comparison.

Synthetic receipts first (the success case and every refusal: a planted warm run, a planted CPU scope error, too few,
unpaired, not alternating, damaged, mixed arm), the write-once numbering, then real runs on the funk-002 dev fixture:
an experiment cold run and warm rerun in one workspace, and a Morph run twice with one history folder.

    python -I -B receipts_test.py [BIN_DIR]      (BIN_DIR or MG_BIN_DIR holds midigenesis and mg_evidence)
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
import receipts as rc  # noqa: E402
import review_evidence as ev  # noqa: E402

FIXTURE = ROOT / "tests/fixtures/chart/funk-002.mgchart"
EXE = ".exe" if os.name == "nt" else ""
OWN = rc.OWN_SCOPES[0]


def planted(started, wall, cpu=1.0, scope=OWN, reused=0, computed=4, build="b1"):
    return rc.build("experiment", started, "authorized choices exhausted", wall, cpu, scope, 2, reused, computed,
                    {"midigenesis.exe": build, "experiment.py": "s1"}, dict(plan="p"), None)


def speed(tmp, arms):
    """Write each arm's receipts and run the speed command; returns (exit code, stdout JSON or error text)."""
    argv = [sys.executable, "-I", "-B", str(HERE / "receipts.py"), "speed"]
    for name, items in arms:
        argv += ["--arm", name]
        for r in items:
            path, _ = rc.write(tmp / "speed" / name, r)
            argv.append(str(path))
    p = subprocess.run(argv, capture_output=True, text=True, timeout=120)
    return p.returncode, (json.loads(p.stdout) if p.returncode == 0 else json.loads(p.stderr.strip().splitlines()[-1])["error"])


with tempfile.TemporaryDirectory(prefix="mg-3650-") as tmp:
    tmp = Path(tmp)
    # 1. Write once: a second write takes the next number; an existing name is never replaced.
    one = planted(1, 10.0)
    p1, n1 = rc.write(tmp / "w", one)
    p2, n2 = rc.write(tmp / "w", one)
    assert (n1, n2) == (1, 2) and p1.name == "run-0001.json" and p2.name == "run-0002.json", (p1, p2)
    before = p1.read_bytes()
    try:
        with p1.open("xb") as f:
            f.write(b"{}")
        raise AssertionError("an existing receipt was opened for writing")
    except FileExistsError:
        pass
    assert p1.read_bytes() == before
    assert rc.cache_state(0, 3) == "cold" and rc.cache_state(3, 0) == "warm" and rc.cache_state(1, 2) == "mixed"
    assert planted(1, 1, scope="containing job")["cpu_seconds"] is None
    print("write-once numbering and cache states OK", flush=True)

    # 2. Speed: 3 + 3 alternating cold runs pair; every planted fault is refused with its code.
    a = [planted(t, 10.0, 8.0) for t in (100, 300, 500)]
    b = [planted(t, 6.0, 5.0, build="b2") for t in (200, 400, 600)]
    code, out = speed(tmp / "ok", [("A", a), ("B", b)])
    assert code == 0 and len(out["pairs"]) == 3 and abs(out["wall_ratio_median"] - 0.6) < 1e-9, out
    assert abs(out["cpu_ratio_median"] - 0.625) < 1e-9 and "-40.00%" in out["summary"], out
    cases = {
        "speed.not_cold": [("A", a[:2] + [planted(500, 1.0, reused=4, computed=0)]), ("B", b)],   # planted warm rerun
        "speed.cpu_scope": [("A", a), ("B", b[:2] + [planted(600, 6.0, 30.0, scope="containing job", build="b2")])],
        "speed.too_few": [("A", a[:2]), ("B", b[:2])],
        "speed.unpaired": [("A", a), ("B", b + [planted(700, 6.0, build="b2")])],
        "speed.not_alternating": [("A", a), ("B", [planted(t, 6.0, build="b2") for t in (550, 560, 570)])],
        "speed.arm_mixed": [("A", a[:2] + [planted(500, 10.0, build="b9")]), ("B", b)],
    }
    for want, arms in cases.items():
        code, err = speed(tmp / want, arms)
        assert code == 2 and err.startswith(want), (want, code, err)
    damaged = dict(a[0], wall_seconds=1.0)
    code, err = speed(tmp / "damaged", [("A", [damaged] + a[1:]), ("B", b)])
    assert code == 2 and err.startswith("speed.damaged"), err
    mixed = [planted(t, 10.0, reused=2, computed=2) for t in (100, 300, 500)]
    code, err = speed(tmp / "mixed", [("A", mixed), ("B", b)])
    assert code == 2 and err.startswith("speed.not_cold"), err
    print("speed: paired 3+3 cold OK; refused", sorted(cases) + ["speed.damaged", "speed.not_cold (mixed)"], flush=True)

    # 3. Experiment: a cold run, then a warm rerun in the same workspace (the package installed beside the binaries,
    # as mg_offline_experiment does).
    pkg = tmp / "package"
    pkg.mkdir()
    for f in HERE.glob("*.py"):
        shutil.copy2(f, pkg / f.name)
    for name in ("midigenesis", "mg_evidence", "midigenesis_studio_core"):
        shutil.copy2(BIN / (name + EXE), pkg / (name + EXE))
    sys.path.insert(0, str(pkg))
    import experiment as ex  # noqa: E402
    ex.q.Pressure.busy = lambda self: False   # the test suite loads the machine; QUIET and every other check stay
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
                choices=[dict(id="soft", bundle=[dict(lane="BASS", section=2, index=1, velocity=40)])])
    ws = tmp / "ws"
    ws.mkdir()
    first = ex.run(plan, inputs, ws, 1, 600)
    receipt1 = ws / "receipts" / "run-0001.json"
    kept = receipt1.read_bytes()
    r1 = rc.load(receipt1)
    assert first["receipt"]["file"] == "receipts/run-0001.json" and r1["cache"] == dict(state="cold", reused=0, computed=1), r1
    assert r1["workers"] == 1 and r1["cpu_scope_own"] and r1["cpu_seconds"] is not None and r1["kind"] == "experiment"
    assert {"midigenesis.exe" if os.name == "nt" else "midigenesis", "python"} & set(r1["hashes"]["binaries"])
    assert {"experiment.py", "receipts.py"} <= set(r1["hashes"]["scripts"]), r1["hashes"]
    assert ex.digest(ws / r1["report"]["file"]) == r1["report"]["sha256"]
    copy1 = (ws / "reports" / "result-0001.json").read_bytes()
    second = ex.run(plan, inputs, ws, 1, 600)
    r2 = rc.load(ws / "receipts" / "run-0002.json")
    assert r2["cache"]["state"] == "warm" and r2["cache"]["reused"] == 1, r2["cache"]
    assert second["receipt"]["cache_state"] == "warm" and receipt1.read_bytes() == kept
    assert (ws / "reports" / "result-0001.json").read_bytes() == copy1 and (ws / "reports" / "result-0002.json").exists()
    # Scores are untouched: both runs give the same decisions.
    pick = lambda res: [(d["id"], d["state"], d.get("scores", {}).get("chart")) for d in res["decisions"]]  # noqa: E731
    assert pick(first) == pick(second), (pick(first), pick(second))
    code, err = speed(tmp / "real", [("A", [r1, r1, r1]), ("B", [r2, r2, r2])])
    assert code == 2 and err.startswith("speed.not_cold"), err
    print("experiment: run-0001 cold, run-0002 warm (reused 1), receipt 1 unchanged, two report copies; warm refused",
          flush=True)

    # 4. Morph: the same setting run twice with one history folder: cold, then warm or mixed.
    sha = ev.file_hash(FIXTURE)
    history = tmp / "history"

    def morph():
        args = [sys.executable, "-I", "-B", str(HERE / "morph.py"), str(FIXTURE), "--sha256", sha, "--dialect", "funk",
                "--weights", "funk", "--lane", "BASS", "--section", "2", "--lead", "CLAV", "--bin-dir", str(BIN),
                "--seconds", "400", "--history", str(history)]
        p = subprocess.run(args, capture_output=True, text=True, timeout=500)
        assert p.returncode == 0, p.stderr[-800:]
        return json.loads(p.stdout)

    # Both searches must finish: with 60 s a loaded machine cut the cold run short and the two results differed.
    m1 = morph()
    m2 = morph()
    assert not m1.get("timed_out") and not m2.get("timed_out"), (m1.get("completion_reason"), m2.get("completion_reason"))
    k1, k2 = m1["run_receipt"], m2["run_receipt"]
    assert k1["cache"]["state"] == "cold" and k1["cache"]["computed"] > 0, k1["cache"]
    assert k2["cache"]["state"] in ("warm", "mixed") and k2["cache"]["reused"] > 0, k2["cache"]
    assert Path(k1["file"]).name == "run-0001.json" and Path(k2["file"]).name == "run-0002.json", (k1["file"], k2["file"])
    assert rc.load(k1["file"])["sha256"] == k1["sha256"] and k1["kind"] == "morph" and k1["workers"] == 1
    assert [d.get("midi_sha256") for d in m1["decisions"]] == [d.get("midi_sha256") for d in m2["decisions"]]
    print("Morph: run-0001 %s, run-0002 %s (reused %d, computed %d)" % (
        k1["cache"]["state"], k2["cache"]["state"], k2["cache"]["reused"], k2["cache"]["computed"]), flush=True)

print("receipts_test: OK")
