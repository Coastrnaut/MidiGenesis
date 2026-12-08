"""MG-912 oracle: `mg_evidence results write|check` against scripts/experiments/evidence.py on planted roots.

    python -I oracle.py EXE WORK
Plants the results self-test root (six synthetic entries, every outcome, one without a folder, a non-ASCII title and
a `|` in a reason) twice, then for each step changes both roots the same way, runs evidence.py on one and mg_evidence
on the other and compares stdout, exit code and every file under the results folder. Prints FAIL lines, then a count.
"""
import json
import shutil
import subprocess
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(REPO / "scripts" / "experiments"))
sys.path.insert(0, str(REPO / "tests" / "r6" / "runner"))
import oracle_evidence  # noqa: E402  (MG-964: the pre-MG-964 evidence.py; the repository's forwards to mg_evidence)
EV = oracle_evidence.load()
import freeze  # noqa: E402

EXE, WORK = sys.argv[1], Path(sys.argv[2])
PY, CPP = WORK / "py", WORK / "cpp"
fails, steps = [], 0


def python_side(verb, root):
    if verb == "write":
        reg = EV.results_build(root)
        EV.results_write(root)
        doc = {"entries": len(reg["entries"]), "outcome": "written_with_problems" if reg["problems"] else "written",
               "problems": reg["problems"], "written": [f"{EV.RESULTS}/registry.json", f"{EV.RESULTS}/registry.md"]}
    else:
        f = EV.results_check(root)
        doc = {"failures": f, "outcome": "failed" if f else "ok"}
    return 0, EV.dumps(doc)


def files(root):
    base = root / EV.RESULTS
    return {p.relative_to(base).as_posix(): p.read_bytes() for p in sorted(base.rglob("*")) if p.is_file()}


def step(name, verb, change=None, expect=None):
    global steps
    steps += 1
    for root in (PY, CPP):
        if change:
            change(root)
    prc, pout = python_side(verb, PY)
    r = subprocess.run([EXE, "results", verb, "--root", str(CPP)], capture_output=True, timeout=300)
    cout = r.stdout.decode("utf-8")
    if (prc, pout) != (r.returncode, cout):
        fails.append(f"{name}: exit {r.returncode} vs {prc}\n--- python\n{pout}--- mg_evidence\n{cout}{r.stderr.decode()}")
    elif files(PY) != files(CPP):
        fails.append(f"{name}: files under results differ")
    elif expect and expect not in pout:
        fails.append(f"{name}: '{expect}' not in {pout}")


def plant(root):
    exp = root / freeze.EXPERIMENTS
    exp.parent.mkdir(parents=True, exist_ok=True)
    specs = [(1, "contrast", "F1"), (2, "contrast", "F1"), (3, "contrast", "F2"), (4, "census", "none"),
             (5, "check", "none"), (6, "by_construction", "none")]
    text = "\n\n".join(EV._entry(*s) for s in specs).replace("Synthetic entry 3", "Synthetic entry 3 \u00e9t\u00e9 \u2013 r\u00e9")
    exp.write_text("# Experiments\n\n" + text + "\n", encoding="utf-8")


def result(n, outcome, **extra):
    def change(root):
        e = list(freeze.load(root)[0].values())[n - 1]
        EV._result(root, e, outcome, **extra)
    return change


def edit(rel, fn):
    def change(root):
        p = root / EV.RESULTS / rel
        fn(p)
    return change


PRIMARY = {"estimate": 0.25, "interval": [0.1, 0.4], "p_raw": 0.012, "mde": 0.2}
shutil.rmtree(WORK, ignore_errors=True)
for root in (PY, CPP):
    plant(root)
    for n, out, extra in [(1, "support", {"primary": PRIMARY}), (2, "null", {"primary": dict(PRIMARY, estimate=0.01, p_raw=0.61)}),
                          (3, "contrary", {"primary": dict(PRIMARY, estimate=-0.3, p_raw=0.004), "reason": "a | b \u00fc"}),
                          (4, "not_estimable", {"reason": "no paired units", "coverage": [{"arm": "a", "n": 0}]}),
                          (5, "not_run", {"reason": "freeze_mismatch"})]:
        result(n, out, **extra)(root)
step("check before write", "check", expect="registry.json is missing")
step("write clean", "write", expect='"outcome": "written"')
step("check clean", "check", expect='"outcome": "ok"')
reg = (PY / EV.RESULTS / "registry.json").read_bytes()


def planted(mutate):
    def change(root):
        doc = json.loads(reg)
        mutate(doc)
        (root / EV.RESULTS / "registry.json").write_text(json.dumps(doc), encoding="utf-8")
    return change


step("removed row", "check", planted(lambda d: d["entries"].pop(0)), "E01: missing from the committed registry")
step("changed outcome", "check", planted(lambda d: d["entries"][1].update(outcome="support")), "E02: committed outcome support")
step("same content, other bytes", "check", planted(lambda d: None), "differs from a fresh build")
step("restore", "check", lambda r: (r / EV.RESULTS / "registry.json").write_bytes(reg), '"outcome": "ok"')
step("result changed after write", "check", result(2, "support", primary=PRIMARY), "E02: committed outcome null differs")
step("restored result", "check", result(2, "null", primary=dict(PRIMARY, estimate=0.01, p_raw=0.61)), '"outcome": "ok"')
step("stale markdown", "check", edit("registry.md", lambda p: p.write_bytes(p.read_bytes() + b"x")), "registry.md differs")
step("wrong entry hash", "write", edit("E-01/result.json", lambda p: p.write_text(json.dumps(
    dict(json.loads(p.read_text(encoding="utf-8")), entry_sha256="0" * 64)), encoding="utf-8")), "E01: result.json names entry")
step("wrong weight", "write", edit("E-01/result.json", lambda p: p.write_text(json.dumps(
    dict(json.loads(p.read_text(encoding="utf-8")), entry_sha256=None, weight="census")), encoding="utf-8")), "weight/family")
step("unknown outcome", "write", result(1, "maybe", primary=PRIMARY), "unknown outcome 'maybe'")
step("manifest outcome", "write", lambda r: (result(1, "support", primary=PRIMARY)(r), edit("E-01/manifest.json", lambda p: p.write_text(
    json.dumps({"outcome": "null"}), encoding="utf-8"))(r)), "E01: manifest outcome null differs")
step("missing manifest", "write", edit("E-01/manifest.json", lambda p: p.unlink()), "without its manifest.json")
step("unreadable result", "write", edit("E-02/result.json", lambda p: p.write_text("{not json", encoding="utf-8")), "readable")
step("unknown folders", "write", lambda r: [(r / EV.RESULTS / n).mkdir() for n in ("E-99", "e-07x", "E-100")], "E-99: result folder")
step("check with problems", "check", None, '"outcome": "failed"')
for f in fails:
    print(f"FAIL {f}")
print(f"r7_results steps {steps}, failures {len(fails)}")
sys.exit(1 if fails else 0)
