"""MG-721 (R6-127) statistics library validation.

  python -I tests/r6/stats/test_validation.py --part reference|simulation [--evidence FILE]

reference (governance.r6_stats_reference_values): every VALIDATED_METHODS id passes its reference file
(tests/r6/stats/reference/<id>.json) within tolerance; the reference files are what stats_reference.py writes, and
that script imports nothing from scripts/experiments; a planted wrong reference value is caught and marks the id
failed; scripts/experiments/validated_methods.json (written by `studio stats validate`, MG-905) agrees per id with a
fresh stats.py `validate` and its ids equal VALIDATED_METHODS;
the MG-705 power references and the MG-714 specification-curve labels are re-checked by their own tests.

simulation (governance.r6_stats_cluster_bootstrap_sim): the committed coverage record
(tests/r6/stats/cluster_bootstrap_coverage.json) has the registered design; the first 20 replications of every cell
and of the case-level Wilson D4 cell re-run to the recorded hits; coverage, Monte Carlo SE, the smallest validated
cluster count and the Wilson flag follow from the recorded hits; validated_methods.json carries that count. Offline.
"""
import ast
import copy
import json
import math
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path.insert(0, str(ROOT / "scripts" / "experiments"))  # python -I leaves the script directory off sys.path
import stats as S  # noqa: E402

REF_DIR = HERE / "reference"
RECORD = HERE / "cluster_bootstrap_coverage.json"
METHODS = ROOT / "scripts" / "experiments" / "validated_methods.json"
SAMPLE = 20
failures, notes, not_run = [], {}, []


def check(ok, what):
    if not ok:
        failures.append(what)
        print("FAIL", what)


def load(p):
    return json.loads(Path(p).read_text(encoding="utf-8"))


def run(script, *args, timeout=600):
    r = subprocess.run([sys.executable, "-I", str(script), *args], capture_output=True, text=True, timeout=timeout,
                       cwd=str(ROOT))
    return r.returncode, r.stdout + r.stderr


def part_reference():
    for mid in S.VALIDATED_METHODS:
        path = REF_DIR / f"{mid}.json"
        if not path.is_file():
            check(False, f"{mid}: no reference file")
            continue
        doc = load(path)
        bad = S.check_reference(doc)
        check(not bad, f"{mid}: {bad[:3]}")
        check(doc["id"] == mid and doc["tolerance"] in S.TOLERANCE, f"{mid}: id or tolerance class wrong")
        print(f"{mid}: {len(doc['cases'])} cases, {'pass' if not bad else 'FAIL'}")
    check(sorted(p.stem for p in REF_DIR.glob("*.json")) == sorted(S.VALIDATED_METHODS),
          "reference files are not exactly one per VALIDATED_METHODS id")
    # the reference script is independent of the package and reproduces the committed files
    tree = ast.parse((HERE / "stats_reference.py").read_text(encoding="utf-8"))
    imported = {a.name.split(".")[0] for n in ast.walk(tree) if isinstance(n, ast.Import) for a in n.names}
    imported |= {(n.module or "").split(".")[0] for n in ast.walk(tree) if isinstance(n, ast.ImportFrom)}
    package = {p.stem for p in (ROOT / "scripts" / "experiments").glob("*.py")}
    check(not imported & package, f"stats_reference.py imports from scripts/experiments: {sorted(imported & package)}")
    code, out = run(HERE / "stats_reference.py", "--check")
    check(code == 0, f"reference files differ from a fresh stats_reference.py run: {out[-400:]}")
    # a planted wrong reference value is caught and the id is written failed
    with tempfile.TemporaryDirectory(prefix="mg721-") as tmp:
        for mid in S.VALIDATED_METHODS:
            (Path(tmp) / f"{mid}.json").write_bytes((REF_DIR / f"{mid}.json").read_bytes())
        planted = load(REF_DIR / "fisher_exact.json")
        planted["cases"][0]["expect"]["p_two_sided"] += 1e-4
        check(bool(S.check_reference(copy.deepcopy(planted))), "planted wrong fisher_exact value not caught")
        (Path(tmp) / "fisher_exact.json").write_text(json.dumps(planted), encoding="utf-8")
        doc = S.validated_methods(tmp, load(RECORD) if RECORD.is_file() else None)
        check(doc["methods"]["fisher_exact"]["status"] == "failed", "planted wrong value did not mark fisher_exact failed")
        notes["planted_failure"] = doc["methods"]["fisher_exact"]["failures"][:1]
    # the generated methods file
    fresh = S.validated_methods(REF_DIR, load(RECORD) if RECORD.is_file() else None)
    # MG-905: the file is written by `studio stats validate` (C++ functions; governance.r7_stats_binding checks its
    # bytes); the stats.py oracle must agree with it per id on status, cases, failures, reference and min_clusters.
    written = load(METHODS) if METHODS.is_file() else {"methods": {}}
    for mid, row in fresh["methods"].items():
        got = written["methods"].get(mid, {})
        for key in ("status", "cases", "failures", "reference", "min_clusters"):
            check(got.get(key) == row.get(key), f"validated_methods.json {mid}.{key} = {got.get(key)!r}, "
                                                f"stats.py oracle {row.get(key)!r}")
        check(got.get("oracle") == row["function"], f"validated_methods.json {mid}.oracle is not {row['function']}")
    check(set(fresh["methods"]) == set(S.VALIDATED_METHODS), "methods file ids differ from VALIDATED_METHODS")
    check(all(r["status"] == "validated" for r in fresh["methods"].values()),
          f"not validated: {[m for m, r in fresh['methods'].items() if r['status'] != 'validated']}")
    notes["status"] = {m: r["status"] for m, r in fresh["methods"].items()}
    # the predecessor checks re-run as part of validation (MG-705 power, MG-714 specification-curve labels)
    with tempfile.TemporaryDirectory(prefix="mg721-") as tmp:
        for name, script in (("r6_stats_power", "test_power.py"), ("r6_multiverse", "test_multiverse.py")):
            code, out = run(HERE / script, "--evidence", str(Path(tmp) / f"{name}.json"), timeout=850)
            if code == 0 and f"{name}: Not Run" in out:  # chore C48-2: off the pins' CPython; this test is then Not Run
                not_run.append(f"{script}: " + out[out.index(f"{name}: Not Run"):].splitlines()[0])
                notes[name] = "not run"
                print(f"{script}: not run")
                continue
            ok = code == 0 and f"{name}: OK" in out
            check(ok, f"{script} failed: {out[-400:]}")
            notes[name] = "pass" if ok else "fail"
            print(f"{script}: {'pass' if ok else 'FAIL'}")


def part_simulation():
    rec = load(RECORD)
    design = (rec["seed"], rec["replications"], rec["resamples"], rec["cluster_size"], rec["threshold"])
    check(design == (S.SIM_SEED, S.SIM_REPS, S.SIM_RESAMPLES, S.SIM_CLUSTER_SIZE, S.COVERAGE_TARGET),
          f"record design {design} is not the registered one")
    check(rec["workers"] <= 4, "more than 4 worker processes")
    cells = {(c["statistic"], c["icc"], c["k"]): c for c in rec["cells"]}
    check(sorted(cells) == sorted((c["statistic"], c["icc"], c["k"]) for c in S.sim_cells()),
          "record cells differ from the registered 2 x 2 x 4 design")
    d4 = next(c for c in S.sim_cells() if (c["statistic"], c["k"], c["icc"]) == ("proportion", 8, 0.3))
    for cell in S.sim_cells():
        c = cells[(cell["statistic"], cell["icc"], cell["k"])]
        check(len(c["hits"]) == rec["replications"] and set(c["hits"]) <= {"0", "1"}, f"cell {cell}: hit string")
        rerun = [S.sim_replication(cell, r) for r in range(SAMPLE)]
        got = "".join("1" if h else "0" for h, _ in rerun)
        check(got == c["hits"][:SAMPLE], f"cell {cell}: re-run hits {got} != recorded {c['hits'][:SAMPLE]}")
        if cell["cell"] == d4["cell"]:
            wgot = "".join("1" if w else "0" for _, w in rerun)
            check(wgot == rec["wilson_d4"]["hits"][:SAMPLE], f"Wilson D4 re-run hits {wgot} differ")
        cov, se = S.coverage(c["hits"])
        check(abs(cov - c["coverage"]) < 1e-12 and abs(se - math.sqrt(cov * (1 - cov) / len(c["hits"]))) < 1e-12
              and abs(se - c["mc_se"]) < 1e-12, f"cell {cell}: coverage or MC SE does not follow from the hits")
        print(f"{cell['statistic']:10s} icc {cell['icc']} k {cell['k']:2d}: coverage {cov:.3f} (MC SE {se:.4f})")
    k = S.min_validated_clusters(rec["cells"])
    check(k == rec["min_clusters"], f"min_clusters {rec['min_clusters']} != recomputed {k}")
    w = rec["wilson_d4"]
    wc, _ = S.coverage(w["hits"])
    check(abs(wc - w["coverage"]) < 1e-12, "Wilson D4 coverage does not follow from its hits")
    check(w["flag"] == ("miscalibrated" if wc < S.COVERAGE_TARGET else "calibrated"), "Wilson D4 flag wrong")
    check(w["flag"] == "miscalibrated", f"case-level Wilson on the D4 shape not flagged (coverage {wc:.3f})")
    print(f"min_clusters: {k}; case-level Wilson D4 coverage {wc:.3f}: {w['flag']}")
    methods = load(METHODS)
    check(methods["methods"]["cluster_bootstrap_ci"].get("min_clusters") == k,
          "validated_methods.json min_clusters differs from the record")
    notes.update(min_clusters=k, wilson_d4={"coverage": wc, "flag": w["flag"]},
                 cells=[{k2: c[k2] for k2 in ("statistic", "icc", "k", "coverage", "mc_se")} for c in rec["cells"]])


def main(argv):
    part = argv[argv.index("--part") + 1] if "--part" in argv else "reference"
    evidence = Path(argv[argv.index("--evidence") + 1]) if "--evidence" in argv else None
    name = {"reference": "r6_stats_reference_values", "simulation": "r6_stats_cluster_bootstrap_sim"}[part]
    if part == "reference":  # chore C48-2: the reference files and stats.py are pinned to the pins' CPython (crt.json)
        sys.path.insert(0, str(HERE / "r7"))
        import make_pins  # noqa: E402  (imports only stats.py)
        reason = make_pins.oracle_not_run()
        if reason and reason.startswith("oracle CPython"):
            print(f"{name}: Not Run ({reason})")
            return 0
    (part_reference if part == "reference" else part_simulation)()
    if evidence:
        evidence.parent.mkdir(parents=True, exist_ok=True)
        evidence.write_bytes((json.dumps({"test": name, "failures": failures, "notes": notes}, indent=2,
                                         sort_keys=True) + "\n").encode("utf-8"))
    if not failures and not_run:  # a part that did not run is never reported as passed (chore C48-2)
        print(f"{name}: Not Run ({'; '.join(not_run)})")
        return 0
    print(f"{name}: {'OK' if not failures else 'FAILED (' + str(len(failures)) + ')'}")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
