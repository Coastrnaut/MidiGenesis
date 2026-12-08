"""research.r7_equiv_e57 (MG-936): the E57 step list plus `mg_evidence entry analyze --entry E57` against the old
analysis (the oracle export of scripts/experiments/e57 at the pre-migration revision, MG_R7_ORACLE).

P: every simulated-studio case of the old test (research.r6_e57: the synthetic 30-prompt recorded corpus with a planted
realised-key miss, a P-hint key change, a crashed stand-in, absent sources) runs the oracle analysis and the step list
on two runner contexts with the same simulated studio (tests/r6/runner/entry_sim.py) and must give the same result, run
files, exclusions, checks and call log. Planted recorded failure paths (the five MG-909 refusals, a missing required
key), describe census, override refusals, result check and the source check. S: the bounded dry run of the old test
(one recorded cell from a development song, two random plans per seed) through the repository's runner with the slot's
binaries, old (oracle text with the old line edit) vs new (test overrides), compared with `mg_evidence equiv compare`
and byte for byte. Condition 9: the keys the analysis reads, on real captures (tests/evidence/entries/e57/real).
Never registered, never the holdout, never a sealed brief.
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
import test_e57 as OLD  # noqa: E402  (the old test's simulated studio and synthetic corpus)

E57 = "scripts/experiments/e57/analysis.py"
RUN_FILES = ("realisations.json", "comparisons.json", "controls.json", "x8.json")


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
    """The step list is 50-120 lines, holds no analysis function and imports no process or network module."""
    lines = text.count("\n")
    banned = ("wilson", "share", "verdicts", "key_met", "tempo_met", "miss_class", "derangement", "realised", "rows",
              "comparisons", "shuffled", "x8", "outcome", "by_construction", "census")
    out = [] if 50 <= lines <= 120 else [f"{lines} lines"]
    out += [f"def {b}" for b in banned if f"def {b}(" in text]
    out += [m for m in ("subprocess", "socket", "urllib", "http", "requests") if f"import {m}" in text]
    return out


def sides_run(oracle, new, dev_bin, work, name, files=None, **kw):
    """The oracle and the step list on two simulated roots (same Sim settings): ((old ctx, new ctx), (old, new))."""
    ctxs, results = [], []
    for side, mod in (("old", oracle), ("new", new)):
        root = work / name / side
        root.mkdir(parents=True)
        sim = OLD.Sim(root, OLD.corpus_files(OLD.default_cells()) if files is None else files, **kw)
        ctx = ES.SimCtx(root, "E57", sim.studio, dev_bin)
        results.append(mod.analyze(ctx))
        ctxs.append(ctx)
    return ctxs, results


def p_cases(c, oracle, new, dev_bin, work):
    no_sources = {"scripts/experiments/corpus_sources.json":
                  OLD.corpus_files(OLD.default_cells())["scripts/experiments/corpus_sources.json"]}
    keep = None
    for name, files, kw in (("support", None, {"wrong_key": {"claude-direct-mgl_P001_2026"}}),
                            ("plain", None, {}),
                            ("hint_key", None, {"hint_key": {"P004"}}),
                            ("crash", None, {"crash": {("A2", "P010", 2026)}}),
                            ("no_sources", no_sources, {})):
        (co, cn), (ro, rn) = sides_run(oracle, new, dev_bin, work, name, files, **kw)
        diffs = ES.compare(co, cn, ro, rn)
        c.expect(not diffs and "overrides" not in rn, f"P {name}: old and new equal (outcome {ro.get('outcome')}): "
                                                       f"{diffs[:3]}")
        if name == "support":
            keep = cn
    return keep


def analyze_copy(dev_bin, ctx, name, mutate):
    """A copy of a new run (beside it, so steps.json's relative root still holds) with one planted change, analysed."""
    d = ctx.out_dir.parent / f"copy-{name}"
    shutil.copytree(ctx.out_dir, d)
    mutate(d)
    return tool(dev_bin, "entry", "analyze", "--entry", "E57", "--run", d, "--mode", "dry")


def listing_rows(d):
    return RX.read_listing(d / RX.RECORDED_INDEX)


def first_call(d, word):
    return next(x["call"] for x in listing_rows(d) if x["argv"][2] == word)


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
    d0 = ctx.out_dir
    adh = first_call(d0, "adherence")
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
    for name, env in (("no_key", {"ok": True, "result": {"realised_key": {"evidence": "notes_only"},
                                                         "score_vs_plan": {"tempo": {"actual": "120"},
                                                                           "metre": {"actual": "4/4"}}}}),
                      ("no_tempo", {"ok": True, "result": {"realised_key": {"key": "C major"},
                                                           "score_vs_plan": {"metre": {"actual": "4/4"}}}})):
        code, e = analyze_copy(dev_bin, ctx, name, lambda d: set_call(d, adh, 0, json.dumps(env).encode()))
        c.expect(code == 5 and e["error"]["code"] == "entry.validation.missing_key" and
                 f"call-{adh:04d}.json" in e["error"]["message"],
                 f"P: a missing required adherence key ({name}) fails the analysis (exit 5): {code} {str(e)[:400]}")
    arm = first_call(d0, "lab")
    code, e = analyze_copy(dev_bin, ctx, "arm_no_cs", lambda d: set_call(d, arm, 0, json.dumps(
        {"ok": True, "result": {"manifest": {"grammar": "current"}}}).encode()))
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.missing_key",
             f"P: a lab arm envelope without constraint_set fails (exit 5): {code} {str(e)[:400]}")


def describe_cases(c, dev_bin, oracle, work):
    import corpus
    code, e = tool(dev_bin, "entry", "describe", "--entry", "E57")
    cons = e["result"]["constants"]
    for name, v in cons.items():
        want = getattr(oracle, name) if hasattr(oracle, name) else getattr(corpus, name)
        want = list(want) if isinstance(want, tuple) else want
        c.expect(v["value"] == want, f"describe: {name} equals the old constant")
    c.expect(e["result"]["deviations"] == list(oracle.DEVIATIONS), "describe: deviations equal the old text and order")
    over = {n for n, v in cons.items() if v["overridable"]}
    c.expect(over == {"RANDOM_PLANS"}, f"describe: only RANDOM_PLANS overridable {over}")
    (work / "bad.json").write_text('{"MAX_ATTEMPTS": 5}', encoding="utf-8")
    code, e = tool(dev_bin, "entry", "describe", "--entry", "E57", "--test-overrides", work / "bad.json")
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.override_fixed", "overrides: a fixed constant refused")
    (work / "ok.json").write_text('{"RANDOM_PLANS": 2}', encoding="utf-8")
    code, e = tool(dev_bin, "entry", "analyze", "--entry", "E57", "--run", work, "--mode", "registered",
                   "--test-overrides", work / "ok.json")
    c.expect(code == 7 and e["error"]["code"] == "entry.refused.overrides_registered", "overrides: registered refused")
    (work / "res.json").write_text(json.dumps({"outcome": "null", "mode": "registered", "overrides": {}}), "utf-8")
    code, e = tool(dev_bin, "entry", "check-result", work / "res.json")
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.overrides_registered",
             "result check: a registered result with overrides rejected")


def s_equivalence(c, dev_bin, oracle_text, work):
    c.expect(oracle_text.count("RANDOM_PLANS = 30") == 1, "S: the oracle has the line to bound")
    pop = (EP.REPO / "tests/fixtures/mgl/genres/pop.mgl").read_bytes().replace(b"\r\n", b"\n").decode("utf-8")
    base = {"scripts/experiments/corpus.py": None, OLD.SIDECAR: None, OLD.PROMPTS_FILE: None, OLD.GRAMMAR: None}
    base.update({k: v.encode("utf-8") for k, v in OLD.corpus_files([(OLD.CLA, "claude-direct-mgl", "P001", 2026, "ok",
                                                                     pop, None)]).items()})
    runs = {}
    for side, extra in (("old", {E57: oracle_text.replace("RANDOM_PLANS = 30", "RANDOM_PLANS = 2")}),
                        ("new", {"scripts/experiments/e57/test-overrides.json": json.dumps({"RANDOM_PLANS": 2})})):
        with EP.EntryRoot("E57", dict(base, **extra)) as p:
            r, res = p.run(dev_bin=dev_bin)
            c.expect(res is not None and res.get("outcome") in ("support", "contrary"),
                     f"S {side}: a description with the decisive X8 row {res and res.get('outcome')} "
                     f"{res and res.get('reason')} {r.stderr[-600:]}")
            shutil.copytree(p.out, work / side)
            runs[side] = res or {}
    old, new = work / "old", work / "new"
    code, env = tool(dev_bin, "equiv", "compare", old, new, "--class", "S", "--exclude", "overrides",
                     "--exclude", "scripts_r6_sha256", "--out", work / "comparison.json")
    res = (env or {}).get("result") or {}
    c.expect(code == 0 and res.get("verdict") == "identical" and res["counts"]["different"] == 0,
             f"S: equiv compare identical, 0 different fields: exit {code} {json.dumps(res)[:1500]}")
    for name in RUN_FILES:
        c.expect((old / name).read_bytes() == (new / name).read_bytes(), f"S: {name} byte-identical")
    diff = RX.call_log_difference(RX.read_listing(old / RX.RECORDED_INDEX), RX.read_listing(new / RX.RECORDED_INDEX))
    c.expect(diff is None, f"S: the same studio calls in the same order: {diff}")
    c.expect(runs["new"].get("overrides") == {"RANDOM_PLANS": 2} and "overrides" not in runs["old"],
             "S: overrides in the new result only")
    lab_attributes_equality(c, dev_bin, new, work)


SIDECAR_LF_SHA256 = "4059abe73dad8aba4b20c9d9ee05362e12cbadb6fa787a68f0898ed27284c2c7"  # T025 pin (LF bytes)


def sidecar_pin(c):
    """FR-003: the attribute rows are read unchanged from the committed sidecar; its schema and sha256 are pinned."""
    data = (EP.REPO / OLD.SIDECAR).read_bytes().replace(b"\r\n", b"\n")
    c.expect(json.loads(data)["schema"] == "midigenesis.r6.prompt_attributes.v1" and RX.sha256(data) == SIDECAR_LF_SHA256,
             f"FR-003: prompt_attributes.json schema and sha256 pinned ({RX.sha256(data)})")


def lab_attributes_equality(c, dev_bin, new_dir, work):
    """FR-003: the in-process E57 verdicts of the S run's P-text realisation of P001 at seed 2026 equal `studio lab
    attributes --mode e57` on the same realisation (the same argv realises the same song)."""
    row = next((x for x in json.loads((new_dir / "realisations.json").read_text(encoding="utf-8"))
                if x.get("kind") == "stand_in" and x.get("arm") == "P-text" and x.get("prompt") == "P001"
                and x.get("seed") == 2026), None)
    text = json.loads((EP.REPO / OLD.PROMPTS_FILE).read_text(encoding="utf-8"))["prompts"]
    text = next(p["text"] for p in text if p["id"] == "P001")
    env = dict(RX.qt_path_env(Path(dev_bin)), QT_QPA_PLATFORM="offscreen")
    ws = [str(Path(dev_bin) / ("midigenesis_ws.exe" if os.name == "nt" else "midigenesis_ws")), "studio"]
    smf = work / "p001-p-text-2026.mid"
    r1 = subprocess.run(ws + ["lab", "arm", "--arm", "P-text", "--prompt", text, "--prompt-id", "P001", "--seed", "2026",
                              "--out", str(smf), "--overwrite", "--json"], capture_output=True, timeout=300, env=env)
    r2 = subprocess.run(ws + ["lab", "attributes", "--brief", str(EP.REPO / OLD.SIDECAR), "--prompt-id", "P001",
                              "--score", str(smf), "--mode", "e57", "--json"], capture_output=True, timeout=300, env=env)
    res = json.loads(r2.stdout)["result"] if r1.returncode == 0 and r2.returncode == 0 else {}
    met = {a["name"]: a["met"] for a in res.get("attributes", [])}
    real = (row or {}).get("realised") or {}
    ok = row is not None and bool(res) and all(row["verdicts"][k] == met.get(k) for k in ("tempo", "metre", "key")) \
        and all(real.get(k) == res["realised"][k] for k in ("key", "metre", "tempo"))
    c.expect(ok, f"FR-003: in-process verdicts = studio lab attributes --mode e57: {row and row.get('verdicts')} "
                 f"{row and row.get('realised')} | {met} {res.get('realised')} {r2.stderr[-300:]!r}")


def real_checks(c):
    d = EP.REPO / "tests" / "evidence" / "entries" / "e57" / "real"
    man = json.loads((d / "manifest.json").read_text(encoding="utf-8"))
    data = {n: (d / f"{n}.json").read_bytes().replace(b"\r\n", b"\n") for n in man["files"]}
    c.expect(all(RX.sha256(data[n]) == h for n, h in man["files"].items()), "real: capture manifest")
    keys = {"lab_arm": [("result", "constraint_set", "key"), ("result", "constraint_set", "genre"),
                        ("result", "defaulted"), ("result", "manifest", "grammar")],
            "adherence": [("result", "realised_key", "key"), ("result", "score_vs_plan", "tempo", "actual"),
                          ("result", "score_vs_plan", "metre", "actual")],
            "adherence_plan": [("result", "realised_key", "key"), ("result", "score_vs_plan", "tempo", "actual"),
                               ("result", "score_vs_plan", "metre", "actual")],
            "snapshot": [("ok",)], "reproduce": [("ok",)]}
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
    c = EP.Checks("r7_equiv_e57")
    oracle_path = Path(os.environ["MG_R7_ORACLE"]) / E57
    oracle_text = oracle_path.read_text(encoding="utf-8")
    step_list = (EP.REPO / E57).read_text(encoding="utf-8")
    c.expect(source_problems(step_list) == [], f"source: step list checks {source_problems(step_list)}")
    c.expect("def wilson" in source_problems(step_list + "\ndef wilson(k, n):\n    return 0\n"),
             "source: a planted wilson is found")
    real_checks(c)
    sidecar_pin(c)
    if not a.dev_bin:
        print("no binaries: source and capture checks only")
        return c.done()
    sys.path.insert(0, str(EP.REPO / "scripts" / "experiments"))
    oracle, new = load(oracle_path, "e57_oracle"), load(EP.REPO / E57, "e57_steps")
    with tempfile.TemporaryDirectory(prefix="r7-e57-") as tmp:
        work = Path(tmp)
        for sub in ("d", "p", "s"):
            (work / sub).mkdir()
        describe_cases(c, a.dev_bin, oracle, work / "d")
        keep = p_cases(c, oracle, new, a.dev_bin, work / "p")
        if keep is not None:
            planted_failures(c, a.dev_bin, keep)
        s_equivalence(c, a.dev_bin, oracle_text, work / "s")
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
