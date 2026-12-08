"""research.r7_equiv_e39 (MG-942): `mg_evidence entry analyze --entry E39` against the old analysis (the oracle export
of scripts/experiments/e39 at the pre-migration revision, MG_R7_ORACLE; E32's oracle for chore C35, MG_R7_ORACLE_E32).

S: the planted roots of the old test (tests/r6/e39/test_e39.py: controls, a claim-reason registry, planted source
results and raw tables with no-raw-table, hash-mismatch, not-listed, frozen not_estimable, skipped-dimension, frozen
zero, sign-zero, substitute-test and not-representable cases, the family table), the swapped controls (void), the
nothing-analysable root, the C35 declared and undeclared E32 manifests and a seed-median C29 table. Each runs through the
oracle in process and through the new analysis on a run folder; result.json (minus the test `overrides`), frozen-beside
.json and every curve (.json, .svg) must be byte-identical. Also: describe (constants, deviations, only RESAMPLES
overridable), refusals, the empty O10 call log, condition 5 (a raising control gives the same Python type), the source
scan, a planted differing case, and the runner dry run of the step list against the oracle's. No estimate on these
S inputs is reported anywhere. Offline only, never registered, never the holdout.
"""
import copy
import hashlib
import importlib.util
import json
import os
import shutil
import subprocess
import sys
import tempfile
import types
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[0] / "runner"))
import entry_plant as EP  # noqa: E402
from tmpclean import cleanup_temp  # noqa: E402

NEW = EP.REPO / "scripts" / "experiments" / "e39" / "analysis.py"


def load(path, name):
    spec = importlib.util.spec_from_file_location(name, path)
    mod = importlib.util.module_from_spec(spec)
    sys.path.insert(0, str(Path(path).parent))
    spec.loader.exec_module(mod)
    return mod


OLDTEST = load(HERE / "test_e39.py", "e39_old_test")  # planted_root, plant_source, write, robust_raw


def tool(dev_bin, *args):
    r = subprocess.run([str(Path(dev_bin) / ("mg_evidence.exe" if os.name == "nt" else "mg_evidence")), *map(str, args), "--json"], capture_output=True,
                       timeout=1700)
    return r.returncode, (json.loads(r.stdout) if r.stdout.strip() else None)


def tree(folder):
    return {p.relative_to(folder).as_posix(): p.read_bytes() for p in sorted(folder.rglob("*")) if p.is_file()}


def new_run(dev_bin, root, out, resamples=None, mode="dry"):
    out.mkdir(parents=True, exist_ok=True)
    (out / "steps.json").write_text(json.dumps({"schema": "mg.entry.steps/1", "run_id": "r7-e39", "entry": "E39",
                                                "context": {}, "calls": []}), encoding="utf-8")
    extra = []
    if resamples is not None:
        (out.parent / "overrides.json").write_text(json.dumps({"RESAMPLES": resamples}), encoding="utf-8")
        extra = ["--test-overrides", out.parent / "overrides.json"]
    return tool(dev_bin, "entry", "analyze", "--entry", "E39", "--run", out, "--mode", mode, "--root", root, *extra)


def strip(res):
    r = copy.deepcopy(res)
    r.pop("overrides", None)
    return json.dumps(r, indent=2, sort_keys=True)  # the runner's result.json form (allow_nan aside)


def compare(c, name, oracle, dev_bin, root, work, resamples=99):
    oracle.RESAMPLES = resamples
    old_out, new_out = work / f"{name}-old", work / f"{name}-new"
    ro = oracle.analyze(types.SimpleNamespace(root=root, out_dir=old_out))
    code, env = new_run(dev_bin, root, new_out, resamples)
    rn = (env or {}).get("result", {}).get("result")
    c.expect(code == 0 and rn is not None and strip(ro) == strip(rn),
             f"S {name}: result identical (exit {code}): {(env or {}).get('error')} "
             f"{[k for k in ro if rn is None or ro[k] != rn.get(k)]}")
    to, tn = tree(old_out), tree(new_out)
    tn.pop("steps.json", None)
    diff = sorted(k for k in set(to) | set(tn) if to.get(k) != tn.get(k))
    c.expect(not diff and to, f"S {name}: frozen-beside.json and every curve byte-identical ({len(to)} files): {diff[:5]}")
    written = (env or {}).get("result", {}).get("written", {})
    c.expect(set(written) == set(to) and all(written[k] == hashlib.sha256(to[k]).hexdigest() for k in written),
             f"S {name}: the envelope lists every written run file with its sha256")
    return rn


def s_cases(c, oracle, dev_bin, work):
    rn = compare(c, "planted", oracle, dev_bin, OLDTEST.planted_root(work / "planted"), work)
    c.expect(rn and rn["controls"]["robust"]["label"] == "robust" and rn["controls"]["fragile"]["label"] == "fragile",
             "pinned: the planted controls are labelled robust and fragile")
    nr = {r["entry"]: r["reason"] for r in (rn or {}).get("not_run", [])}
    c.expect(nr.get("E03") == "no raw table" and "differs from the source manifest" in nr.get("E04", "") and
             "not listed" in nr.get("E08", "") and set(r["entry"] for r in rn["not_covered"]) == {"E32", "E59"},
             "pinned: no raw table -> not_run, hash differs -> not_run, not representable -> not covered (mixed)")
    per = {r["entry"]: r for r in rn["primary"]["per"]}
    c.expect(per["E02"]["n"] == 216 and not per["E02"]["sampled"] and per["E05"]["n"] == 108,
             "pinned: 216 specifications unsampled; a skipped dimension leaves 108")
    c.expect(per["E63"]["share"] is None and isinstance(rn["secondary"]["E63"]["zero_differences"], int),
             "pinned: sign zero (5e-13) is not_estimable and still carries zero_differences (C20)")
    c.expect("p_raw" not in rn["primary"] and rn["family"] is None and rn["moves"] == [], "pinned: no p in result.json")
    compare(c, "swap", oracle, dev_bin, OLDTEST.planted_root(work / "swap", swap=True), work)
    empty = OLDTEST.planted_root(work / "empty")
    OLDTEST.write(empty / "scripts/experiments/multiplicity_registry.json",
                  {"families": {"C01-R1": {"kind": "confirmatory", "members": ["E03.primary"]}}})
    compare(c, "empty", oracle, dev_bin, empty, work)
    why = load(Path(os.environ["MG_R7_ORACLE_E32"]) / "scripts/experiments/e32/analysis.py", "e32_c35").RAW_TABLE_NOT_REPRESENTABLE
    for declared, name in ((why, "c35-declared"), (None, "c35-undeclared")):
        r35 = OLDTEST.planted_root(work / name)
        OLDTEST.plant_source(r35, "E32", outcome="null", declared=declared)
        compare(c, name, oracle, dev_bin, r35, work)
    # chore C29: a seed-median primary with 3 zero pairs under the preregistered median (old seed-mean count gave 1)
    med_root = OLDTEST.planted_root(work / "median")
    seeds = (20261203, 20261204, 20261205)
    med = [{"unit": u, "cluster": "k0", "seed": s, "status": "ok", "values": {"default": v}}
           for u, vals in (("z1", (0.0, 0.0, 3.0)), ("z2", (0.0, 3.0, 0.0)), ("z3", (2.0, 0.0, 0.0)),
                           ("m1", (-2.0, 1.0, 1.0)), ("p1", (1.0, 2.0, 3.0)), ("p2", (2.0, 2.5, 3.0)))
           for s, v in zip(seeds, vals)]
    raw = OLDTEST.robust_raw()
    OLDTEST.plant_source(med_root, "E50", dict(raw, rows=med, preregistered=dict(raw["preregistered"], aggregation="seed_median")))
    rm = compare(c, "c29-median", oracle, dev_bin, med_root, work)
    c.expect(rm and rm["secondary"]["E50"]["zero_differences"] == 3, "C29: the exact zero count (3) under the seed median")
    # the controls through the frozen 1,999 resamples (no override): byte-identical as well
    full = OLDTEST.planted_root(work / "full")
    OLDTEST.write(full / "scripts/experiments/multiplicity_registry.json", {"families": {}})
    compare(c, "controls-1999", oracle, dev_bin, full, work, resamples=1999)
    # planted differing case: one raw value changed in the new root only must be detected
    a, b = OLDTEST.planted_root(work / "diff-a"), OLDTEST.planted_root(work / "diff-b")
    ctl = json.loads((b / "tests/r6/e39/controls/robust.json").read_text(encoding="utf-8"))
    ctl["raw"]["rows"][0]["values"]["default"] = -50.0
    (b / "tests/r6/e39/controls/robust.json").write_text(json.dumps(ctl), encoding="utf-8")
    oracle.RESAMPLES = 99
    ro = oracle.analyze(types.SimpleNamespace(root=a, out_dir=work / "diff-old"))
    code, env = new_run(dev_bin, b, work / "diff-new", 99)
    c.expect(code == 0 and strip(ro) != strip(env["result"]["result"]), "planted differing case is detected")
    # condition 5: a control without a frozen estimate raises TypeError in the oracle; the new analysis names the type
    bad = OLDTEST.planted_root(work / "raise")
    ctl = json.loads((bad / "tests/r6/e39/controls/robust.json").read_text(encoding="utf-8"))
    ctl["frozen_estimate"] = None
    (bad / "tests/r6/e39/controls/robust.json").write_text(json.dumps(ctl), encoding="utf-8")
    try:
        oracle.analyze(types.SimpleNamespace(root=bad, out_dir=work / "raise-old"))
        old_type = None
    except Exception as e:  # the old runner records not_run "analysis_error: <type>"
        old_type = type(e).__name__
    code, env = new_run(dev_bin, bad, work / "raise-new", 99)
    c.expect(code == 1 and env["error"]["code"] == "entry.analysis_error" and
             env["error"]["message"].split(":")[0] == old_type, f"condition 5: same exception type {old_type} {env and env.get('error')}")


def describe_cases(c, oracle, dev_bin, work):
    code, e = tool(dev_bin, "entry", "describe", "--entry", "E39")
    k = {n: v["value"] for n, v in e["result"]["constants"].items()}
    for name in ("CONTROLS", "RESULTS", "REGISTRY", "VALIDATED", "FAMILY_TABLE", "LEVELS", "ZERO_SIGN",
                 "NOT_REPRESENTABLE_PENDING", "SUBSTITUTE_TEST", "ZEROS_NOTE", "M2_NOTE"):
        c.expect(k.get(name) == getattr(oracle, name), f"describe: {name} equals the old constant")
    c.expect(k["RESAMPLES"] == 1999 and k["FAMILY"] == oracle.FAMILY.pattern, "describe: RESAMPLES 1999 and FAMILY")
    c.expect(e["result"]["deviations"] == oracle.DEVIATIONS, "describe: deviations D1-D5 equal the old text")
    over = {n for n, v in e["result"]["constants"].items() if v["overridable"]}
    c.expect(over == {"RESAMPLES"}, f"describe: only RESAMPLES overridable {over}")
    root = OLDTEST.planted_root(work / "refuse")
    code, env = new_run(dev_bin, root, work / "refuse-out", 99, mode="registered")
    c.expect(code == 7 and env["error"]["code"] == "entry.refused.overrides_registered", "registered mode refuses overrides")
    code, env = tool(dev_bin, "entry", "analyze", "--entry", "E39", "--run", work / "refuse-out", "--mode", "dry")
    c.expect(code == 2 and env["error"]["code"] == "entry.usage.root_required", "--root is required for E39")
    (work / "refuse-out" / "overrides.json").write_text(json.dumps({"LEVELS": {}}), encoding="utf-8")
    code, env = tool(dev_bin, "entry", "analyze", "--entry", "E39", "--run", work / "refuse-out", "--mode", "dry",
                     "--root", root, "--test-overrides", work / "refuse-out" / "overrides.json")
    c.expect(code == 5 and env["error"]["code"] == "entry.validation.override_fixed", "a fixed constant is not overridable")
    c.expect(not (work / "refuse-out" / "recorded").exists(), "O10: E39 makes no studio call (empty call log)")


def runner_case(c, oracle_path, dev_bin):
    """The step list through the repository's runner (dry run with the slot's binaries) and the oracle's dry run."""
    files = {"tests/r6/e39/controls/robust.json": None, "tests/r6/e39/controls/fragile.json": None,
             "scripts/experiments/validated_methods.json": None}
    out = {}
    for side, extra in (("old", {"scripts/experiments/e39/analysis.py": oracle_path.read_bytes()}), ("new", {})):
        with EP.EntryRoot("E39", dict(files, **extra)) as p:
            r, res = p.run(dev_bin=dev_bin if side == "new" else None)
            dev = (p.out / "deviations.md").read_bytes() if (p.out / "deviations.md").is_file() else b""
            curves = tree(p.out / "curves") if (p.out / "curves").is_dir() else {}
            out[side] = (res, dev, curves, r)
    (ro, do, co, _), (rn, dn, cn, r) = out["old"], out["new"]
    c.expect(rn is not None and strip(ro) == strip(rn), f"runner: result.json identical {r.stderr[-600:]}")
    def notes(b):  # the method notes (the report part names the analysis file sha and the binaries, which differ)
        return [ln for ln in b.decode("utf-8").splitlines() if ln.startswith("- E39 D")]
    c.expect(notes(do) == notes(dn) and len(notes(do)) == 5, f"runner: deviations D1-D5 identical {notes(dn)[:1]}")
    c.expect(co == cn and co, "runner: control curves identical")


def source_problems(text):
    lines = text.count("\n")
    banned = ("import stats", "import hashlib", "import math", "import re\n", "def declaration", "def summarise",
              "def zero_differences", "def source", "def primaries", "specification_curve", "curve_svg")
    return ([] if 50 <= lines <= 120 else [f"{lines} lines"]) + [b for b in banned if b in text]


def main(argv=None) -> int:
    if EP.oracle_python_not_run("r7_equiv_e39"):  # chore C48-2 rule: the stats.py oracle is pinned to 3.12
        return 0
    a = EP.args(argv)
    c = EP.Checks("r7_equiv_e39")
    oracle_path = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e39" / "analysis.py"
    oracle = load(oracle_path, "e39_oracle")
    text = NEW.read_text(encoding="utf-8")
    c.expect(source_problems(text) == [], f"step list 50-120 lines, no statistics or curve code: {source_problems(text)}")
    c.expect(source_problems(text + "\ndef summarise(x):\n    pass\n") == ["def summarise"], "source scan catches a planted function")
    work = Path(tempfile.mkdtemp(prefix="r7-e39-"))
    try:
        describe_cases(c, oracle, a.dev_bin, work)
        s_cases(c, oracle, a.dev_bin, work)
        runner_case(c, oracle_path, a.dev_bin)
    finally:
        cleanup_temp(work)
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
