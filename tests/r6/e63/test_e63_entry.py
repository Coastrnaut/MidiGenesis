"""research.r7_equiv_e63 (MG-936): the E63 step list plus `mg_evidence entry analyze --entry E63` against the old
analysis (the oracle export of scripts/experiments/e63 at the pre-migration revision, MG_R7_ORACLE).

P: every simulated-studio case of the old test (research.r6_e63: support, contrary, null, no verified unseal record,
Round 1 grammar, a crash and a refusal, the E57 check against an of-record and a dry recorded E57 result; the real
committed held-out and tuning prompts and a synthetic stand-in folder of 30 briefs, never the real holdout) runs the
oracle analysis and the step list on two runner contexts with the same simulated studio (tests/r6/runner/entry_sim.py)
and must give the same result, run files, exclusions, checks and call log. Planted recorded failure paths (the five
MG-909 refusals, a missing required key), describe census, override refusals, result check and the source check. S: the
bounded dry run of the old test (two prompts per source, one seed, a synthetic stand-in holdout unsealed in the MG-776
layout) through the repository's runner with the slot's binaries, old (oracle text with the old line edits, the oracle
E57 beside it) vs new (test overrides), compared with `mg_evidence equiv compare` and byte for byte. Condition 9: the
keys the analysis reads, on real captures (tests/evidence/entries/e63/real). Never registered, never a sealed brief.
"""
import importlib.util
import json
import os
import re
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
import test_e63 as OLD  # noqa: E402  (the old test's simulated studio and stand-in briefs)

E63 = "scripts/experiments/e63/analysis.py"
BOUND = {"MAX_PROMPTS": 2, "SEEDS": [20261203], "RESAMPLES": 200, "E57_CHECK": False}
SIM = {"RESAMPLES": 400}  # the old test's load() bound for the simulated runs
E57_DOC = {"of_record": True, "secondary": {"x8": [{"statement": "P-text met the stated key at seed 2026",
                                                    "observed": 30}]}}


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
    """The step list is 50-120 lines, holds no analysis function, imports no process or network module and never
    imports E57's script."""
    lines = text.count("\n")
    banned = ("verdicts", "prompt_row", "seed_row", "score", "miss_class", "derangement", "holm", "bootstrap",
              "primary", "secondaries", "per_attribute", "mde", "outcome", "e57_check", "key_met")
    out = [] if 50 <= lines <= 120 else [f"{lines} lines"]
    out += [f"def {b}" for b in banned if f"def {b}(" in text]
    out += [m for m in ("subprocess", "socket", "urllib", "http", "requests") if f"import {m}" in text]
    out += ["imports e57"] if re.search(r"e57[/.]analysis|spec_from_file_location", text) else []
    return out


def sides_run(oracle, new, dev_bin, work, name, holdout=True, **kw):
    """The oracle (RESAMPLES 400, as the old test) and the step list (the same bound as test overrides) on two
    simulated roots with the same Sim settings: ((old ctx, new ctx), (old result, new result))."""
    ctxs, results = [], []
    for side, mod in (("old", oracle), ("new", new)):
        root = work / name / side
        root.mkdir(parents=True)
        sim = OLD.Sim(root, **kw)
        ctx = ES.SimCtx(root, "E63", sim.studio, dev_bin, overrides=SIM if side == "new" else None)
        if side == "old":
            saved, oracle.RESAMPLES = oracle.RESAMPLES, SIM["RESAMPLES"]
            try:
                results.append(oracle.analyze(ctx, sim.holdout if holdout else None))
            finally:
                oracle.RESAMPLES = saved
        else:
            results.append(new.analyze(ctx, sim.holdout if holdout else None))
        ctxs.append(ctx)
    return ctxs, results


def p_cases(c, oracle, new, dev_bin, work):
    held = [f"P{i:03d}" for i in range(31, 41)] + [f"brief-{n:02d}" for n in range(1, 31)]
    keep = None
    for name, holdout, kw in (("support", True, {}), ("contrary", True, {"miss": held}),
                              ("null", True, {"miss": [f"brief-{n:02d}" for n in range(4, 12)]}),
                              ("sealed", False, {}), ("round1", True, {"grammar": "round1"}),
                              ("crash_refuse", True, {"crash": [("P001", 20261204)], "refuse": [("P031", 20261203)]}),
                              ("e57_of_record", True, {"e57": E57_DOC}),
                              ("e57_dry", True, {"e57": dict(E57_DOC, of_record=False)})):
        (co, cn), (ro, rn) = sides_run(oracle, new, dev_bin, work, name, holdout, **kw)
        diffs = ES.compare(co, cn, ro, rn)
        c.expect(not diffs and rn.get("overrides") == SIM,
                 f"P {name}: old and new equal (outcome {ro.get('outcome')}): {diffs[:3]}")
        steps = (cn.out_dir / "steps.json").read_text(encoding="utf-8")
        c.expect(OLD.MARKER not in steps, f"P {name}: steps.json names sealed briefs by id only (no brief text)")
        if name == "crash_refuse":
            keep = cn
    return keep


def analyze_copy(dev_bin, ctx, name, mutate):
    """A copy of a new run (beside it, so steps.json's relative root still holds) with one planted change, analysed."""
    d = ctx.out_dir.parent / f"copy-{name}"
    shutil.copytree(ctx.out_dir, d)
    mutate(d)
    return tool(dev_bin, "entry", "analyze", "--entry", "E63", "--run", d, "--mode", "dry", "--test-overrides",
                ctx.root / "scripts/experiments/e63/test-overrides.json")


def first_call(d, word):
    return next(x["call"] for x in RX.read_listing(d / RX.RECORDED_INDEX) if x["argv"][2] == word)


def set_call(d, call, code, data):
    (d / f"recorded/call-{call:04d}.json").write_bytes(data)
    p = d / RX.RECORDED_INDEX
    rows = [json.loads(ln) for ln in p.read_text(encoding="utf-8").splitlines()]
    for x in rows:
        if x["call"] == call:
            x["exit"], x["sha256"] = code, RX.sha256(data)
    p.write_text("".join(json.dumps(x) + "\n" for x in rows), encoding="utf-8")


def drop_line(d, call):
    p = d / RX.RECORDED_INDEX
    p.write_text("".join(ln + "\n" for ln in p.read_text(encoding="utf-8").splitlines()
                         if json.loads(ln)["call"] != call), encoding="utf-8")


def planted_failures(c, dev_bin, ctx):
    adh = first_call(ctx.out_dir, "adherence")
    for reason, mutate in (("recorded.hash_mismatch", lambda d: (d / f"recorded/call-{adh:04d}.json").write_bytes(b"{}")),
                           ("recorded.missing", lambda d: (d / f"recorded/call-{adh:04d}.json").unlink()),
                           ("recorded.unlisted", lambda d: drop_line(d, adh))):
        code, e = analyze_copy(dev_bin, ctx, reason.split(".")[1], mutate)
        r = (e or {}).get("result", {})
        tf = r.get("technical_failures") or []
        c.expect(code == 0 and tf and tf[0]["reason"] == reason and tf[0]["source"] == "recorded_input" and
                 r["exclusions"] and r["exclusions"][0]["reason"].startswith("recorded input"),
                 f"P: {reason} -> a technical failure and the unit excluded: {str(e)[:600]}")
    code, e = analyze_copy(dev_bin, ctx, "no_manifest", lambda d: (d / RX.RECORDED_INDEX).unlink())
    r = (e or {}).get("result", {})
    tf = r.get("technical_failures") or []
    c.expect(code == 0 and tf and all(x["reason"] == "recorded.no_manifest" for x in tf) and
             r["result"]["outcome"] == "not_estimable",
             f"P: recorded.no_manifest: every recorded read a technical failure, not_estimable (no single required "
             f"read, unlike E59): {code} {str(e)[:400]}")

    def other_run(d):
        (d / "steps.json").write_text((d / "steps.json").read_text(encoding="utf-8").replace('"run_id": "r1"',
                                                                                           '"run_id": "r2"'), "utf-8")
    code, e = analyze_copy(dev_bin, ctx, "other_run", other_run)
    c.expect(code == 7 and e["error"]["code"] == "entry.refused.recorded.other_run",
             f"P: recorded.other_run refused: {code} {str(e)[:400]}")
    no_key = {"ok": True, "result": {"realised_key": {"evidence": "notes_only"},
                                     "score_vs_plan": {"tempo": {"actual": "120"}, "metre": {"actual": "4/4"}}}}
    code, e = analyze_copy(dev_bin, ctx, "no_key", lambda d: set_call(d, adh, 0, json.dumps(no_key).encode()))
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.missing_key" and
             f"call-{adh:04d}.json" in e["error"]["message"],
             f"P: a missing realised_key.key fails the analysis (exit 5): {code} {str(e)[:400]}")
    arm = first_call(ctx.out_dir, "lab")
    code, e = analyze_copy(dev_bin, ctx, "no_grammar", lambda d: set_call(d, arm, 0, json.dumps(
        {"ok": True, "result": {"arm": "P-text", "defaulted": []}}).encode()))
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.missing_key",
             f"P: a lab arm envelope without manifest.grammar fails (exit 5): {code} {str(e)[:400]}")


def describe_cases(c, dev_bin, oracle, work):
    code, e = tool(dev_bin, "entry", "describe", "--entry", "E63")
    cons = e["result"]["constants"]
    for name, v in cons.items():
        want = getattr(oracle, name) if hasattr(oracle, name) else getattr(oracle.E57, name)
        want = list(want) if isinstance(want, tuple) else want
        c.expect(v["value"] == want, f"describe: {name} equals the old constant ({v['value']!r:.80} vs {want!r:.80})")
    c.expect(e["result"]["deviations"] == list(oracle.DEVIATIONS), "describe: deviations equal the old text and order")
    over = {n for n, v in cons.items() if v["overridable"]}
    c.expect(over == {"SEEDS", "RESAMPLES", "MAX_PROMPTS", "E57_CHECK"}, f"describe: overridable {over}")
    (work / "bad.json").write_text('{"MARGIN": -0.5}', encoding="utf-8")
    code, e = tool(dev_bin, "entry", "describe", "--entry", "E63", "--test-overrides", work / "bad.json")
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.override_fixed", "overrides: a fixed constant refused")
    (work / "ok.json").write_text(json.dumps(BOUND), encoding="utf-8")
    code, e = tool(dev_bin, "entry", "analyze", "--entry", "E63", "--run", work, "--mode", "registered",
                   "--test-overrides", work / "ok.json")
    c.expect(code == 7 and e["error"]["code"] == "entry.refused.overrides_registered", "overrides: registered refused")
    (work / "res.json").write_text(json.dumps({"outcome": "null", "mode": "registered", "overrides": {}}), "utf-8")
    code, e = tool(dev_bin, "entry", "check-result", work / "res.json")
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.overrides_registered",
             "result check: a registered result with overrides rejected")


def s_equivalence(c, dev_bin, oracle_text, oracle_e57_text, work):
    import freeze
    import standin as SI
    text = oracle_text
    for old, new in {"MAX_PROMPTS = None": "MAX_PROMPTS = 2", "SEEDS = (20261203, 20261204, 20261205)": "SEEDS = (20261203,)",
                     "RESAMPLES = stats.BOOTSTRAP_RESAMPLES": "RESAMPLES = 200", "E57_CHECK = True": "E57_CHECK = False"}.items():
        c.expect(text.count(old) == 1, f"S: the oracle has the line {old!r}")
        text = text.replace(old, new)
    base = {RX.VALIDATED_METHODS: None,
            freeze.FROZEN: json.dumps({"schema": freeze.SCHEMA, "runner_version": freeze.RUNNER_VERSION,
                                       "entries": {"E63": freeze.read_frozen(EP.REPO)["entries"]["E63"]},
                                       "claim_table_rules": {"path": freeze.RULES, "sha256": None}})}
    base.update({rel: None for rel in OLD.FILES})
    standin = {rel: t.encode("utf-8") for rel, t in OLD.brief_files().items() if re.search(r"brief-0[12]\.", rel)}
    runs = {}
    for side, extra in (("old", {E63: text, "scripts/experiments/e57/analysis.py": oracle_e57_text}),
                        ("new", {"scripts/experiments/e63/test-overrides.json": json.dumps(BOUND)})):
        with EP.EntryRoot("E63", dict(base, **extra)) as p:
            SI.plant_unsealed(p.root, standin)
            r, res = p.run(dev_bin=dev_bin)
            c.expect(res is not None and res.get("outcome") in ("support", "null", "contrary"),
                     f"S {side}: an outcome on the stand-in holdout {res and res.get('outcome')} "
                     f"{res and res.get('reason')} {r.stderr[-600:]}")
            shutil.copytree(p.out, work / side)
            evidence = "".join(f.read_text(encoding="utf-8", errors="replace") for f in (work / side).rglob("*")
                               if f.is_file() and f.suffix in (".json", ".jsonl"))
            c.expect(OLD.MARKER not in "".join((work / side / n).read_text(encoding="utf-8") for n in
                                               ("result.json", "prompts.json", "derangement.json")) and
                     str(p.tmp) not in evidence,
                     f"S {side}: briefs by id only in the analysis' files; no absolute path in the evidence")
            if side == "new":
                c.expect(OLD.MARKER not in (work / side / "steps.json").read_text(encoding="utf-8"),
                         "S new: steps.json holds no sealed brief text")
            runs[side] = res or {}
    old, new = work / "old", work / "new"
    code, env = tool(dev_bin, "equiv", "compare", old, new, "--class", "S", "--exclude", "overrides",
                     "--exclude", "scripts_r6_sha256", "--out", work / "comparison.json")
    res = (env or {}).get("result") or {}
    c.expect(code == 0 and res.get("verdict") == "identical" and res["counts"]["different"] == 0,
             f"S: equiv compare identical, 0 different fields: exit {code} {json.dumps(res)[:1500]}")
    for name in ("prompts.json", "derangement.json"):
        c.expect((old / name).read_bytes() == (new / name).read_bytes(), f"S: {name} byte-identical")
    diff = RX.call_log_difference(RX.read_listing(old / RX.RECORDED_INDEX), RX.read_listing(new / RX.RECORDED_INDEX))
    c.expect(diff is None, f"S: the same studio calls in the same order: {diff}")
    c.expect(runs["new"].get("overrides") == BOUND and "overrides" not in runs["old"], "S: overrides in the new result only")


def real_checks(c):
    d = EP.REPO / "tests" / "evidence" / "entries" / "e63" / "real"
    man = json.loads((d / "manifest.json").read_text(encoding="utf-8"))
    data = {n: (d / f"{n}.json").read_bytes().replace(b"\r\n", b"\n") for n in man["files"]}
    c.expect(all(RX.sha256(data[n]) == h for n, h in man["files"].items()), "real: capture manifest")
    keys = {"lab_arm": [("result", "manifest", "grammar"), ("result", "defaulted")],
            "adherence": [("result", "realised_key", "key"), ("result", "score_vs_plan", "tempo", "actual"),
                          ("result", "score_vs_plan", "metre", "actual")]}
    for name, paths in keys.items():
        doc = json.loads(data[name])
        for path in paths:
            v, present = doc, True
            for k in path:
                present = isinstance(v, dict) and k in v
                v = v.get(k) if present else None
            c.expect(present, f"condition 9: {'.'.join(path)} in the real {name} capture")


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r7_equiv_e63")
    oracle_path = Path(os.environ["MG_R7_ORACLE"]) / E63
    oracle_text = oracle_path.read_text(encoding="utf-8")
    step_list = (EP.REPO / E63).read_text(encoding="utf-8")
    c.expect(source_problems(step_list) == [], f"source: step list checks {source_problems(step_list)}")
    c.expect("def holm" in source_problems(step_list + "\ndef holm(p):\n    return p\n"), "source: a planted holm found")
    c.expect("imports e57" in source_problems(step_list + "\nX = 'scripts/experiments/e57/analysis.py'\n"),
             "source: a planted E57 import is found")
    real_checks(c)
    if not a.dev_bin:
        print("no binaries: source and capture checks only")
        return c.done()
    sys.path.insert(0, str(EP.REPO / "scripts" / "experiments"))
    sys.path.insert(0, str(HERE.parent / "holdout"))
    oracle, new = load(oracle_path, "e63_oracle"), load(EP.REPO / E63, "e63_steps")
    with tempfile.TemporaryDirectory(prefix="r7-e63-") as tmp:
        work = Path(tmp)
        for sub in ("d", "p", "s"):
            (work / sub).mkdir()
        describe_cases(c, a.dev_bin, oracle, work / "d")
        keep = p_cases(c, oracle, new, a.dev_bin, work / "p")
        if keep is not None:
            planted_failures(c, a.dev_bin, keep)
        s_equivalence(c, a.dev_bin, oracle_text, (oracle_path.parents[1] / "e57" / "analysis.py").read_text(
            encoding="utf-8"), work / "s")
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
