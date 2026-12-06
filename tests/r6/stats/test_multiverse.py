"""governance.r6_multiverse (MG-714, R6-125): the specification-curve engine in scripts/experiments/stats.py.

  python -I tests/r6/stats/test_multiverse.py [--evidence FILE]

Checks, on the planted tables of multiverse_reference.json (labels from construction): the robust table is labelled
robust, the fragile one (effect under one unknown-value policy only) fragile and never robust, the mixed one mixed;
a reference dimension is recorded per specification; the frozen result.json is byte-identical afterwards and only
multiverse-<primary>.json/.svg appear, inside the results folder; outputs hold no absolute path and are byte-identical
across two runs; above 512 specifications exactly 512 are analysed, the preregistered one included; every refusal
exits 2 and writes nothing; no socket and no subprocess during the runs. Sign test, permutation test and Pratt ranks
against hand computations; MG-822 (E39 D1): the first_seed aggregation and the cluster_percentile interval against hand
computations and the validated cluster bootstrap. Offline.
"""
import contextlib
import hashlib
import io
import json
import math
import socket
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path.insert(0, str(ROOT / "scripts" / "experiments"))  # python -I leaves the script directory off sys.path
import stats as S  # noqa: E402

REF = json.loads((HERE / "multiverse_reference.json").read_text(encoding="utf-8"))
failures, notes = [], {}


def check(ok, what):
    if not ok:
        failures.append(what)
        print("FAIL", what)


def tree(folder):
    """{relative path: sha256} of every file under folder."""
    return {p.relative_to(folder).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest()
            for p in sorted(folder.rglob("*")) if p.is_file()}


def offline(*_a, **_k):
    raise AssertionError("network or subprocess use during a multiverse run")


def run(argv):
    """The command in-process with sockets and subprocesses replaced by a failing function; (exit code, stderr)."""
    saved = (socket.socket, socket.create_connection, subprocess.Popen)
    socket.socket = socket.create_connection = subprocess.Popen = offline
    err, out = io.StringIO(), io.StringIO()
    try:
        with contextlib.redirect_stderr(err), contextlib.redirect_stdout(out):
            code = S.main(["multiverse"] + argv)
    except SystemExit as e:  # argparse usage errors
        code = e.code
    finally:
        socket.socket, socket.create_connection, subprocess.Popen = saved
    return code, err.getvalue()


def plant(base, name, case, result=True, **override):
    """A results folder with raw.json, result.json (frozen primary) and a declaration file beside the folder."""
    folder = base / name
    folder.mkdir()
    raw = (json.dumps(case["raw"], indent=1) + "\n").encode("utf-8")
    (folder / "raw.json").write_bytes(raw)
    if result:
        (folder / "result.json").write_bytes(json.dumps({"schema": "midigenesis.r6.result.v1", "outcome": "support",
                                                         "primary": {"estimate": case["frozen_estimate"]}},
                                                        indent=2).encode("utf-8"))
    decl = dict(case["declaration"], raw_sha256=hashlib.sha256(raw).hexdigest())
    decl.update(override)
    if not result:
        decl["frozen_estimate"] = case["frozen_estimate"]
    dpath = base / f"{name}-declaration.json"
    dpath.write_text(json.dumps(decl, indent=1), encoding="utf-8")
    return folder, dpath


# ---------------------------------------------------------------- tests added to the package (hand computations)

def check_tests():
    st = S.sign_test([1, 2, -1, 0, 3])  # 3 positive of 4: P(X >= 3) = 5/16, two-sided 10/16
    check(st["n"] == 4 and abs(st["p_two_sided"] - 10 / 16) < 1e-12, f"sign_test drop {st}")
    sp = S.sign_test([1, 2, -1, 0, 0, 0, 3], "pratt")  # 3 zeros: 1 each way, the odd one to the smaller side -> 4 v 3
    check(sp["positive"] == 4 and sp["negative"] == 3 and abs(sp["p_two_sided"] - 1.0) < 1e-12, f"sign_test pratt {sp}")
    pt = S.permutation_test([1, 2, 3, -1])  # |sum| >= 5 in 6 of 16 sign arrangements of (1, 2, 3, 1)
    check(abs(pt["p_two_sided"] - 6 / 16) < 1e-12 and pt["exact"], f"permutation_test exact {pt}")
    big = S.permutation_test([1.0] * 20, seed=7, flips=999)  # every flip away from all-positive has a smaller |sum|
    check(not big["exact"] and abs(big["p_two_sided"] - 1 / 1000) < 1e-12, f"permutation_test sampled {big}")
    w = S.wilcoxon_signed_rank([1, 0, 2, -3, 0, 4], "pratt")  # ranks of |d| with zeros: 0,0 -> 1.5; 1..4 -> 3..6
    check(w["w_plus"] == 13.0 and w["w_minus"] == 5.0 and w["zeros"] == 2, f"pratt ranks {w}")
    # exact null of the signed sum of ranks {3,4,5,6}: P(W+ >= 13) = #{subsets with sum >= 13} / 16 = 4/16
    check(abs(w["p_greater"] - 4 / 16) < 1e-12, f"pratt exact p {w}")
    d = S.wilcoxon_signed_rank([1, 0, 2, -3, 0, 4])
    check(d["w_plus"] == 7.0 and d["zeros"] == 2, f"default zero method unchanged {d}")
    check([S.robustness_label(x) for x in (0.9, 0.8999, 0.5, 0.4999)] == ["robust", "mixed", "mixed", "fragile"],
          "label thresholds")


# ---------------------------------------------------------------- planted tables

def check_labels(base):
    for name in ("robust", "fragile", "mixed", "reference"):
        case = REF["cases"][name]
        folder, dpath = plant(base, name, case)
        before = tree(base)
        code, err = run([str(folder), "--declaration", str(dpath)])
        check(code == 0, f"{name}: exit {code} {err}")
        if code != 0:
            continue
        after = tree(base)
        new = sorted(set(after) - set(before))
        changed = sorted(k for k in before if after.get(k) != before[k])
        check(new == [f"{name}/multiverse-P1.json", f"{name}/multiverse-P1.svg"] and not changed,
              f"{name}: wrote {new}, changed {changed}")
        curve = json.loads((folder / "multiverse-P1.json").read_text(encoding="utf-8"))
        s = curve["summary"]
        notes[name] = {"label": s["label"], "same_sign_share": s["same_sign_share"], "n": s["n"],
                       "most_influential_dimension": s["most_influential_dimension"]}
        check(s["label"] == case["expected_label"], f"{name}: label {s['label']} != {case['expected_label']}")
        check(abs(s["same_sign_share"] - case["expected_same_sign_share"]) < 1e-12, f"{name}: share {s}")
        check(s["n"] == case["expected_n"] and not curve["sampled"], f"{name}: n {s['n']}")
        check(curve["frozen_estimate"] == case["frozen_estimate"] and curve["frozen_source"] == "result.json",
              f"{name}: frozen primary not read from result.json")
        check(sum(x["preregistered"] for x in curve["specifications"]) == 1, f"{name}: one preregistered spec")
        check(not any(k.startswith("p") and k != "primary" for k in curve) and "joint" not in json.dumps(s)
              and "frozen primary stays the reported result" in curve["note"], f"{name}: joint test or p field")
        text = (folder / "multiverse-P1.json").read_text(encoding="utf-8") + \
            (folder / "multiverse-P1.svg").read_text(encoding="utf-8")
        check(str(base) not in text and str(ROOT) not in text and ":\\\\" not in text, f"{name}: absolute path")
        check((folder / "multiverse-P1.svg").read_text(encoding="utf-8").startswith("<svg "), f"{name}: svg")
        if name == "fragile":
            check(s["label"] != "robust", "fragile labelled robust")
            check(s["most_influential_dimension"] == "unknown", f"fragile: moving dimension {s}")
        if name == "reference":
            refs = sorted({x["options"]["reference"] for x in curve["specifications"]})
            check(refs == ["ref_a", "ref_b"], f"reference recorded per specification {refs}")
        # determinism: a second run gives the same bytes
        first = tree(folder)
        code2, _ = run([str(folder), "--declaration", str(dpath)])
        check(code2 == 0 and tree(folder) == first, f"{name}: second run differs")
    # a planted fragile result must not come out robust when its frozen estimate sits in the declaration
    folder, dpath = plant(base, "fragile-nores", REF["cases"]["fragile"], result=False)
    code, err = run([str(folder), "--declaration", str(dpath), "--out", "curves"])
    curve = json.loads((folder / "curves" / "multiverse-P1.json").read_text(encoding="utf-8")) if code == 0 else {}
    check(code == 0 and curve.get("summary", {}).get("label") == "fragile" and curve.get("frozen_source") == "declaration",
          f"fragile from declaration: {code} {err}")


def check_sampling(base):
    case = REF["cases"]["large"]
    folder, dpath = plant(base, "large", case)
    code, err = run([str(folder), "--declaration", str(dpath)])
    check(code == 0, f"large: exit {code} {err}")
    if code:
        return
    a = (folder / "multiverse-P1.json").read_bytes()
    curve = json.loads(a)
    specs = curve["specifications"]
    check(curve["sampled"] and curve["n_full"] == case["expected_n_full"] and len(specs) == case["expected_n"],
          f"large: n_full {curve['n_full']} n {len(specs)}")
    check(sum(x["preregistered"] for x in specs) == 1, "large: preregistered specification kept")
    keys = {json.dumps(x["options"], sort_keys=True) for x in specs}
    check(len(keys) == len(specs), "large: specifications repeated")
    by_unknown = {}
    for x in specs:
        by_unknown[x["options"]["reference"]] = by_unknown.get(x["options"]["reference"], 0) + 1
    notes["large"] = {"n_full": curve["n_full"], "n": len(specs), "strata": by_unknown}
    code2, _ = run([str(folder), "--declaration", str(dpath)])
    check(code2 == 0 and (folder / "multiverse-P1.json").read_bytes() == a, "large: second run differs")
    # direct: at most 512 keeps the full factorial
    dims = {"a": (["x", "y"], "x"), "b": (["u", "v", "w"], "u")}
    full = S.enumerate_specifications(dims)
    kept, sampled = S.sample_specifications(full, dims)
    check(kept == full and not sampled and len(full) == 6, "small factorial kept whole")
    dims = {"a": ([str(i) for i in range(30)], "29"), "b": ([str(i) for i in range(20)], "19")}
    kept, sampled = S.sample_specifications(S.enumerate_specifications(dims), dims)
    strata = {}
    for k in kept:
        strata[k["a"]] = strata.get(k["a"], 0) + 1
    check(sampled and len(kept) == 512 and {"a": "29", "b": "19"} in kept
          and sorted(set(strata.values())) == [17, 18], f"600-spec stratified sample {sorted(set(strata.values()))}")


def check_refusals(base):
    case = REF["cases"]["robust"]
    cases = {
        "unknown_dimension": dict(dimensions=case["declaration"]["dimensions"] + [
            {"name": "outliers", "options": ["keep"], "preregistered": "keep"}]),
        "unknown_option": dict(dimensions=[{"name": "test", "options": ["wilcoxon", "t_test"],
                                            "preregistered": "wilcoxon"}]),
        "no_preregistered": dict(dimensions=[{"name": "test", "options": ["wilcoxon", "sign"]}]),
        "hash_mismatch": dict(raw_sha256="0" * 64),
        "missing_raw": dict(raw="absent.json"),
        "frozen_conflict": dict(frozen_estimate=-1.0),
    }
    for name, override in cases.items():
        folder, dpath = plant(base, f"refuse-{name}", case, **override)
        before = tree(base)
        code, err = run([str(folder), "--declaration", str(dpath)])
        check(code == 2 and err.startswith("error:") and tree(base) == before, f"refusal {name}: exit {code} {err}")
    folder, dpath = plant(base, "refuse-outside", case)
    before = tree(base)
    for out in ("..", "../elsewhere", str(base / "elsewhere")):
        code, err = run([str(folder), "--declaration", str(dpath), "--out", out])
        check(code == 2 and tree(base) == before and not (base / "elsewhere").exists(),
              f"refusal output {out}: exit {code} {err}")


# ---------------------------------------------------------------- MG-822 (E39 deviation D1): two dimension levels

def check_d1():
    """first_seed and cluster_percentile against hand computations and the validated cluster bootstrap."""
    base = {"aggregation": "first_seed", "zeros": "drop", "exclusions": "as_registered", "unknown": "exclude",
            "test": "sign", "interval": "percentile", "reference": "v"}
    rows = [{"unit": "a", "seed": 3, "status": "ok", "values": {"v": 5.0}},
            {"unit": "a", "seed": 1, "status": "technical_failure", "values": {"v": None}},
            {"unit": "a", "seed": 2, "status": "ok", "values": {"v": 9.0}},
            {"unit": "b", "seed": 2, "status": "ok", "values": {"v": None}},
            {"unit": "b", "seed": 4, "status": "ok", "values": {"v": -1.0}},
            {"unit": "c", "status": "ok", "values": {"v": 4.0}},
            {"unit": "c", "status": "ok", "values": {"v": 6.0}}]
    decl = {"failure_value": -7.0}
    # as registered, unknown excluded: a -> seed 2 (9; the failed seed 1 is dropped), b -> seed 4 (-1), c -> the first
    # row of two without a seed (4); the sign test's estimate is the median of (9, -1, 4) = 4
    r = S.analyse_specification(rows, base, decl, resamples=9)
    check(r["n_units"] == 3 and r["estimate"] == 4.0, f"first_seed as registered {r}")
    # failures as failures: a -> seed 1 counts the failure value -7; pessimistic unknown: b -> seed 2 counts -7
    r = S.analyse_specification(rows, dict(base, exclusions="failures_as_failures", unknown="pessimistic"), decl, 9)
    check(r["estimate"] == -7.0, f"first_seed failures as failures {r}")  # median of (-7, -7, 4)
    r = S.analyse_specification(rows, dict(base, aggregation="seed_mean"), decl, 9)
    check(r["estimate"] == 5.0, f"seed_mean unchanged {r}")  # median of (7, -1, 5)
    # cluster_percentile: clusters from the rows; units alone when no cluster is given
    vals = [1.0, 2.0, 2.5, 3.0, 4.0, 4.5, 6.0, 7.0]
    single = [{"unit": f"u{i}", "seed": 1, "status": "ok", "values": {"v": v}} for i, v in enumerate(vals)]
    opts = dict(base, aggregation="seed_mean", test="permutation", interval="cluster_percentile")
    got = S.analyse_specification(single, opts, {}, resamples=199)
    want = S.cluster_bootstrap_ci([[v] for v in vals], S.mean, 199, S.BOOTSTRAP_SEED)["interval"]
    check(got["interval"] == [want[0], want[1]] and got["n_clusters"] == 8, f"cluster_percentile per unit {got}")
    paired = [dict(r, cluster=f"k{i // 2}") for i, r in enumerate(single)]
    got = S.analyse_specification(paired, opts, {}, resamples=199)
    want = S.cluster_bootstrap_ci([vals[k:k + 2] for k in range(0, 8, 2)], S.mean, 199, S.BOOTSTRAP_SEED)["interval"]
    check(got["interval"] == [want[0], want[1]] and got["n_clusters"] == 4, f"cluster_percentile clusters {got}")
    flat = [dict(r, cluster="k", values={"v": 2.0}) for r in single]  # one value everywhere: interval [2, 2]
    got = S.analyse_specification(flat, opts, {}, resamples=199)
    check(got["interval"] == [2.0, 2.0], f"cluster_percentile constant {got}")
    got = S.analyse_specification(paired, opts, {"min_clusters": 12}, resamples=199)
    pct = S.analyse_specification(paired, dict(opts, interval="percentile"), {}, resamples=199)
    check(got["interval"] == [None, None] and "fewer than the validated 12" in got.get("interval_reason", "")
          and got["estimate"] == pct["estimate"] and got["p_raw"] == pct["p_raw"], f"min_clusters {got}")
    decl = {"schema": "mg.multiverse.declaration/1", "entry": "E39", "primary": "P",
            "dimensions": [{"name": "aggregation", "options": ["seed_mean", "first_seed"], "preregistered": "seed_mean"},
                           {"name": "interval", "options": ["percentile", "cluster_percentile"],
                            "preregistered": "percentile"}], "min_clusters": 0}
    check(S.validate_multiverse(dict(decl, min_clusters=12), single) == [], "D1 levels accepted")
    check(any("min_clusters" in x for x in S.validate_multiverse(decl, single)), "min_clusters 0 refused")
    notes["d1"] = {"first_seed": "hand", "cluster_percentile": "matches cluster_bootstrap_ci"}


def main(argv):
    evidence = None
    if "--evidence" in argv:
        evidence = Path(argv[argv.index("--evidence") + 1])
    check_tests()
    check_d1()
    with tempfile.TemporaryDirectory() as tmp:
        base = Path(tmp)
        check_labels(base)
        check_sampling(base)
        check_refusals(base)
    if evidence:
        evidence.parent.mkdir(parents=True, exist_ok=True)
        evidence.write_text(json.dumps({"test": "governance.r6_multiverse", "failures": failures, "cases": notes},
                                       indent=2, sort_keys=True) + "\n", encoding="utf-8")
    if failures:
        print(f"r6_multiverse: FAILED ({len(failures)})")
        return 1
    print(f"r6_multiverse: OK (labels {', '.join(f'{k}={v['label']}' for k, v in notes.items() if 'label' in v)}; "
          f"sampled {notes.get('large', {}).get('n')} of {notes.get('large', {}).get('n_full')})")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
