"""research.r7_equiv_e52 (MG-937): the E52 step list plus `mg_evidence entry analyze --entry E52` against the old
analysis (the oracle export of scripts/experiments/e52 at the pre-migration revision, MG_R7_ORACLE).

P: every simulated-studio case of the old test (research.r6_e52: perfect, support at a lowered bar, shipped and
notes_only following the chord map, low accuracy, no `theory key`, a differing frozen group of the test split) runs
the oracle analysis and the step list on two runner contexts with the same simulated studio (tests/r6/runner/
entry_sim.py: the MG-909 recording of every call) and must give the same result, run files, exclusions, checks and
call log. Planted recorded failure paths (the five MG-909 refusals, a missing required key), describe census,
override refusals, result check and the source check. S/D: the bounded dry run of the old test (committed dev split,
two passages per class) through the repository's runner with the slot's binaries, old (oracle text with the old
line edits) vs new (test overrides), compared with `mg_evidence equiv compare` and byte for byte. Condition 9: the
keys the analysis reads, on real captures (tests/evidence/entries/e52/real). Never registered, never the holdout.
"""
import importlib.util
import json
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "runner"))
sys.path.insert(0, str(HERE))
import entry_plant as EP  # noqa: E402
import entry_sim as ES  # noqa: E402
import run_experiment as RX  # noqa: E402
import test_e52 as OLD  # noqa: E402  (the old test's simulated studio)

E52 = "scripts/experiments/e52/analysis.py"
DEV = "tests/r6/theory/fixtures/dev"
BOUND = {"SPLIT": "dev", "PRIMARY_BARS": 4, "RESAMPLES": 200, "FOLLOW_BAR": 0.20}


def load(path, name):
    spec = importlib.util.spec_from_file_location(name, path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def tool(dev_bin, *args):
    r = subprocess.run([str(Path(dev_bin) / ("mg_evidence.exe" if os.name == "nt" else "mg_evidence")), *map(str, args), "--json"], capture_output=True,
                       timeout=600)
    return r.returncode, (json.loads(r.stdout) if r.stdout.strip() else None)


def source_problems(text):
    """The step list is 50-120 lines and holds no analysis function."""
    lines = text.count("\n")
    banned = ("correct", "relation", "upper_tail", "mde_binomial", "kappa", "rate", "clean", "as_key", "product_key",
              "baseline", "scored_result", "passages")
    out = [] if 50 <= lines <= 120 else [f"{lines} lines"]
    out += [f"def {b}" for b in banned if f"def {b}(" in text]
    out += ["subprocess"] if "import subprocess" in text else []
    out += [] if '"theory_reference" / "theory_reference.py"' in text else ["finder not from theory_reference/"]  # FR-004
    return out


class Sides:
    """Two roots (old, new) with the committed dev split, reused by every simulated case (one out folder per case)."""

    def __init__(self, work):
        self.work = work
        for side in ("old", "new"):
            shutil.copytree(EP.REPO / DEV, work / side / DEV)

    def run(self, oracle, new, dev_bin, name, settings, sim_kw=None, prepare=None):
        ctxs, results = [], []
        for side in ("old", "new"):
            root = self.work / side
            sim = OLD.Sim(Path(tempfile.mkdtemp(dir=self.work)), **(sim_kw or {}))
            ctx = ES.SimCtx(root, "E52", sim.studio, dev_bin, overrides=settings if side == "new" else None,
                            out=root / f"out-{name}")
            if prepare:
                prepare(root)
            if side == "old":
                saved = {k: getattr(oracle, k) for k in settings}
                for k, v in settings.items():
                    setattr(oracle, k, v)
                try:
                    results.append(oracle.analyze(ctx))
                finally:
                    for k, v in saved.items():
                        setattr(oracle, k, v)
            else:
                results.append(new.analyze(ctx))
            ctxs.append(ctx)
        return ctxs, results


def p_cases(c, oracle, new, dev_bin, work):
    sides = Sides(work)
    last = None
    for name, settings, kw in (("perfect", BOUND, {}), ("support", dict(BOUND, BAR_P0=0.80), {}),
                               ("shipped_follows", BOUND, {"shipped_follows": True}),
                               ("notes_follows", BOUND, {"notes_follows": True}), ("miss", BOUND, {"miss": 12}),
                               ("no_theory_key", BOUND, {"commands": False}), ("as_kept", BOUND, {"refuse_as": False})):
        (co, cn), (ro, rn) = sides.run(oracle, new, dev_bin, name, settings, kw)
        diffs = ES.compare(co, cn, ro, rn)
        c.expect(not diffs and rn.get("overrides") == settings,
                 f"P {name}: old and new equal (outcome {ro.get('outcome')}): {diffs[:3]}")
        if name == "perfect":
            last = cn.out_dir
    fixture_mismatch(c, oracle, new, dev_bin, sides)
    return last


def fixture_mismatch(c, oracle, new, dev_bin, sides):
    """FR-002: two test-split items on a planted manifest with one changed group hash -> not_estimable on both."""
    V, plan = oracle.validity, oracle.validity.plan_split
    items = [(i, x) for i, x in enumerate(plan("test")) if x[0] == "key"][:2]
    files, groups = {}, {}
    for index, (kind, params) in items:
        out, group = V.make_item("test", index, kind, params, V.definitions_sha())
        files.update(out)
        groups.setdefault(group, []).extend(sorted(out))
    man = {"test": {"groups": {g: {"sha256": V.set_hash({p: V.sha256(files[p]) for p in ps})} for g, ps in groups.items()}}}
    man["test"]["groups"][sorted(groups)[0]]["sha256"] = "0" * 64

    def prepare(root):
        (root / V.FIXTURES / "manifest.json").write_text(json.dumps(man), encoding="utf-8")
    by_index = dict(items)
    V.plan_split = lambda split: [by_index.get(i, ("other", None)) for i in range(max(by_index) + 1)]
    try:
        (co, cn), (ro, rn) = sides.run(oracle, new, dev_bin, "mismatch", {"RESAMPLES": 200}, {}, prepare)
    finally:
        V.plan_split = plan
    diffs = ES.compare(co, cn, ro, rn)
    c.expect(not diffs and rn.get("coverage") == [{"unit": sorted(groups)[0], "status": "fixture_mismatch"}],
             f"P fixture mismatch (test split): equal not_estimable: {diffs[:3]} {rn.get('coverage')}")


def analyze_copy(dev_bin, src, work, name, mutate):
    d = work / name
    shutil.copytree(src, d)
    mutate(d)
    (work / "ov.json").write_text(json.dumps(BOUND), encoding="utf-8")
    return tool(dev_bin, "entry", "analyze", "--entry", "E52", "--run", d, "--mode", "dry", "--test-overrides", work / "ov.json")


def listing_rows(d):
    return RX.read_listing(d / RX.RECORDED_INDEX)


def write_listing(d, rows):
    (d / RX.RECORDED_INDEX).write_text("".join(json.dumps(x) + "\n" for x in rows), encoding="utf-8")


def key_call(d):
    return next(x for x in listing_rows(d) if x["argv"][2:4] == ["theory", "key"])


def failure_paths(c, dev_bin, run, work):
    first = key_call(run)
    unit_reason = lambda r: [(t["reason"], t["kind"]) for t in r["technical_failures"]]  # noqa: E731
    for reason, mutate in (("recorded.hash_mismatch", lambda d: (d / key_call(d)["path"]).write_bytes(b"{}")),
                           ("recorded.missing", lambda d: (d / key_call(d)["path"]).unlink()),
                           ("recorded.unlisted", lambda d: write_listing(d, [x for x in listing_rows(d)
                                                                            if x["call"] != first["call"]]))):
        code, e = analyze_copy(dev_bin, run, work, reason, mutate)
        r = (e or {}).get("result") or {}
        c.expect(code == 0 and unit_reason(r)[:1] == [(reason, "technical_failure")] and
                 any(x["reason"] == f"recorded input {reason}" for x in r["exclusions"]),
                 f"P: {reason} -> technical failure and an excluded unit: {code} {str(e)[:400]}")
    code, e = analyze_copy(dev_bin, run, work, "no_manifest", lambda d: (d / RX.RECORDED_INDEX).unlink())
    c.expect(code == 7 and e["error"]["code"] == "entry.refused.recorded.no_manifest", f"P: no_manifest refused: {e}")
    code, e = analyze_copy(dev_bin, run, work, "other_run", lambda d: (d / "steps.json").write_text(
        (d / "steps.json").read_text(encoding="utf-8").replace('"run_id": "r1"', '"run_id": "r2"'), encoding="utf-8"))
    c.expect(code == 7 and e["error"]["code"] == "entry.refused.recorded.other_run", f"P: other_run refused: {e}")

    def drop_tied(d):
        x = key_call(d)
        env = json.loads((d / x["path"]).read_bytes())
        del env["result"]["key"]["tied"]
        data = json.dumps(env).encode("utf-8")
        (d / x["path"]).write_bytes(data)
        write_listing(d, [dict(r, sha256=RX.sha256(data)) if r["call"] == x["call"] else r for r in listing_rows(d)])
    code, e = analyze_copy(dev_bin, run, work, "missing_key", drop_tied)
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.missing_key" and "result.key.tied" in
             e["error"]["message"] and "recorded/call-" in e["error"]["message"],
             f"P: a missing required key fails the analysis (exit 5, key and file named): {code} {e}")
    base = [{"program": "p", "config": "release", "argv": [a]} for a in "abc"]
    c.expect(RX.call_log_difference(base, base + [base[0]])["kind"] == "extra" and
             RX.call_log_difference(base, [base[1], base[0], base[2]])["kind"] == "reordered",
             "P: planted extra and reordered calls give their record")


def describe_cases(c, dev_bin, oracle, work):
    code, e = tool(dev_bin, "entry", "describe", "--entry", "E52")
    k = {n: v["value"] for n, v in e["result"]["constants"].items()}
    c.expect(k["ESTIMATORS"] == [[n, o] for n, o in oracle.ESTIMATORS.items()], "describe: ESTIMATORS in the old order")
    for name in ("LOCAL", "SPLIT", "PRIMARY_CLASS", "PRIMARY_BARS", "BAR_P0", "ALPHA", "POWER", "FOLLOW_BAR", "CREDIT",
                 "RESAMPLES", "BOOT_SEED", "LIMIT", "RAW_TABLE_NOT_REPRESENTABLE"):
        c.expect(k[name] == getattr(oracle, name), f"describe: {name} equals the old constant")
    over = {n for n, v in e["result"]["constants"].items() if v["overridable"]}
    c.expect(over == {"SPLIT", "LIMIT", "PRIMARY_BARS", "RESAMPLES", "FOLLOW_BAR", "BAR_P0"}, f"describe: overridable {over}")
    c.expect(e["result"]["deviations"] == list(getattr(oracle, "DEVIATIONS", [])), "describe: no deviations (as before)")
    (work / "bad.json").write_text('{"ALPHA": 0.1}', encoding="utf-8")
    code, e = tool(dev_bin, "entry", "describe", "--entry", "E52", "--test-overrides", work / "bad.json")
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.override_fixed", "overrides: a fixed constant refused")
    (work / "ok.json").write_text('{"LIMIT": 2}', encoding="utf-8")
    code, e = tool(dev_bin, "entry", "analyze", "--entry", "E52", "--run", work, "--mode", "registered",
                   "--test-overrides", work / "ok.json")
    c.expect(code == 7 and e["error"]["code"] == "entry.refused.overrides_registered", "overrides: registered refused")
    (work / "res.json").write_text(json.dumps({"outcome": "null", "mode": "registered", "overrides": {}}), encoding="utf-8")
    code, e = tool(dev_bin, "entry", "check-result", work / "res.json")
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.overrides_registered", "result check rejects overrides")


def real_keys(c):
    d = EP.REPO / "tests" / "evidence" / "entries" / "e52" / "real"
    man = json.loads((d / "manifest.json").read_text(encoding="utf-8"))
    c.expect(all(RX.sha256((d / n).read_bytes()) == h for n, h in man["files"].items()), "real: capture manifest")
    helpd = json.loads((d / "help_commands.json").read_bytes())
    c.expect(all("id" in x for x in helpd["result"]["commands"]) and
             "theory key" in {x["id"] for x in helpd["result"]["commands"]}, "condition 9: result.commands[].id")
    k = json.loads((d / "theory_key.json").read_bytes())
    kr = k["result"]["key"]
    c.expect(k["ok"] is True and all(x in kr for x in ("key", "tied", "tied_keys")) and
             {"tonic", "mode"} <= set(kr["key"]), "condition 9: ok, result.key.key{tonic,mode}, tied, tied_keys")
    a = json.loads((d / "theory_key_as.json").read_bytes())
    c.expect(a["error"]["code"] == "key.unknown_option", "condition 9: the as profile refused with key.unknown_option")


def bounded_files(text=None, overrides=None):
    files = {"tests/r6/theory/fixtures/manifest.json": None}
    for p in (EP.REPO / DEV).iterdir():
        if p.name.startswith(("key-", "contra-")):
            files[f"{DEV}/{p.name}"] = None
    if text is not None:
        files[E52] = text
    if overrides is not None:
        files["scripts/experiments/e52/test-overrides.json"] = json.dumps(overrides)
    return files


def s_equivalence(c, dev_bin, oracle_text, work):
    text = oracle_text
    for old, new in [('SPLIT = "test"', 'SPLIT = "dev"'), ("LIMIT = None", "LIMIT = 2"),
                     ('PRIMARY_CLASS, PRIMARY_BARS = "K1", 8', 'PRIMARY_CLASS, PRIMARY_BARS = "K1", 4'),
                     ("RESAMPLES, BOOT_SEED = 10000, 20261203", "RESAMPLES, BOOT_SEED = 200, 20261203"),
                     ("FOLLOW_BAR = 0.10 ", "FOLLOW_BAR = 0.90 ")]:
        c.expect(text.count(old) == 1, f"S: the oracle has the line to bound: {old}")
        text = text.replace(old, new)
    entries, _ = RX.freeze.load(EP.REPO)
    validated = {"schema": "midigenesis.r6.validated_methods.v1", "methods": {
        m: {"status": "validated", "evidence": "planted (test only)"} for m in entries["E52"].methods}}
    validated["methods"]["cluster_bootstrap_ci"]["min_clusters"] = 1
    runs = {}
    for side, files in (("old", bounded_files(text)), ("new", bounded_files(overrides={
            "SPLIT": "dev", "LIMIT": 2, "PRIMARY_BARS": 4, "RESAMPLES": 200, "FOLLOW_BAR": 0.90}))):
        files["scripts/experiments/validated_methods.json"] = json.dumps(validated)
        with EP.EntryRoot("E52", files, recorded=True) as p:
            r, res = p.run(dev_bin=dev_bin)
            c.expect(res is not None and res.get("outcome") in ("support", "null", "contrary", "not_estimable"),
                     f"S {side}: a result {res and res.get('outcome')} {r.stderr[-600:]}")
            shutil.copytree(p.out, work / side)
            runs[side] = res or {}
    old_dir, new_dir = work / "old", work / "new"
    c.expect(runs["old"].get("outcome") == runs["new"].get("outcome"), "S: same outcome category")
    code, env = tool(dev_bin, "equiv", "compare", old_dir, new_dir, "--class", "S", "--exclude", "overrides",
                     "--exclude", "scripts_r6_sha256", "--out", work / "comparison.json")
    res = (env or {}).get("result") or {}
    c.expect(code == 0 and res.get("verdict") == "identical", f"S: equiv compare identical: {code} {json.dumps(res)[:1200]}")
    c.expect((old_dir / "per-passage.jsonl").read_bytes() == (new_dir / "per-passage.jsonl").read_bytes(),
             "S: per-passage.jsonl byte-identical")
    diff = RX.call_log_difference(RX.read_listing(old_dir / RX.RECORDED_INDEX), RX.read_listing(new_dir / RX.RECORDED_INDEX))
    c.expect(diff is None, f"S: identical call log (row O10): {diff}")


def main(argv=None) -> int:
    if EP.oracle_python_not_run("r7_equiv_e52"):  # chore C48-2 rule: the stats.py oracle is pinned to 3.12
        return 0
    a = EP.args(argv)
    c = EP.Checks("r7_equiv_e52")
    oracle_path = Path(os.environ["MG_R7_ORACLE"]) / E52
    oracle_text = oracle_path.read_text(encoding="utf-8")
    oracle = load(oracle_path, "e52_oracle")
    step_list = (EP.REPO / E52).read_text(encoding="utf-8")
    c.expect(source_problems(step_list) == [], f"source: step list checks {source_problems(step_list)}")
    c.expect(source_problems(step_list + "\ndef kappa(p):\n    return 0\n") == ["def kappa"], "source: a planted kappa is found")
    real_keys(c)
    if not (a.dev_bin and (Path(a.dev_bin) / ("mg_evidence.exe" if os.name == "nt" else "mg_evidence")).is_file()):
        print("no binaries: source and capture checks only")
        return c.done()
    new = load(EP.REPO / E52, "e52_step_list")
    with tempfile.TemporaryDirectory(prefix="r7-e52-") as tmp:
        work = Path(tmp)
        for sub in ("d", "p", "f", "s"):
            (work / sub).mkdir()
        describe_cases(c, a.dev_bin, oracle, work / "d")
        run = p_cases(c, oracle, new, a.dev_bin, work / "p")
        failure_paths(c, a.dev_bin, run, work / "f")
        s_equivalence(c, a.dev_bin, oracle_text, work / "s")
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
