"""research.r7_equiv_e29 (MG-933): the E29 step list plus `mg_evidence entry analyze --entry E29` against the old
analysis (the oracle export of scripts/experiments/e29 at the pre-migration revision, MG_R7_ORACLE).

P: the scenarios of tests/r6/e29/test_e29.py (L better, tie, O better, seed-insensitive set, no `auto run`, a seam id
read by the loop, identical L and R traces, a crash, the recorded-plan stratum) on its simulated studio host: the old
analysis runs on the host directly, the step list runs on the same host through a recording context (MG-909 listing,
one recorded file per call) and `entry analyze`; the results, every run file byte for byte, the exclusions, the kept
songs and the call sequence must be equal. Condition 10: a missing required key fails (exit 5, key and file named);
condition 5: where the old analysis raised the new one fails too. S: one development brief (tests/fixtures/mgl/genres
planted as main-01) and one development seed run through the repository's runner in dry mode, old and new, compared
with `mg_evidence equiv compare --class S`, the run files and the call log; T016: the analysis trace of the L run
equals `studio auto log --trace`. Describe, overrides and the source check. Never registered, never the holdout.
"""
import importlib.util
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import types
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
sys.path.insert(0, str(Path(__file__).resolve().parent))
import entry_plant as EP  # noqa: E402
import freeze  # noqa: E402
import run_experiment as RX  # noqa: E402

E29 = "scripts/experiments/e29/analysis.py"
BRIEFS = [f"main-{n:02d}" for n in range(1, 9)]
OVERRIDES = {"SONG_IDS": BRIEFS, "CASES": 6}


def load(path, name):
    sys.path.insert(0, str(EP.REPO / "scripts" / "experiments"))
    spec = importlib.util.spec_from_file_location(name, path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def tool(dev_bin, *args):
    r = subprocess.run([str(Path(dev_bin) / ("mg_evidence.exe" if os.name == "nt" else "mg_evidence")), *map(str, args), "--json"], capture_output=True,
                       timeout=600)
    return r.returncode, (json.loads(r.stdout) if r.stdout.strip() else None)


def source_problems(text):
    """T009: the step list is 50-120 lines and holds no statistics, traces, stop rules or table writing."""
    lines = text.count("\n")
    banned = ("best_trace", "auc", "anytime", "stop_rules", "stop_index", "first_full", "share", "summarise",
              "census_k", "guards", "seam_ids", "failed_cases", "mcnemar", "paired", "raw_table", "secondary", "primary")
    out = [] if 50 <= lines <= 120 else [f"{lines} lines"]
    out += [f"def {b}" for b in banned if f"def {b}(" in text]
    out += [f"import {m}" for m in ("stats", "smf", "subprocess") if re.search(rf"^import .*\b{m}\b", text, re.M)]
    return out


def first_diff(a, b, path="$"):
    """The first path where two JSON values differ (for the failure message), or None."""
    if isinstance(a, dict) and isinstance(b, dict):
        for k in sorted(set(a) | set(b)):
            if k not in a or k not in b:
                return f"{path}.{k} only {'old' if k in a else 'new'}"
            d = first_diff(a[k], b[k], f"{path}.{k}")
            if d:
                return d
        return None
    if isinstance(a, list) and isinstance(b, list):
        for i, (x, y) in enumerate(zip(a, b)):
            d = first_diff(x, y, f"{path}[{i}]")
            if d:
                return d
        return None if len(a) == len(b) else f"{path} length {len(a)} vs {len(b)}"
    return None if a == b else f"{path}: {json.dumps(a)[:160]} vs {json.dumps(b)[:160]}"


class Rec:
    """The runner's context for the step list over a simulated host: every studio call is recorded as MG-909 does
    (recorded/call-NNNN.json with the envelope bytes, one listing line); workspace import is a setup call (not
    recorded); `entry analyze` runs the slot's mg_evidence in dry mode with the planted test overrides."""

    def __init__(self, sim, run_dir, dev_bin, overrides=OVERRIDES):
        self.sim, self.out_dir, self.dev_bin, self.overrides = sim, run_dir, dev_bin, overrides
        self.root, self.bin_dirs, self.seeds, self.fallback_active = EP.REPO, sim.bin_dirs, sim.seeds, False
        self.calls, self.excluded = 0, sim.excluded
        (run_dir / "recorded").mkdir(parents=True)

    def studio(self, config, program, args, keep=True):
        code, env = self.sim.studio(config, program, args)
        self.calls += 1
        data = json.dumps(env).encode("utf-8") if env is not None else b""
        rel = f"recorded/call-{self.calls:04d}.json"
        (self.out_dir / rel).write_bytes(data)
        line = {"run_id": "r1", "call": self.calls, "seq": self.calls, "path": rel, "sha256": RX.sha256(data),
                "program": program, "config": config, "argv": [program, "studio", *map(str, args)],
                "exit": code if code is not None else "timeout"}
        with (self.out_dir / RX.RECORDED_INDEX).open("a", encoding="utf-8") as f:
            f.write(json.dumps(line, sort_keys=True) + "\n")
        return code, env

    def workspace_import(self, config, source, into, seed):
        return self.sim.workspace_import(config, source, into, seed)

    def exclude(self, unit, reason):
        self.sim.exclude(unit, reason)

    def keep_song(self, *a, **kw):
        self.sim.keep_song(*a, **kw)

    def check(self, *a):
        pass

    def entry_constants(self, entry):
        over = self.out_dir.parent / f"{self.out_dir.name}-overrides.json"
        over.write_text(json.dumps(self.overrides), encoding="utf-8")
        code, env = tool(self.dev_bin, "entry", "describe", "--entry", entry, "--test-overrides", over)
        return {n: c["value"] for n, c in env["result"]["constants"].items()}

    def entry_analyze(self, entry, steps):
        doc = dict(steps, schema="mg.entry.steps/1", run_id="r1", entry=entry,
                   context={"seeds": self.seeds, "fallback_active": False, "dry_run": True})
        (self.out_dir / "steps.json").write_text(json.dumps(doc, indent=1, sort_keys=True), encoding="utf-8")
        over = self.out_dir.parent / f"{self.out_dir.name}-overrides.json"
        over.write_text(json.dumps(self.overrides), encoding="utf-8")
        code, env = tool(self.dev_bin, "entry", "analyze", "--entry", entry, "--run", self.out_dir, "--mode", "dry",
                         "--test-overrides", over)
        if code != 0:
            raise RuntimeError(f"mg_evidence entry analyze --entry {entry}: exit {code} {env}")
        self.envelope = env["result"]
        for x in env["result"]["exclusions"]:
            self.sim.exclude(x["unit"], x["reason"])
        return env["result"]["result"]


def norm_calls(calls):
    """The call sequence with the temporary workspace and export paths reduced to their names."""
    return [[Path(a).name if ("\\" in a or "/" in a) and Path(a).is_absolute() else a for a in map(str, c)] for c in calls]


def pair(oldmod, newmod, T, dev_bin, work, name, scenario, recorded=False, sim_cls=None, **kw):
    """Run one scenario old and new; returns (old result, new result or exception, old sim, new sim, old dir, new dir)."""
    out = {}
    for side, mod in (("old", oldmod), ("new", newmod)):
        tmp = work / name / side
        tmp.mkdir(parents=True)
        T.fake_corpus(mod, tmp) if recorded else T.no_sources(mod)
        sim = (sim_cls or T.Sim)(tmp, [1, 2, 3], mode=scenario, **kw)
        try:
            if side == "old":
                res = mod.analyze(sim)
                run_dir = sim.out_dir
            else:
                rec = Rec(sim, tmp / "run", dev_bin)
                res = mod.analyze(rec)
                run_dir = rec.out_dir
        except Exception as e:  # noqa: BLE001 - condition 5 compares the failure class
            res, run_dir = e, None
        out[side] = (res, sim, run_dir)
    return out


SKIP = {"steps.json", "recorded"}


def run_files(d):
    return {p.name: p.read_bytes() for p in d.iterdir() if p.is_file() and p.name not in SKIP} if d else {}


def p_equivalence(c, oldmod, newmod, T, dev_bin, work):
    cases = [("L_better", "L_better", {}), ("tie", "tie", {}), ("O_better", "O_better", {}), ("flat", "flat", {}),
             ("no_command", "no_command", {}), ("seam", "L_better", {"seam": True}), ("same_lr", "same_lr", {}),
             ("crash", "L_better", {"crash": "main-02|2|loop"}), ("recorded", "L_better", {"recorded": True})]
    for name, scenario, kw in cases:
        o = pair(oldmod, newmod, T, dev_bin, work, name, scenario, **kw)
        (ro, so, do), (rn, sn, dn) = o["old"], o["new"]
        if isinstance(rn, Exception) or isinstance(ro, Exception):
            c.expect(False, f"P {name}: both analyses finish: old {ro!r:.300} new {rn!r:.600}")
            continue
        over = rn.pop("overrides", None)
        c.expect(over == OVERRIDES, f"P {name}: the new result names the test overrides")
        c.expect(json.loads(json.dumps(ro)) == rn, f"P {name}: result identical ({ro.get('outcome')}): "
                 f"{first_diff(json.loads(json.dumps(ro)), rn)}")
        fo, fn = run_files(do), run_files(dn)
        c.expect(sorted(fo) == sorted(fn) and all(fo[k] == fn[k] for k in fo),
                 f"P {name}: run files byte-identical {sorted(fo)} {sorted(fn)} "
                 f"{[k for k in fo if k in fn and fo[k] != fn[k]]}")
        c.expect(so.excluded == sn.excluded, f"P {name}: exclusions identical {so.excluded[:3]} {sn.excluded[:3]}")
        c.expect(so.songs == sn.songs, f"P {name}: kept songs identical ({len(so.songs)} {len(sn.songs)})")
        c.expect(norm_calls(so.calls) == norm_calls(sn.calls), f"P {name}: call sequence identical "
                 f"({len(so.calls)} {len(sn.calls)})")
        if name == "L_better":
            calls = [x for x in json.loads(json.dumps(o["new"][1].calls))]
            c.expect(len(calls) > 100, "P: the L_better run made the full call set")
            keep = (work / "keep")
            shutil.copytree(dn, keep)


class RaiseSim:
    """Condition 5: an `auto run` envelope without result.run made the old analysis raise (KeyError)."""

    def __new__(cls, tmp, seeds, mode, **kw):
        T = sys.modules["e29_old_test"]
        sim = T.Sim(tmp, seeds, mode=mode, **kw)
        orig = sim.studio

        def studio(config, program, args, **k):
            code, env = orig(config, program, args, **k)
            if args[:2] == ["auto", "run"] and code == 0:
                env = {"ok": True, "result": {"branch": env["result"]["branch"]}}
            return code, env
        sim.studio = studio
        return sim


def conditions(c, oldmod, newmod, T, dev_bin, work):
    o = pair(oldmod, newmod, T, dev_bin, work, "c5", "L_better", sim_cls=RaiseSim)
    c.expect(isinstance(o["old"][0], KeyError) and isinstance(o["new"][0], (KeyError, RuntimeError)),
             f"condition 5: the old raise (KeyError) and the new failure both end the run: {o['old'][0]!r} "
             f"{o['new'][0]!r:.300}")
    keep = work / "keep"
    if not keep.is_dir():
        c.expect(False, "condition 10: the L_better recorded run is available")
        return
    listing = RX.read_listing(keep / RX.RECORDED_INDEX)
    log = next(x for x in listing if x["argv"][2:4] == ["auto", "log"])
    for name, mutate, key in (
            ("no_records", lambda r: r.pop("records"), "result.records"),
            ("no_checks", lambda r: r["records"][0]["step"]["evaluation"].pop("checks"), "checks"),
            ("no_revision", lambda r: r["records"][0]["step"]["evaluation"].pop("revision"), "revision")):
        d = work / f"c10-{name}"
        shutil.copytree(keep, d)
        p = d / log["path"]
        env = json.loads(p.read_bytes())
        mutate(env["result"])
        data = json.dumps(env).encode("utf-8")
        p.write_bytes(data)
        idx = d / RX.RECORDED_INDEX
        idx.write_text("".join(json.dumps(dict(x, sha256=RX.sha256(data)) if x["path"] == log["path"] else x,
                                          sort_keys=True) + "\n" for x in RX.read_listing(idx)), encoding="utf-8")
        over = work / "c10-over.json"
        over.write_text(json.dumps(OVERRIDES), encoding="utf-8")
        code, e = tool(dev_bin, "entry", "analyze", "--entry", "E29", "--run", d, "--mode", "dry", "--test-overrides",
                       over)
        c.expect(code == 5 and e["error"]["code"] == "entry.validation.missing_key" and key in e["error"]["message"]
                 and log["path"] in e["error"]["message"],
                 f"condition 10: missing {key} fails (exit 5, key and file named): {code} {e and e.get('error')}")
    refusals(c, dev_bin, keep, "E29", over, work, log["path"])


def refusals(c, dev_bin, keep, entry, over, work, rel):
    """FR-004/SC-003: the five MG-909 refusals on a copy of the recorded run (one analysed call file `rel`), and the
    planted extra and reordered calls of the call-log check."""
    ov = ["--test-overrides", over] if over else []

    def drop(d):
        p = d / RX.RECORDED_INDEX
        p.write_text("".join(json.dumps(x, sort_keys=True) + "\n" for x in RX.read_listing(p) if x["path"] != rel),
                     encoding="utf-8")
    for reason, mutate in (("recorded.hash_mismatch", lambda d: (d / rel).write_bytes(b"{}")),
                           ("recorded.missing", lambda d: (d / rel).unlink()),
                           ("recorded.unlisted", drop)):
        d = work / f"ref-{reason}"
        shutil.copytree(keep, d)
        mutate(d)
        code, e = tool(dev_bin, "entry", "analyze", "--entry", entry, "--run", d, "--mode", "dry", *ov)
        tf = ((e or {}).get("result") or {}).get("technical_failures") or []
        c.expect(code == 0 and any(t.get("reason") == reason and t.get("source") == "recorded_input" for t in tf),
                 f"refusal: {reason} -> technical-failure record: {code} {str(e)[:400]}")
    d = work / "ref-no_manifest"
    shutil.copytree(keep, d)
    (d / RX.RECORDED_INDEX).unlink()
    code, e = tool(dev_bin, "entry", "analyze", "--entry", entry, "--run", d, "--mode", "dry", *ov)
    c.expect(code == 7 and e["error"]["code"].startswith("entry.refused.recorded"), f"refusal: no_manifest {code} {e}")
    d = work / "ref-other_run"
    shutil.copytree(keep, d)
    st = json.loads((d / "steps.json").read_text(encoding="utf-8"))
    (d / "steps.json").write_text(json.dumps(dict(st, run_id="other")), encoding="utf-8")
    code, e = tool(dev_bin, "entry", "analyze", "--entry", entry, "--run", d, "--mode", "dry", *ov)
    c.expect(code == 7 and e["error"]["code"] == "entry.refused.recorded.other_run", f"refusal: other_run {code} {e}")
    base = RX.read_listing(keep / RX.RECORDED_INDEX)[:3]
    c.expect(RX.call_log_difference(base, base + [base[0]])["kind"] == "extra" and
             RX.call_log_difference(base, [base[1], base[0], base[2]])["kind"] == "reordered",
             "call log: planted extra and reordered calls give their record")


def describe_cases(c, dev_bin, oracle, work):
    code, e = tool(dev_bin, "entry", "describe", "--entry", "E29")
    k = {n: v["value"] for n, v in e["result"]["constants"].items()}
    for name in ("SONGS", "SIDECARS", "SONG_IDS", "BUDGET", "TRACE_BUDGET", "N_O", "STOP_D", "STOP_TRACE", "ARMS",
                 "ARM_FLAG", "PLAN_FIELDS", "GUARD_IDS", "CASES", "CENSUS_MIN", "RERUN_EVERY", "NI_MARGIN"):
        v = json.loads(json.dumps(getattr(oracle, name)))
        if isinstance(v, (list, tuple)) and isinstance(k.get(name), list) and name in ("PLAN_FIELDS", "GUARD_IDS"):
            v = sorted(v) if sorted(v) == sorted(k[name]) and set(v) == set(k[name]) and False else v
        c.expect(k.get(name) == v, f"describe: {name} equals the old constant {k.get(name)} {v}")
    c.expect(e["result"]["deviations"] == oracle.DEVIATIONS, "describe: deviations equal the old text and order")
    over = {n for n, v in e["result"]["constants"].items() if v["overridable"]}
    c.expect(over == {"SONG_IDS", "CASES"}, f"describe: only SONG_IDS and CASES overridable {over}")
    (work / "bad.json").write_text('{"BUDGET": 1}', encoding="utf-8")
    code, e = tool(dev_bin, "entry", "describe", "--entry", "E29", "--test-overrides", work / "bad.json")
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.override_fixed", "overrides: a fixed constant refused")
    (work / "ok.json").write_text('{"CASES": 1}', encoding="utf-8")
    code, e = tool(dev_bin, "entry", "analyze", "--entry", "E29", "--run", work, "--mode", "registered",
                   "--test-overrides", work / "ok.json")
    c.expect(code == 7 and e["error"]["code"] == "entry.refused.overrides_registered", "overrides: registered mode refused")
    (work / "res.json").write_text(json.dumps({"outcome": "null", "mode": "registered", "overrides": {}}),
                                   encoding="utf-8")
    code, e = tool(dev_bin, "entry", "check-result", work / "res.json")
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.overrides_registered",
             "result check: a registered result with overrides rejected")


def planted_files(analysis_text=None, overrides=None):
    frozen = {"schema": freeze.SCHEMA, "runner_version": freeze.RUNNER_VERSION,
              "entries": {"E29": json.loads((EP.REPO / "scripts/experiments/frozen.json").read_text(
                  encoding="utf-8"))["entries"]["E29"]}, "claim_table_rules": {"path": freeze.RULES, "sha256": None}}
    files = {"scripts/experiments/validated_methods.json": None, "scripts/experiments/frozen.json": json.dumps(frozen),
             "tests/fixtures/r6/main/songs/main-01.mgl": (EP.REPO / "tests/fixtures/mgl/genres/pop.mgl").read_bytes(),
             "tests/fixtures/r6/main/sidecars/main-01.targets.json": json.dumps({
                 "schema": "midigenesis.r6.brief_targets.v1", "tempo_bpm": {"value": 120, "stated_in_text": True},
                 "metre": {"value": "4/4", "stated_in_text": True}, "key": {"value": "C major", "stated_in_text": True}})}
    for rel in ("scripts/experiments/stats.py", "scripts/experiments/corpus.py",
                "scripts/experiments/corpus_sources.json", "scripts/experiments/prompt_attributes.json"):
        files[rel] = None
    if analysis_text is not None:
        files[E29] = analysis_text
    if overrides is not None:
        files["scripts/experiments/e29/test-overrides.json"] = json.dumps(overrides)
    return files


def s_equivalence(c, dev_bin, oracle_text, work):
    bounded = oracle_text.replace('SONG_IDS = [f"main-{n:02d}" for n in range(1, 25)]', 'SONG_IDS = ["main-01"]')
    c.expect(bounded != oracle_text, "S: the oracle has the SONG_IDS line to bound")
    runs = {}
    for side, files in (("old", planted_files(bounded)), ("new", planted_files(overrides={"SONG_IDS": ["main-01"]}))):
        with EP.EntryRoot("E29", files, recorded=True) as p:
            r, res = p.run("--seeds", "11", dev_bin=dev_bin, timeout=1700)
            c.expect(res is not None, f"S {side}: result written {r.stdout[-300:]} {r.stderr[-800:]}")
            dest = work / side
            shutil.copytree(p.out, dest)
            runs[side] = (res or {}, dest)
    (ro, old_dir), (rn, new_dir) = runs["old"], runs["new"]
    c.expect(ro.get("outcome") == rn.get("outcome"), "S: same outcome category (values withheld, condition 4)")
    code, env = tool(dev_bin, "equiv", "compare", old_dir, new_dir, "--class", "S", "--exclude", "analysis_sha256",
                     "--exclude", "scripts_r6_sha256", "--exclude", "overrides", "--out", work / "comparison.json")
    res = (env or {}).get("result") or {}
    c.expect(code == 0 and res.get("verdict") == "identical" and res["counts"]["different"] == 0,
             f"S: equiv compare identical, 0 different fields: exit {code} {json.dumps(res)[:1500]}")
    for name in ("traces.jsonl", "anytime-curves.json", "stop-rules.json", "objective-seam-ids.json",
                 "repair-vs-resample.json", "raw.json"):
        c.expect((old_dir / name).read_bytes() == (new_dir / name).read_bytes(), f"S: {name} byte-identical")
    diff = RX.call_log_difference(RX.read_listing(old_dir / RX.RECORDED_INDEX),
                                  RX.read_listing(new_dir / RX.RECORDED_INDEX))
    c.expect(diff is None, f"S: call log identical: {diff}")
    att = [[a for a in (json.loads(ln) for ln in (d / "attempts.jsonl").read_text(encoding="utf-8").splitlines())
            if a.get("kind") in ("stats", "exclusion")] for d in (old_dir, new_dir)]
    c.expect([(a["kind"], a.get("method"), a.get("unit")) for a in att[0]] ==
             [(a["kind"], a.get("method"), a.get("unit")) for a in att[1]],
             f"S: the stats and exclusion attempt lines equal (MG-706): {len(att[0])} {len(att[1])}")
    return new_dir


def trace_crosscheck(c, dev_bin, oracle, work):
    """T016 (G1): for loop runs under stop D (budgets 12 and 24) and a single, the values of `studio auto log --trace`
    equal the old Python summary, best_trace, auc, first_full and stop_index(("D",)) over the same recorded log."""
    song = EP.REPO / "tests/fixtures/mgl/genres/pop.mgl"
    brief = work / "t-brief.json"
    brief.write_text(json.dumps({"schema": "midigenesis.r6.brief_targets.v1",
                                 "tempo_bpm": {"value": 120, "stated_in_text": True},
                                 "key": {"value": "C major", "stated_in_text": True}}), encoding="utf-8")
    envq = RX.qt_path_env(Path(dev_bin))

    def st(*a):
        r = subprocess.run([str(Path(dev_bin) / ("midigenesis_ws.exe" if os.name == "nt" else "midigenesis_ws")), "studio", *map(str, a), "--json"],
                           capture_output=True, timeout=600, env=envq)
        return r.returncode, (json.loads(r.stdout) if r.stdout.strip() else None)
    checked = 0
    for k, (arm, budget, seed) in enumerate((("loop", 12, 11), ("loop", 24, 12), ("single", 1, 11))):
        ws = work / f"t-ws-{k}"
        subprocess.run([str(Path(dev_bin) / ("midigenesis_ws.exe" if os.name == "nt" else "midigenesis_ws")), "import", str(song), "--into", str(ws), "--format",
                        "mgl", "--seed", str(seed), "--json"], capture_output=True, timeout=300, env=envq)
        args = ["auto", "run", "--project", ws, "--provider", "offline", "--plan", song, "--brief", brief, "--budget",
                json.dumps({"evaluations": budget}), "--arm", arm, "--seed", seed]
        code, e = st(*(args + (["--stop", json.dumps(oracle.STOP_D)] if arm != "single" else [])))
        if code != 0:
            c.expect(False, f"T016: auto run {arm} {budget}: {code} {e}")
            continue
        n = str(e["result"]["run"])
        _, log = st("auto", "log", "--project", ws, "--run", n)
        _, tr = st("auto", "log", "--project", ws, "--run", n, "--trace", "--trace-budget", oracle.BUDGET)
        steps = [r.get("step") or {} for r in log["result"]["records"]]
        # condition 9 (T012): every key the analysis requires is present in this real offline output
        evs = [s["evaluation"] for s in steps if s.get("kind") == "check" and s.get("evaluation")]
        need = ("revision", "checks", "satisfied_hard", "failed_distance", "guard_flagged")
        c.expect({"run", "outcome"} <= set(e["result"]) and all("kind" in s for s in steps) and evs and
                 all(set(need) <= set(v) and all({"id", "satisfied"} <= set(x) for x in v["checks"]) for v in evs) and
                 not any("seams" in v for v in evs),
                 f"condition 9: real {arm} output carries every required key (and no evaluation.seams in auto log)")
        evals = [oracle.summary(s["evaluation"]) for s in steps if s.get("kind") == "check" and s.get("evaluation")]
        t = oracle.best_trace(evals, oracle.BUDGET)
        res = tr["result"]["trace"]  # the auto_trace block (src/cli/studio/studio_auto.cpp:523)
        want = [{"i": i + 1, "best_so_far": x["revision"], "share": oracle.share(x),
                 "stop_rule_fired": i + 1 == oracle.stop_index(t, ("D",))} for i, x in enumerate(t)]
        ok = (res["trace"] == json.loads(json.dumps(want)) and res["anytime_auc"] == oracle.auc(evals) and
              res["first_full"] == oracle.first_full(evals) and len(evals) >= 1 and
              [x["revision"] for x in res["evaluations"]] == [x["revision"] for x in evals])
        c.expect(ok, f"T016: {arm} budget {budget}: auto log --trace equals the old summary, best_trace, auc, "
                     f"first_full and stop_index(D): {json.dumps(res)[:500]}")
        checked += ok
    c.expect(checked == 3, f"T016: {checked} of 3 runs cross-checked")


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r7_equiv_e29")
    oracle_root = Path(os.environ["MG_R7_ORACLE"])
    oracle_text = (oracle_root / E29).read_text(encoding="utf-8")
    step_list = (EP.REPO / E29).read_text(encoding="utf-8")
    c.expect(source_problems(step_list) == [], f"source: step list checks {source_problems(step_list)}")
    c.expect("def best_trace" in source_problems(step_list + "\ndef best_trace(v):\n    return 0\n"),
             "source: a planted trace function is found")
    if not a.dev_bin:
        print("no binaries: source checks only")
        return c.done()
    os.environ.setdefault("MG_R7_ORACLE", str(oracle_root))
    T = load(EP.REPO / "tests" / "r6" / "e29" / "test_e29.py", "e29_old_test")
    sys.modules["e29_old_test"] = T
    oldmod = load(oracle_root / E29, "e29_oracle")
    oldmod.SONG_IDS, oldmod.CASES = list(BRIEFS), 6
    newmod = load(EP.REPO / E29, "e29_steps")
    with tempfile.TemporaryDirectory(prefix="r7-e29-") as tmp:
        work = Path(tmp)
        (work / "d").mkdir()
        describe_cases(c, a.dev_bin, load(oracle_root / E29, "e29_oracle_k"), work / "d")
        p_equivalence(c, oldmod, newmod, T, a.dev_bin, work / "p")
        conditions(c, oldmod, newmod, T, a.dev_bin, work / "p")
        s_equivalence(c, a.dev_bin, oracle_text, work / "s")
        trace_crosscheck(c, a.dev_bin, load(oracle_root / E29, "e29_oracle_t"), work)
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
