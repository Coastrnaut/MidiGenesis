"""research.r7_equiv_e43 (MG-935): the E43 step list plus `mg_evidence entry analyze --entry E43` against the old
analysis (the oracle export of scripts/experiments at the pre-migration revision, MG_R7_ORACLE).

P: every simulated case of the old test (tests/r6/e43/test_e43.py Sim: respond, contrary, null, no holdout, sealed
holdout, level-set mismatch, a crashed song, the fallback, a registered run with its raw table) runs the oracle analysis
and the new step list on the same simulated studio (entry_sim.SimCtx: the runner's Context, calls recorded as MG-909
records them); result, run files, exclusions, checks and call log must be equal. Then planted failure paths on a
recorded run (the five MG-909 refusals, a missing required key), describe census, overrides and the source check.
S/D: a bounded dry run with the slot's binaries on a planted root (development genre songs as the M songs and as the
synthetic stand-in holdout), old = oracle text with the old test's bounds, new = test overrides; compared with
`mg_evidence equiv compare --class S` and byte for byte. Never registered, never the holdout.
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
sys.path.insert(0, str(HERE.parents[0] / "runner"))
sys.path.insert(0, str(HERE.parents[0] / "holdout"))
sys.path.insert(0, str(HERE))
import entry_plant as EP  # noqa: E402
import entry_sim as ES  # noqa: E402
import freeze  # noqa: E402
import run_experiment as RX  # noqa: E402
import standin as SI  # noqa: E402
import test_e43 as OLD  # noqa: E402  (its Sim; ANALYSIS is the oracle copy)

E43 = "scripts/experiments/e43/analysis.py"
NEW = EP.REPO / E43
FAST = {"RESAMPLES": 200}
BOUNDS = {"CONSTRUCTS = None": 'CONSTRUCTS = ("repetition", "density")', "MAX_SONGS = None": "MAX_SONGS = 2",
          "SEEDS = (20261203, 20261204, 20261205)": "SEEDS = (20261203,)",
          "RESAMPLES = stats.BOOTSTRAP_RESAMPLES": "RESAMPLES = 200"}
OVERRIDES = {"CONSTRUCTS": ["repetition", "density"], "MAX_SONGS": 2, "SEEDS": [20261203], "RESAMPLES": 200}
DEV = ["pop", "rock", "trap", "rnb"]


def load(path, name):
    spec = importlib.util.spec_from_file_location(name, path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def tool(dev_bin, *args):
    r = subprocess.run([str(Path(dev_bin) / ("mg_evidence.exe" if os.name == "nt" else "mg_evidence")), *map(str, args), "--json"], capture_output=True, timeout=600)
    return r.returncode, (json.loads(r.stdout) if r.stdout.strip() else None)


def source_problems(text):
    """The step list is 50-120 lines and holds no analysis function, statistic or hash."""
    lines = text.count("\n")
    banned = ("signed_rho", "song_rows", "verdict", "cluster_rows", "metric_rows", "level_manifest", "freeze_check",
              "one_sided", "mde_at", "raw_table", "control_value", "cluster_minimum", "clean", "sha_text")
    out = [] if 50 <= lines <= 120 else [f"{lines} lines"]
    out += [f"def {b}" for b in banned if f"def {b}(" in text]
    out += [m for m in ("import stats", "import hashlib", "import random", "import subprocess", "import socket")
            if m in text]
    return out


# ------------------------------------------------------------------------------------------------- P: simulated
def sim_pair(c, dev_bin, work, name, holdout=True, mode="dry", fallback=False, sealed=False, **kw):
    """Old and new analysis on two copies of the same simulated studio; returns the new run folder."""
    old_mod = OLD.load()  # RESAMPLES 200, as the old test
    new_mod = load(NEW, "e43_step_list")
    runs = {}
    for side in ("old", "new"):
        root = work / name / side
        root.mkdir(parents=True)
        sim = OLD.Sim(root, old_mod, **kw)
        if sealed:
            (root / SI.HASH_FILE).parent.mkdir(parents=True, exist_ok=True)
            (root / SI.HASH_FILE).write_bytes(SI.render_hash_file(SI.standin_files()).encode())
        over = None if side == "old" or mode == "registered" else FAST
        ctx = ES.SimCtx(root, "E43", sim.studio, dev_bin, mode=mode, overrides=over)
        ctx.fallback_active = fallback
        mod = old_mod if side == "old" else new_mod
        if side == "old" and mode == "registered":
            mod.RESAMPLES = OLD.stats.BOOTSTRAP_RESAMPLES
        try:
            res = mod.analyze(ctx, sim.holdout if holdout else None)
        except Exception as e:  # noqa: BLE001  (a raise is the runner's not_run)
            res = {"raised": type(e).__name__, "detail": str(e)[:300]}
        runs[side] = (ctx, res)
    (co, ro), (cn, rn) = runs["old"], runs["new"]
    diffs = ES.compare(co, cn, ro, rn)
    c.expect(diffs == [], f"P {name}: old = new ({(rn or {}).get('outcome')}): {diffs[:3]}")
    return cn.out_dir, rn


def p_cases(c, dev_bin, work):
    out, res = sim_pair(c, dev_bin, work, "respond")
    c.expect(res.get("outcome") == "support" and res["primary"]["n_units"] == 12, f"P respond: support n 12 {res.get('outcome')}")
    for name, kw in (("contrary", {"mode": "contrary"}), ("null", {"mode": "null"}), ("mismatch", {"manifest": "mismatch"}),
                     ("crash", {"crash": {("song-03", OLD.load().SEEDS[1])}})):
        sim_kw(c, dev_bin, work, name, kw)
    nh, r = sim_pair(c, dev_bin, work, "no_holdout", holdout=False)
    c.expect(r.get("outcome") == "not_estimable" and "holdout not verified" in r.get("reason", ""), f"P no holdout {r}")
    c.expect(not list((nh / "recorded").glob("call-*.json")), "pinned: H never run before unseal (no studio call)")
    _, r = sim_pair(c, dev_bin, work, "sealed", holdout=False, sealed=True)
    c.expect(r.get("outcome") == "not_estimable" and r.get("reason", "").endswith("sealed"), f"P sealed holdout {r}")
    _, r = sim_pair(c, dev_bin, work, "fallback", fallback=True)
    c.expect(r.get("primary", {}).get("method") == "sign_test", "P fallback: sign test")
    rec, r = sim_pair(c, dev_bin, work, "registered", mode="registered", manifest="mismatch",
                      crash={("song-03", OLD.load().SEEDS[1])})
    c.expect((rec / "raw.json").is_file() and r.get("primary", {}).get("n_units") == 11,
             "P registered: raw.json written (the old of_record branch), n 11")
    return out


def sim_kw(c, dev_bin, work, name, kw):
    """Sim keywords: the old Sim's `mode` (respond/contrary/null) is not the runner mode."""
    old_mod, new_mod = OLD.load(), load(NEW, "e43_step_list")
    runs = {}
    for side in ("old", "new"):
        root = work / name / side
        root.mkdir(parents=True)
        sim = OLD.Sim(root, old_mod, **kw)
        ctx = ES.SimCtx(root, "E43", sim.studio, dev_bin, overrides=None if side == "old" else FAST)
        runs[side] = (ctx, (old_mod if side == "old" else new_mod).analyze(ctx, sim.holdout))
    (co, ro), (cn, rn) = runs["old"], runs["new"]
    diffs = ES.compare(co, cn, ro, rn)
    c.expect(diffs == [], f"P {name}: old = new ({rn.get('outcome')}): {diffs[:3]}")
    if name == "mismatch":
        c.expect(rn["secondary"]["strata"]["M"]["status"] == "not_estimable: level_set_mismatch" and
                 rn["secondary"]["level_set"]["differing"] == 1, "pinned: M not_estimable level_set_mismatch, 1 differing")
        rows = json.loads((cn.out_dir / "metrics.json").read_text(encoding="utf-8"))
        c.expect(not any(r["stratum"] == "M" for r in rows), "pinned: no M metric rows on a mismatch")
    if name == "crash":
        c.expect(rn["primary"]["n_units"] == 11, "P crash: n 11")


# ------------------------------------------------------------------------------------------------- planted failures
def rewrite(d, call, data):
    (d / f"recorded/call-{call:04d}.json").write_bytes(data)
    p = d / RX.RECORDED_INDEX
    rows = [json.loads(x) for x in p.read_text(encoding="utf-8").splitlines()]
    for x in rows:
        if x["call"] == call:
            x["sha256"] = RX.sha256(data)
    p.write_text("".join(json.dumps(x) + "\n" for x in rows), encoding="utf-8")


def failure_cases(c, dev_bin, run, work):
    def again(name, mutate, overrides=True):
        d = work / name
        shutil.copytree(run, d)
        mutate(d)
        args = ["entry", "analyze", "--entry", "E43", "--run", d, "--mode", "dry"]
        if overrides:
            (work / "fast.json").write_text(json.dumps(FAST), encoding="utf-8")
            args += ["--test-overrides", work / "fast.json"]
        return tool(dev_bin, *args)

    for reason, mutate in (("recorded.hash_mismatch", lambda d: (d / "recorded/call-0001.json").write_bytes(b"{}")),
                           ("recorded.missing", lambda d: (d / "recorded/call-0001.json").unlink()),
                           ("recorded.unlisted", lambda d: drop_line(d, 1))):
        code, e = again(reason, mutate)
        r = (e or {}).get("result") or {}
        tf = r.get("technical_failures") or []
        c.expect(code == 0 and tf and tf[0]["reason"] == reason and r["exclusions"][0]["unit"] == "H:song-01:20261203"
                 and r["result"]["coverage"][0]["status"] == "excluded",
                 f"failure: {reason} -> technical failure, song excluded: {str(e)[:400]}")
    code, e = again("no_manifest", lambda d: (d / RX.RECORDED_INDEX).unlink())
    tf = ((e or {}).get("result") or {}).get("technical_failures") or []
    c.expect(code == 0 and tf and tf[0]["reason"] == "recorded.no_manifest", f"failure: recorded.no_manifest {str(e)[:300]}")
    code, e = again("other_run", lambda d: (d / "steps.json").write_text(
        (d / "steps.json").read_text(encoding="utf-8").replace('"run_id": "r1"', '"run_id": "r2"'), encoding="utf-8"))
    c.expect(code == 7 and e["error"]["code"] == "entry.refused.recorded.other_run", f"failure: other run refused {e}")

    def no_song(d):
        doc = json.loads((d / "recorded/call-0001.json").read_bytes())
        del doc["result"]["song"]
        rewrite(d, 1, json.dumps(doc).encode())
    code, e = again("missing_key", no_song)
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.missing_key" and "result.song" in e["error"]["message"]
             and "recorded/call-0001.json" in e["error"]["message"], f"condition 10: missing result.song -> exit 5 {e}")
    base = [{"program": "p", "config": "release", "argv": [a]} for a in "abc"]
    c.expect(RX.call_log_difference(base, base + [base[0]])["kind"] == "extra" and
             RX.call_log_difference(base, [base[1], base[0], base[2]])["kind"] == "reordered",
             "failure: a planted extra and a reordered call give their record")


def drop_line(d, call):
    p = d / RX.RECORDED_INDEX
    p.write_text("".join(ln + "\n" for ln in p.read_text(encoding="utf-8").splitlines()
                         if json.loads(ln)["call"] != call), encoding="utf-8")


# ------------------------------------------------------------------------------------------------- describe
def describe_cases(c, dev_bin, work):
    oracle = load(Path(os.environ["MG_R7_ORACLE"]) / E43, "e43_oracle_constants")
    code, e = tool(dev_bin, "entry", "describe", "--entry", "E43")
    k = {n: v["value"] for n, v in e["result"]["constants"].items()}
    for name in ("SEEDS", "LEVELS", "CONSTRUCTS", "MAX_SONGS", "THRESHOLD", "RESAMPLES", "MAIN_SONGS", "LEVELS_MANIFEST",
                 "LEVELS_FROZEN", "CONTROLS", "REDTEAM"):
        v = getattr(oracle, name)
        c.expect(k[name] == (list(v) if isinstance(v, tuple) else v), f"describe: {name} equals the old constant")
    c.expect(k["CONSTRUCT_MAP"] == {cn: [[m, d] for m, d in ms] for cn, ms in oracle.CONSTRUCT_MAP.items()} and
             list(k["CONSTRUCT_MAP"]) == sorted(oracle.CONSTRUCT_MAP), "describe: CONSTRUCT_MAP equals the old map")
    c.expect(e["result"]["deviations"] == oracle.DEVIATIONS, "describe: deviations equal the old text and order")
    over = {n for n, v in e["result"]["constants"].items() if v["overridable"]}
    c.expect(over == {"SEEDS", "CONSTRUCTS", "MAX_SONGS", "RESAMPLES"}, f"describe: overridable {over}")
    (work / "bad.json").write_text('{"THRESHOLD": 0.5}', encoding="utf-8")
    code, e = tool(dev_bin, "entry", "describe", "--entry", "E43", "--test-overrides", work / "bad.json")
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.override_fixed", "overrides: a fixed constant refused")
    (work / "ok.json").write_text(json.dumps(FAST), encoding="utf-8")
    code, e = tool(dev_bin, "entry", "analyze", "--entry", "E43", "--run", work, "--mode", "registered",
                   "--test-overrides", work / "ok.json")
    c.expect(code == 7 and e["error"]["code"] == "entry.refused.overrides_registered", "overrides: registered mode refused")
    (work / "res.json").write_text(json.dumps({"outcome": "null", "mode": "registered", "overrides": FAST}), encoding="utf-8")
    code, e = tool(dev_bin, "entry", "check-result", work / "res.json")
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.overrides_registered",
             "result check: a registered result with overrides rejected")


# ------------------------------------------------------------------------------------------------- S: real binaries
def planted_files(analysis_text=None, overrides=None):
    files = {"tests/r6/metamorphic/levels/manifest.json": None, "tests/r6/metamorphic/levels/frozen.json": None,
             RX.VALIDATED_METHODS: None,
             freeze.FROZEN: json.dumps({"schema": freeze.SCHEMA, "runner_version": freeze.RUNNER_VERSION,
                                        "entries": {"E43": freeze.read_frozen(EP.REPO)["entries"]["E43"]},
                                        "claim_table_rules": {"path": freeze.RULES, "sha256": None}})}
    for n, genre in enumerate(DEV[:2], 1):
        files[f"tests/fixtures/r6/main/songs/main-{n:02d}.mgl"] = (EP.REPO / f"tests/fixtures/mgl/genres/{genre}.mgl").read_bytes()
    if analysis_text is not None:
        files[E43] = analysis_text
    if overrides is not None:
        files["scripts/experiments/e43/test-overrides.json"] = json.dumps(overrides)
    return files


def s_equivalence(c, dev_bin, work):
    old = (Path(os.environ["MG_R7_ORACLE"]) / E43).read_text(encoding="utf-8")
    for a, b in BOUNDS.items():
        c.expect(old.count(a) == 1, f"S: the oracle has the line {a!r}")
        old = old.replace(a, b)
    standin = {f"songs/song-{i:02d}.mgl": (EP.REPO / f"tests/fixtures/mgl/genres/{DEV[i + 1]}.mgl").read_bytes() for i in (1, 2)}
    marker = max(standin["songs/song-01.mgl"].decode("utf-8").splitlines(), key=len)
    runs = {}
    for side, files in (("old", planted_files(old)), ("new", planted_files(overrides=OVERRIDES))):
        with EP.EntryRoot("E43", files) as p:
            SI.plant_unsealed(p.root, standin)
            r, res = p.run(dev_bin=dev_bin)
            c.expect(res is not None and res.get("outcome") in ("support", "null", "contrary"),
                     f"S {side}: an outcome {res and res.get('outcome')} {res and res.get('reason')} {r.stderr[-600:]}")
            shutil.copytree(p.out, work / side)
            texts = "".join((p.out / n).read_text(encoding="utf-8") for n in ("result.json", "songs.json", "metrics.json",
                                                                              "attempts.jsonl") if (p.out / n).is_file())
            c.expect(marker not in texts and str(p.tmp) not in texts, f"S {side}: no holdout content, no absolute path")
            runs[side] = res or {}
    old_dir, new_dir = work / "old", work / "new"
    code, env = tool(dev_bin, "equiv", "compare", old_dir, new_dir, "--class", "S", "--exclude", "overrides",
                     "--exclude", "scripts_r6_sha256", "--out", work / "comparison.json")
    res = (env or {}).get("result") or {}
    c.expect(code == 0 and res.get("verdict") == "identical", f"S: equiv compare identical: {code} {json.dumps(res)[:1500]}")
    for name in ("songs.json", "metrics.json", "levels-manifest-h.json"):
        c.expect((old_dir / name).read_bytes() == (new_dir / name).read_bytes(), f"S: {name} byte-identical")
    diff = RX.call_log_difference(RX.read_listing(old_dir / RX.RECORDED_INDEX), RX.read_listing(new_dir / RX.RECORDED_INDEX))
    c.expect(diff is None, f"S: the call logs are equal: {diff}")
    c.expect(runs["new"].get("overrides") == OVERRIDES and "overrides" not in runs["old"], "S: overrides in the new result only")
    c.expect(runs["new"]["secondary"]["strata"]["M"]["status"] == "not_estimable: level_set_mismatch",
             "S: one seed cannot reproduce the frozen three-seed M set")
    c.expect(not (new_dir / "raw.json").exists(), "S: the dry run writes no raw.json")


def real_keys(c):
    d = EP.REPO / "tests/evidence/entries/e43/real"
    man = json.loads((d / "manifest.json").read_text(encoding="utf-8"))
    c.expect(all(RX.sha256((d / n).read_bytes()) == h for n, h in man["files"].items()), "real: capture manifest")
    res = json.loads((d / "validity_levels.json").read_bytes())["result"]
    c.expect(all(k in res for k in ("levels", "pieces", "song")), "condition 9: result.levels|pieces|song in the capture")
    c.expect(res["pieces"] and all(all(k in p for k in ("construct", "level", "status", "piece_sha256", "label")) and
                                   all(k in p["label"] for k in ("output_sha256", "eligible", "planted")) for p in res["pieces"]),
             "condition 9: every piece key and label key the analysis reads is in the capture")


def main(argv=None) -> int:
    if EP.oracle_python_not_run("r7_equiv_e43"):  # chore C48-2 rule: the stats.py oracle is pinned to 3.12
        return 0
    a = EP.args(argv)
    c = EP.Checks("r7_equiv_e43")
    text = NEW.read_text(encoding="utf-8")
    c.expect(source_problems(text) == [], f"source: step list checks {source_problems(text)}")
    c.expect(source_problems(text + "\ndef signed_rho(r):\n    return 0\n") == ["def signed_rho"], "source: planted signed_rho found")
    real_keys(c)
    if not a.dev_bin:
        print("no binaries: source and capture checks only")
        return c.done()
    with tempfile.TemporaryDirectory(prefix="r7-e43-") as tmp:
        work = Path(tmp)
        for sub in ("p", "f", "d", "s"):
            (work / sub).mkdir()
        describe_cases(c, a.dev_bin, work / "d")
        run = p_cases(c, a.dev_bin, work / "p")
        failure_cases(c, a.dev_bin, run, work / "f")
        s_equivalence(c, a.dev_bin, work / "s")
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
