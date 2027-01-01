"""research.r7_equiv_e32 (MG-942): the E32 step list plus `mg_evidence entry analyze --entry E32` against the old
analysis (the oracle export of scripts/experiments/e32 at the pre-migration revision, MG_R7_ORACLE).

P: every simulated studio case of the old test (tests/r6/e32/test_e32.py: route refusals, support, fold isolation,
null with the limit p, both contrary rules, not_estimable, technical exclusions, part 2) runs twice on identical planted
roots: the oracle in process, and the new step list with the simulator's answers recorded as MG-909 files and graded by
`mg_evidence entry analyze`. The results (minus the test `overrides` block), the exclusion records, the route check
lines and the studio argv sequence must be identical. Also: the source scan (50-120 lines, no statistics), describe
(every old constant; only RESAMPLES overridable), registered-mode refusal, condition 9/10 (a missing required key of
the guard report exits 5 naming key and file; optional keys keep old defaults), the MG-909 refusals, an extra call,
and one planted differing case that must be detected. Offline only, never registered, never the holdout.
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
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[0] / "runner"))
import entry_plant as EP  # noqa: E402
from tmpclean import cleanup_temp  # noqa: E402
import run_experiment as RX  # noqa: E402

NEW = EP.REPO / "scripts" / "experiments" / "e32" / "analysis.py"
# T015 (D9 captures, condition 9): real studio recordings of the step list on a planted root (development songs
# tests/fixtures/mgl/genres placed as main-01..main-24, a planted pair fixture and one development album brief), dry,
# slot build, offline, under tests/evidence/entries/e32/ with a sha256 manifest; written with --capture (never by
# ctest). Every studio key e32.cpp reads is checked against them (EP.Captures); `fingerprint` is not listed: this build
# never emits it (e32.cpp keeps the old None).
CAP = EP.Captures(HERE.parents[1] / "evidence" / "entries" / "e32",
                  {"lab plant", "album create", "album add-track", "album duplicates", "auto album"}, keep=("params_schema",))
CAPTURE = "--capture" in sys.argv
# `transform.enum` and `guard` are read optionally (get) by the route check; this build's real catalog has neither, which
# is why the D run ends not_run route_missing; ABSENT checks that the capture still shows that.
ABSENT = [("help", "commands.*.params_schema.properties.transform.enum"), ("help", "commands.*.params_schema.properties.guard")]
KEYS = [("help", "commands.*.id"),
        ("help", "commands.*.params_schema.properties.file"), ("help", "commands.*.params_schema.properties.song"),
        ("album-duplicates", "report.pairs.*.a"), ("album-duplicates", "report.pairs.*.b"),
        ("album-duplicates", "report.not_measured"), ("album-duplicates", "report.thresholds.*.whole"),
        ("album-duplicates", "report.thresholds.*.span"), ("album-duplicates", "report.thresholds.*.representation"),
        ("album-duplicates", "report.pairs.*.verdict"), ("album-duplicates", "report.pairs.*.whole.*.representation"),
        ("album-duplicates", "report.pairs.*.whole.*.resemblance"), ("album-duplicates", "report.pairs.*.span_max"),
        ("album-duplicates", "report.pairs.*.reference.a_vs_b.outcome"),
        ("album-duplicates", "report.pairs.*.reference.b_vs_a.outcome")]


def load(path, name):
    spec = importlib.util.spec_from_file_location(name, path)
    mod = importlib.util.module_from_spec(spec)
    sys.path.insert(0, str(Path(path).parent))
    spec.loader.exec_module(mod)
    return mod


OLDTEST = load(HERE / "test_e32.py", "e32_old_test")  # Sim, catalog, reuse_pairs, scorer (the old simulated cases)


def tool(dev_bin, *args):
    r = subprocess.run([str(Path(dev_bin) / ("mg_evidence.exe" if os.name == "nt" else "mg_evidence")), *map(str, args), "--json"], capture_output=True,
                       timeout=600)
    return r.returncode, (json.loads(r.stdout) if r.stdout.strip() else None)


class Recorder:
    """The runner context for the new step list: studio calls answered by the old simulator and recorded as MG-909
    files (recorded/index.jsonl, call-NNNN.json), `ctx.evidence` through the slot's mg_evidence."""

    def __init__(self, sim, dev_bin, overrides, mutate=None):
        self.sim, self.dev_bin, self.mutate = sim, dev_bin, mutate
        self.root, self.out_dir = sim.root, sim.out_dir
        self.run_id, self.seeds, self.fallback_active, self.mode = "r7-e32", [20261203], False, "dry"
        self.calls, self.lines, self.argv, self.checks, self.envelopes, self.imports = 0, [], [], [], [], []
        self.overrides = self.out_dir.parent / "overrides.json"
        self.overrides.write_text(json.dumps(overrides), encoding="utf-8")
        (self.out_dir / "recorded").mkdir(parents=True, exist_ok=True)

    def check(self, *a):
        self.checks.append(a)

    def studio(self, config, program, args, **_):
        code, env = self.sim.studio(config, program, args)
        self.calls += 1
        self.argv.append([str(a) for a in args])
        data = b"" if env is None else json.dumps(env).encode("utf-8")
        if self.mutate:
            data = self.mutate(self.calls, [str(a) for a in args], data)
        rel = f"recorded/call-{self.calls:04d}.json"
        (self.out_dir / rel).write_bytes(data)
        self.lines.append({"run_id": self.run_id, "call": self.calls, "seq": self.calls, "path": rel,
                           "sha256": hashlib.sha256(data).hexdigest(), "program": program, "config": config,
                           "argv": [program, "studio", *map(str, args)], "exit": code if code is not None else "timeout"})
        (self.out_dir / RX.RECORDED_INDEX).write_text("".join(json.dumps(x) + "\n" for x in self.lines), encoding="utf-8")
        return code, env

    def workspace_import(self, config, source, into, seed):
        """Chore C58: the project import before each album and `auto album` (a runner setup step, not a studio call;
        the old simulator never checked that a project existed, so it is answered as created)."""
        self.imports.append([str(source), str(into), int(seed)])
        return 0, {"ok": True}

    def evidence(self, args, timeout=900):
        args = [str(a) for a in args]
        if args[:1] == ["entry"]:
            args += ["--test-overrides", str(self.overrides)]
        if args[:2] == ["entry", "analyze"]:
            args += ["--root", str(self.root)]
        code, env = tool(self.dev_bin, *args)
        self.envelopes.append((code, env))
        if code == 0 and args[:2] == ["entry", "analyze"]:
            for x in env["result"]["exclusions"]:
                self.sim.exclude(x["unit"], x["reason"])
        return code, env


def pair_run(old, new_text_dir, dev_bin, pos, fold_scores=None, mutate=None, **kw):
    """(old result, old sim, new result or None, recorder, envelopes) on two identical planted roots."""
    out = []
    for side in ("old", "new"):
        tmp = Path(tempfile.mkdtemp(prefix=f"r7_e32_{side}_"))
        try:
            folds = old.folds()
            fs = fold_scores or {f: [j / 100 for j in range(100)] for f in folds}
            reuse = OLDTEST.reuse_pairs(folds, fs)
            kw2 = dict(kw)
            if kw2.pop("no_fixture", False):
                reuse = None
            if kw2.pop("only_fold_a", False):
                reuse = [g for g in reuse if "-B-" not in g["id"]]
            sim = OLDTEST.Sim(tmp, OLDTEST.scorer(pos, reuse or []), reuse=reuse, **kw2)
            sim.out_dir = tmp / "out"
            if side == "old":
                res = old.analyze(sim)
                out.append((res, sim))
            else:
                new = load(new_text_dir, "e32_steps")
                rec = Recorder(sim, dev_bin, {"RESAMPLES": 200}, mutate)
                try:
                    res = new.analyze(rec)
                except RuntimeError as e:
                    res = {"error": str(e)}
                out.append((res, sim, rec))
        finally:
            cleanup_temp(tmp)
    return out[0], out[1]


def strip(res):
    r = copy.deepcopy(res)
    r.pop("overrides", None)
    return json.dumps(r, sort_keys=True)


def same(c, name, old, new):
    (ro, so), (rn, sn, rec) = old, new
    c.expect(strip(ro) == strip(rn), f"P {name}: result identical: old {strip(ro)[:400]} new {strip(rn)[:400]}")
    c.expect(so.excluded == sn.excluded, f"P {name}: exclusions identical ({len(so.excluded)} vs {len(sn.excluded)}) "
             f"{[x for x in so.excluded if x not in sn.excluded][:3]} {[x for x in sn.excluded if x not in so.excluded][:3]}")
    c.expect(so.checks == rec.checks, f"P {name}: route check lines identical {so.checks} {rec.checks}")
    def norm(calls, root):  # MG-1111: the oracle predates the album step (`album check` after `auto album`)
        return [[x.replace(str(root), "<root>") for x in a] for a in calls if a[:2] != ["album", "check"]]
    c.expect(norm(so.calls, so.root) == norm(rec.argv, sn.root), f"P {name}: studio argv sequence identical ({len(so.calls)} vs {len(rec.argv)})")
    want = [x.replace(str(so.root), "<root>") for x in declared_imports(so.calls)]
    got = [x[1].replace(str(sn.root), "<root>") for x in rec.imports]
    c.expect(got == want and all(x[2] == 20261203 for x in rec.imports),
             f"P {name}: the declared imports (chore C58), one per old album create / auto album project: {got[:3]} {want[:3]}")
    return rn


def declared_imports(calls):
    """Chore C58, the declared calls: the new side imports a project before each old `album create` and `auto album`,
    into that call's --project (old argv sequence, in order)."""
    return [str(a[a.index("--project") + 1]) for a in calls if list(a[:2]) in (["album", "create"], ["auto", "album"])]


def p_cases(c, old, dev_bin):
    folds = old.folds()
    a3 = folds["A"][:3]

    def pos_support(song, cid):
        if cid == "re-rhythm-20261204":
            return 0.5
        if song in a3 and cid == "inner-voice-20261204":
            return 0.5
        return 2.0
    drops = [("auto album", None), ("auto album", "guard"), ("album add-track", "song"), ("album create", None),
             ("album duplicates", None), ("lab plant", None), ("enum", "re_rhythm")]
    for d in drops:
        o, n = pair_run(old, NEW, dev_bin, lambda s, x: 2.0, cat=OLDTEST.catalog(d))
        same(c, f"route {d}", o, n)
    same(c, "route no fixture", *pair_run(old, NEW, dev_bin, lambda s, x: 2.0, no_fixture=True))
    rn = same(c, "support", *pair_run(old, NEW, dev_bin, pos_support))
    c.expect(rn.get("outcome") == "support", f"P support: outcome support ({rn.get('outcome')})")
    fs = {"A": [j / 100 for j in range(100)], "B": [j / 200 for j in range(100)]}
    same(c, "fold isolation", *pair_run(old, NEW, dev_bin, pos_support, fold_scores=fs))
    rn = same(c, "null limit p", *pair_run(old, NEW, dev_bin, lambda s, x: 0.5 if x in ("re-rhythm-20261204",
                                                                                            "inner-voice-20261204") else 2.0))
    c.expect("limit p" in ((rn.get("primary") or {}).get("note") or ""), "P null: limit p note")
    same(c, "contrary type", *pair_run(old, NEW, dev_bin, lambda s, x: 0.1 if x.startswith("section-transplant") else 2.0))
    fs = {"A": [0.99] * 25 + [0.0] * 75, "B": [j / 100 for j in range(100)]}
    same(c, "contrary false flags", *pair_run(old, NEW, dev_bin, pos_support, fold_scores=fs))
    same(c, "not_estimable fold B", *pair_run(old, NEW, dev_bin, pos_support, only_fold_a=True))
    lost = folds["B"][0]
    crash = {(folds["A"][5], "transpose", 20261203)}
    refuse = {(lost, t, s) for t in OLDTEST.TYPES for s in (20261203, 20261204)}
    same(c, "technical exclusions", *pair_run(old, NEW, dev_bin, pos_support, crash=crash, refuse=refuse,
                                              unmeasured={(folds["A"][6], "exact-20261203")}))
    off, on = {"b01": 3, "b02": 2, "b03": 4, "b04": 1}, {"b01": 1, "b02": 0, "b03": 2, "b04": 1}

    def flagged(brief, guard, seed):
        if brief == "b04" and guard == "on" and seed == 20261205:
            return None
        return (on if guard == "on" else off)[brief]
    same(c, "part 2", *pair_run(old, NEW, dev_bin, pos_support, flagged=flagged))
    return pos_support


def drop_key(path):
    """mutate(): remove one required key of the first guard report (condition 10)."""
    done = []

    def mutate(n, args, data):
        if args[:2] == ["album", "duplicates"] and data and not done:
            done.append(n)
            env = json.loads(data)
            env["result"]["report"]["pairs"][0].pop(path)
            return json.dumps(env).encode("utf-8")
        return data
    return mutate


def condition_cases(c, old, dev_bin, pos):
    for key in ("span_max", "a"):
        _, (rn, _, rec) = pair_run(old, NEW, dev_bin, pos, mutate=drop_key(key))
        code, env = rec.envelopes[-1]
        c.expect(code == 5 and env["error"]["code"] == "entry.validation.missing_key" and key in env["error"]["message"]
                 and "recorded/call-" in env["error"]["message"],
                 f"condition 10: missing pair.{key} exits 5 naming key and file: {code} {env and env.get('error')}")

    def no_resemblance(n, args, data):  # optional key: omitted when not known (old default: skipped)
        if args[:2] == ["album", "duplicates"] and data:
            env = json.loads(data)
            for p in env["result"].get("report", {}).get("pairs", []):
                for w in p.get("whole", []):
                    if w.get("representation") == "onset":
                        w.pop("resemblance", None)
            return json.dumps(env).encode("utf-8")
        return data
    o, n = pair_run(old, NEW, dev_bin, pos, mutate=no_resemblance)
    c.expect(n[0].get("outcome") in ("support", "null", "contrary", "not_estimable") and "error" not in n[0],
             f"condition 10: an omitted optional resemblance keeps the old default (no failure): {str(n[0])[:200]}")
    # MG-909 refusals on one plant call: a technical failure, the unit excluded (other_run refuses the run)
    tmp = Path(tempfile.mkdtemp(prefix="r7_e32_refuse_"))
    try:
        reuse = OLDTEST.reuse_pairs(old.folds(), {f: [j / 100 for j in range(100)] for f in old.folds()})
        sim = OLDTEST.Sim(tmp, OLDTEST.scorer(pos, reuse), reuse=reuse)
        sim.out_dir = tmp / "out"
        new = load(NEW, "e32_steps_refuse")
        rec = Recorder(sim, dev_bin, {"RESAMPLES": 200})
        new.analyze(rec)
        steps = json.loads((sim.out_dir / "steps.json").read_text(encoding="utf-8"))
        cases = {}
        for kind in ("hash_mismatch", "missing", "unlisted", "other_run"):
            lines = [dict(x) for x in rec.lines]
            target = 3  # the second plant call
            if kind == "hash_mismatch":
                lines[target - 1]["sha256"] = "0" * 64
            elif kind == "missing":
                lines[target - 1]["path"] = "recorded/call-9999.json"
            elif kind == "unlisted":
                lines = [x for x in lines if x["call"] != target]
            elif kind == "other_run":
                lines[target - 1]["run_id"] = "another"
            (sim.out_dir / RX.RECORDED_INDEX).write_text("".join(json.dumps(x) + "\n" for x in lines), encoding="utf-8")
            code, env = tool(dev_bin, "entry", "analyze", "--entry", "E32", "--run", sim.out_dir, "--mode", "dry",
                             "--root", tmp, "--test-overrides", rec.overrides)
            cases[kind] = (code, env)
        for kind in ("hash_mismatch", "missing", "unlisted"):  # refused reads stop the analysis (exit 7)
            code, env = cases[kind]
            c.expect(code == 7 and env["error"]["code"] == f"entry.refused.recorded.{kind}",
                     f"MG-909 {kind}: the analysis is refused with the MG-909 reason: {code} {env and env.get('error')}")
        code, env = cases["other_run"]
        c.expect(code == 7 and env["error"]["code"] == "entry.refused.recorded.other_run",
                 f"MG-909 other_run refused: {code} {env and env.get('error')}")
        (sim.out_dir / RX.RECORDED_INDEX).write_text("".join(json.dumps(x) + "\n" for x in rec.lines), encoding="utf-8")
        extra = dict(steps, calls=steps["calls"] + [steps["calls"][-1]])
        (sim.out_dir / "steps.json").write_text(json.dumps(extra), encoding="utf-8")
        code, env = tool(dev_bin, "entry", "analyze", "--entry", "E32", "--run", sim.out_dir, "--mode", "dry",
                         "--root", tmp, "--test-overrides", rec.overrides)
        c.expect(code == 5 and "extra call" in env["error"]["message"], f"an extra listed call is refused: {code}")
        swapped = dict(steps, calls=[steps["calls"][0], steps["calls"][2], steps["calls"][1]] + steps["calls"][3:])
        (sim.out_dir / "steps.json").write_text(json.dumps(swapped), encoding="utf-8")
        code, env = tool(dev_bin, "entry", "analyze", "--entry", "E32", "--run", sim.out_dir, "--mode", "dry",
                         "--root", tmp, "--test-overrides", rec.overrides)
        c.expect(code == 5 and env["error"]["code"] == "entry.validation.steps", f"reordered calls refused: {code}")
        (sim.out_dir / "steps.json").write_text(json.dumps(steps), encoding="utf-8")
        code, env = tool(dev_bin, "entry", "analyze", "--entry", "E32", "--run", sim.out_dir, "--mode", "registered",
                         "--root", tmp, "--test-overrides", rec.overrides)
        c.expect(code == 7 and env["error"]["code"] == "entry.refused.overrides_registered", "overrides refused in registered mode")
        code, env = tool(dev_bin, "entry", "analyze", "--entry", "E32", "--run", sim.out_dir, "--mode", "dry")
        c.expect(code == 2 and env["error"]["code"] == "entry.usage.root_required", "--root is required for E32")
        code, env = tool(dev_bin, "entry", "analyze", "--entry", "E32", "--run", sim.out_dir, "--mode", "dry",
                         "--root", tmp, "--stage", "nope")
        c.expect(code == 2 and env["error"]["code"] == "entry.usage.stage", "an unknown stage exits 2")
        # planted differing case: one recorded score changed must change the graded result (the comparison detects it)
        good = tool(dev_bin, "entry", "analyze", "--entry", "E32", "--run", sim.out_dir, "--mode", "dry", "--root", tmp,
                    "--test-overrides", rec.overrides)[1]["result"]["result"]
        lines = [dict(x) for x in rec.lines]
        dup = next(x for x in lines if x["argv"][2:4] == ["album", "duplicates"])
        p = sim.out_dir / dup["path"]
        env = json.loads(p.read_bytes())
        for pr in env["result"]["report"]["pairs"]:
            pr["whole"][0]["resemblance"] = 0.0
            pr["span_max"]["onset"] = 0.0
        data = json.dumps(env).encode("utf-8")
        p.write_bytes(data)
        dup["sha256"] = hashlib.sha256(data).hexdigest()
        (sim.out_dir / RX.RECORDED_INDEX).write_text("".join(json.dumps(x) + "\n" for x in lines), encoding="utf-8")
        bad = tool(dev_bin, "entry", "analyze", "--entry", "E32", "--run", sim.out_dir, "--mode", "dry", "--root", tmp,
                   "--test-overrides", rec.overrides)[1]["result"]["result"]
        c.expect(strip(good) != strip(bad), "planted differing case: a changed recorded score is detected as a difference")
    finally:
        cleanup_temp(tmp)


def not_compared_cases(c, old, dev_bin, pos):
    """MG-5009, through the real `entry analyze`: a planted copy that the screen or the guard could not compare stays in.
    The first guard report has ten planted copies of one song: copy 1 gets "not_compared" on both sides, copy 2 loses every
    measured value. In one intended-reuse report the only pair loses its values and gets "not_compared" too."""
    def without_values(pair):
        for w in pair["whole"]:
            w["resemblance"] = None
        pair["span_max"] = {k: None for k in pair["span_max"]}

    def screen_says(pair, word):
        pair["reference"] = {"a_vs_b": {"outcome": word}, "b_vs_a": {"outcome": word}}

    def planted(word):
        seen = {"copies": 0, "reuse": 0}

        def mutate(n, args, data):
            if args[:2] != ["album", "duplicates"] or not data:
                return data
            env = json.loads(data)
            pairs = env["result"]["report"]["pairs"]
            if len(pairs) == 10 and not seen["copies"]:
                seen["copies"] = 1
                screen_says(pairs[0], word)
                without_values(pairs[1])
            elif len(pairs) == 1 and pairs[0].get("whole") and not seen["reuse"]:
                seen["reuse"] = 1
                screen_says(pairs[0], word)
                without_values(pairs[0])
            else:
                return data
            return json.dumps(env).encode("utf-8")
        return mutate

    (ro, so), (rn, sn, rec) = pair_run(old, NEW, dev_bin, pos, mutate=planted("not_compared"))
    was, now = ro["secondary"], rn.get("secondary", {})
    c.expect(now.get("pairs_not_compared") == {"guard": {"planted": 1, "negative": 1}, "screen": {"planted": 1, "negative": 1}},
             f"MG-5009: the pairs that could not be compared are counted: {now.get('pairs_not_compared')} {str(rn)[:200]}")
    c.expect("pairs_not_compared" not in was, "MG-5009: the old result has no such field")
    c.expect(now.get("excluded") == was["excluded"] and so.excluded == sn.excluded, f"MG-5009: no pair is left out: {now.get('excluded')}")
    count = {t: (r["k"], r["n"]) for t, r in now.get("recall_by_type", {}).items()}
    before = {t: (r["k"], r["n"]) for t, r in was["recall_by_type"].items()}
    c.expect({t: n for t, (_, n) in count.items()} == {t: n for t, (_, n) in before.items()}, f"MG-5009: n per type stays: {count} {before}")
    c.expect(sum(k for k, _ in before.values()) - sum(k for k, _ in count.values()) == 1,
             f"MG-5009: the copy without a value is a miss of the guard: {count} {before}")
    a, b = now.get("reference_detector", {}).get("recall", {}), was["reference_detector"]["recall"]
    c.expect(a.get("n") == b["n"] and a.get("k") == b["k"] - 1, f"MG-5009: the copy that the screen could not compare is a miss of the screen: {a} {b}")
    _, (_, _, rec) = pair_run(old, NEW, dev_bin, pos, mutate=planted("some_later_word"))
    code, env = rec.envelopes[-1]
    c.expect(code == 5 and env["error"]["code"] == "entry.validation.unknown_outcome" and "some_later_word" in env["error"]["message"],
             f"MG-5009: an unknown word stops the analysis and is named: {code} {env and env.get('error')}")


def describe_cases(c, old, dev_bin):
    code, e = tool(dev_bin, "entry", "describe", "--entry", "E32")
    k = {n: v["value"] for n, v in e["result"]["constants"].items()}
    for name in ("SONG_DIR", "SONGS", "TYPES", "PLANT_SEEDS", "ALBUM_SEEDS", "POSITIVE_ALBUM", "REUSE_PAIRS",
                 "ALBUM_BRIEFS", "MU", "D_MDE", "FOLD_SEED", "REUSE_RATE", "FALSE_FLAG_UPPER", "AUC_LIMIT", "RESAMPLES",
                 "RAW_TABLE_NOT_REPRESENTABLE"):
        v = 10000 if name == "RESAMPLES" else getattr(old, name)  # stats.BOOTSTRAP_RESAMPLES (the test lowered it)
        c.expect(k.get(name) == (list(v) if isinstance(v, tuple) else v), f"describe: {name} equals the old constant")
    c.expect(k["RELATED"] == [list(r) for r in old.RELATED], "describe: RELATED equals the old pairs")
    over = {n for n, v in e["result"]["constants"].items() if v["overridable"]}
    c.expect(over == {"RESAMPLES"} and e["result"]["deviations"] == [], f"describe: only RESAMPLES overridable {over}")


def source_problems(text):
    lines = text.count("\n")
    banned = ("import stats", "import math", "import random", "def calibrate", "def grade", "def ratios", "def rate",
              "def t_interval", "def primary_p", "def folds", "def route_missing", "wilson", "mcnemar", "hashlib")
    return ([] if 50 <= lines <= 120 else [f"{lines} lines"]) + [b for b in banned if b in text]


def raising_cases(c, old, dev_bin):
    """T017/T026 (FR-012): no E32 input reaches a raising statistic (the primary needs two songs, so t_interval never
    divides by n - 1 = 0, and the exact McNemar works on Python-sized integers in both the oracle and the C++ port's
    PyInt, so no pair count raises). The raising path is therefore checked at the runner's end, the only place left:
    an `entry analyze` exit 1 `entry.analysis_error` "OverflowError: ..." becomes that Python exception, so Run records
    not_run "analysis_error: OverflowError" exactly as when the old analysis raised."""
    import stats
    c.expect(stats.mcnemar_exact(1100, 1) == 0.0 and stats.mcnemar_exact(600, 600) == 1.0,
             "raising: the oracle's exact McNemar does not raise at large pair counts (big-integer division)")
    c.expect(len(old.SONGS) * len(old.TYPES) * len(old.PLANT_SEEDS) < 1030,
             "raising: E32's McNemar rows stay small (24 songs x types x copies)")
    env = {"schema": "mg.evidence.cli/1", "ok": False,
           "error": {"code": "entry.analysis_error", "message": "OverflowError: integer division result too large"}}

    class Proc:
        returncode, stdout = 1, json.dumps(env).encode("utf-8")
    tmp = Path(tempfile.mkdtemp(prefix="r7_e32_raise_"))
    saved = RX.subprocess.run
    try:
        import entry_sim
        ctx = entry_sim.SimCtx(tmp, "E32", None, dev_bin)
        RX.subprocess.run = lambda *a, **k: Proc()
        try:
            ctx.evidence(["entry", "analyze", "--entry", "E32", "--run", str(tmp), "--mode", "dry"])
            got = None
        except OverflowError as e:
            got = ("OverflowError", str(e))
        c.expect(got == ("OverflowError", "integer division result too large"),
                 f"raising: the runner raises the analysis_error type for Run's not_run record: {got}")
    finally:
        RX.subprocess.run = saved
        cleanup_temp(tmp)


def dev_brief(genres):
    """The D album brief (chore C58): clean-4's album shape with four development songs as its plans. clean-4 itself
    embeds the R6-004 song texts, and since C58 `auto album` really runs (and guards) on D, so D never uses it."""
    by = {g.name: g for g in genres}
    picks = [("t1", "pop.mgl", "C major", 112), ("t2", "rock.mgl", "E major", 120), ("t3", "trap.mgl", "C# minor", 140),
             ("t4", "lofi_hiphop.mgl", "F major", 74)]
    b = json.loads((EP.REPO / "tests/r6/autonomy/album/albums/clean-4.json").read_text(encoding="utf-8"))
    b["description"] = b["album"]["concept"] = "E32 D brief: four development songs (tests/fixtures/mgl/genres)"
    b["album"]["title"] = "Development Four"
    b["album"]["bible"]["keys"] = [k for _, _, k, _ in picks]
    b["album"]["tracks"] = [{"id": t, "title": f"Track {t}", "key": k, "tempo": bpm, "energy": 0.5} for t, _, k, bpm in picks]
    b["plans"] = {t: by[f].read_text(encoding="utf-8") for t, f, _, _ in picks}
    return b


def d_root_files():
    """The planted D root: development songs as main-01..24, two reuse copies, a two-pair fixture, the album brief."""
    genres = sorted((EP.REPO / "tests/fixtures/mgl/genres").glob("*.mgl"))
    songs = {f"tests/fixtures/r6/main/songs/main-{n:02d}.mgl": genres[(n - 1) % len(genres)].read_bytes()
             for n in range(1, 25)}
    album = "tests/r6/autonomy/album_duplicates/fixtures/album-dup.json"
    reuse = {f"tests/fixtures/r6/album-reuse/main-{n:02d}.reuse.mgl": genres[n % len(genres)].read_bytes() for n in (1, 4)}
    pairs = {"pairs": [
        {"id": "reuse-d-001", "kind": "reuse", "album": album, "a": "tests/fixtures/r6/album-reuse/main-01.reuse.mgl",
         "b": "tests/fixtures/r6/album-reuse/main-04.reuse.mgl"},
        {"id": "unrel-d-001", "kind": "unrelated", "album": album, "a": "tests/fixtures/r6/main/songs/main-05.mgl",
         "b": "tests/fixtures/r6/main/songs/main-06.mgl"}]}
    files = dict(songs, **reuse, **{album: None, "scripts/experiments/validated_methods.json": None,
                                    "tests/fixtures/r6/album-reuse/pairs.json": json.dumps(pairs),
                                    "tests/fixtures/r6/album-briefs/dev-4.json": json.dumps(dev_brief(genres)),
                                    "scripts/experiments/e32/test-overrides.json": json.dumps({"RESAMPLES": 200})})
    return files, genres, album


FOLLOW_ON = (["album", "add-track"], ["album", "duplicates"],  # the calls after a project exists (chore C58)
             ["album", "check"])  # MG-1111: the album step after `auto album`


def scored_chains(out):
    """Chore C58 D: the album units of a run folder whose chain completed on the real studio (album create, at least one
    add-track and the guard all exit 0, and the guard report gives every pair a verdict), as (unit, tracks, verdicts).
    Read from steps.json and the recorded calls only; no statistic is computed or written."""
    steps = json.loads((out / "steps.json").read_text(encoding="utf-8"))
    rec = {x["call"]: x for x in RX.read_listing(out / RX.RECORDED_INDEX)}
    units = {}
    for x in steps["calls"]:
        units.setdefault(x["unit"], []).append((x["step"], rec.get(x["call"], {})))
    done = []
    for unit, seq in units.items():
        names = [st for st, _ in seq]
        if names[:1] != ["album_create"] or names[-1] != "duplicates" or "add_track" not in names                 or any(r.get("exit") != 0 for _, r in seq):
            continue
        env = json.loads((out / seq[-1][1]["path"]).read_bytes())
        verdicts = [x.get("verdict") for x in ((env.get("result") or {}).get("report") or {}).get("pairs", [])]
        if verdicts and all(isinstance(v, str) and v for v in verdicts):
            done.append((unit, names.count("add_track"), sorted(set(verdicts))))
    return done


def d_route(c, old_path, dev_bin):
    """D, old vs new through the runner on the planted root with the slot's real studio (development songs only).
    Chore C57 added the routes E32 needs, so both sides pass the route check. Chore C58 (declared difference): the new
    side imports each album and `auto album` project first (ctx.workspace_import, E06/E60's form); the old side never
    created them, so its every `album create` / `auto album` was refused and its identity with the new side proved
    nothing about the measured chain. Checked: the route passes on both sides; the new setup attempts are exactly the
    declared imports (one per old album create / auto album project, in order, seed 20261203); the new studio calls are
    the old calls plus the follow-on add-track / duplicates calls the old side could not reach; at least one album is
    scored end to end on the new side and none on the old. Planted: the new step list with its import step removed
    scores no album (the check fails). The album calls start midigenesis_ws (Qt): the Qt-free core build has none, so
    D is skipped there (said, not counted as a pass); the full build always runs it."""
    folder = Path(dev_bin) if Path(dev_bin).is_dir() else Path(dev_bin).parent
    if not (folder / ("midigenesis_ws.exe" if os.name == "nt" else "midigenesis_ws")).is_file():
        print(f"D: skipped, no midigenesis_ws in {folder.name} (Qt-free build)")
        return
    files, _, _ = d_root_files()
    old_text = old_path.read_text(encoding="utf-8").replace("RESAMPLES = stats.BOOTSTRAP_RESAMPLES", "RESAMPLES = 200")
    no_import = NEW.read_text(encoding="utf-8").replace("ctx.workspace_import(", "(lambda *a: None)(")
    runs = {}
    for side, extra in (("old", {"scripts/experiments/e32/analysis.py": old_text}), ("new", {}),
                        ("planted", {"scripts/experiments/e32/analysis.py": no_import})):
        with EP.EntryRoot("E32", dict(files, **extra), recorded=True) as p:
            r, res = p.run(dev_bin=dev_bin, timeout=2400)
            att = p.attempts()
            runs[side] = (res, [x["args"] for x in att if x.get("kind") == "call"],
                          [x for x in att if x.get("kind") == "setup"],
                          scored_chains(p.out) if (p.out / "steps.json").is_file() else [])
    (ro, co, so, sco), (rn, cn, sn, scn), (rp, _, sp, scp) = runs["old"], runs["new"], runs["planted"]
    for side, res in (("old", ro), ("new", rn), ("planted", rp)):
        c.expect(res is not None and not (res.get("reason") or "").startswith("route_missing: "),
                 f"D: {side} passes the route check (chore C57): {str(res)[:300]}")
    want = [a[a.index("--project") + 1] for a in co if a[:2] in (["album", "create"], ["auto", "album"])]
    got = [a["args"][a["args"].index("--into") + 1] for a in sn]
    c.expect(len(want) >= 1 and got == want and all(a["args"][0] == "import" and a["args"][-2:] == ["--seed", "20261203"]
                                                    and a["args"][-4:-2] == ["--format", "mgl"] for a in sn),
             f"D: the new setup attempts are the declared imports, one per old project ({len(got)} vs {len(want)})")
    c.expect(so == [] and sp == [], f"D: the old and planted sides import nothing ({len(so)}, {len(sp)})")
    c.expect([a for a in cn if a[:2] not in FOLLOW_ON] == [a for a in co if a[:2] not in FOLLOW_ON],
             f"D: new calls = old calls plus the follow-on add-track / duplicates calls ({len(co)} vs {len(cn)})")
    c.expect(not any(a[:2] == ["album", "duplicates"] for a in co), "D: the old side never reached the guard")
    c.expect(sco == [] and len(scn) >= 1,
             f"D: albums scored end to end, old {len(sco)}, new {len(scn)} (first {scn[:1]}); no statistic written")
    c.expect(scp == [], f"D planted: with the import step removed no album is scored ({len(scp)}), so the check fails")


def capture(dev_bin):
    """T015: the new step list through the runner (dry) on the planted D root; its recorded replies are harvested."""
    files, genres, album = d_root_files()
    if CAP.folder.exists():
        shutil.rmtree(CAP.folder)
    with EP.EntryRoot("E32", files, recorded=True) as p:  # recorded before MG-708: its hash is never re-judged
        r, res = p.run(dev_bin=dev_bin, timeout=5400)
        print(f"capture: E32 D run outcome {(res or {}).get('outcome')} {(res or {}).get('reason', '')[:200]}")
        if not (p.out / RX.RECORDED_INDEX).is_file():
            print(f"FAIL: no recorded calls {r.stdout[-500:]} {r.stderr[-800:]}")
            return 1
        CAP.harvest("", p.out, [p.root, p.tmp, Path(dev_bin), EP.REPO, Path(tempfile.gettempdir())])
    # This build's catalog lacks the routes E32 needs (lab plant transform enum, add-track --song, auto album --guard),
    # so the D run ends at the route check (not_run route_missing, old and new alike). The guard's reply keys come from
    # direct real calls as the guard's own test makes them (r6_album_duplicates.cmake), on development songs only:
    # one album with a copied song (flagged pairs) and one with two different songs (clear pairs).
    work = Path(tempfile.mkdtemp(prefix="r7_e32_cap_"))
    try:
        ws, env = str(Path(dev_bin) / ("midigenesis_ws.exe" if os.name == "nt" else "midigenesis_ws")), RX.qt_path_env(Path(dev_bin))
        paths = [work, Path(dev_bin), EP.REPO, Path(tempfile.gettempdir())]
        for name, picks in (("album-duplicates", (0, 1, 0)), ("album-duplicates-clear", (0, 1))):
            proj = work / name
            r = subprocess.run([ws, "import", str(genres[2]), "--into", str(proj), "--json"], capture_output=True,
                               timeout=300, env=env)
            assert r.returncode == 0, r.stdout[-500:]
            code, _ = CAP.direct("", dev_bin, name + "-create", ["album", "create", "--project", proj, "--file",
                                                                  EP.REPO / album], paths)
            assert code == 0, name
            for i, g in enumerate(picks, 1):
                code, _ = CAP.direct("", dev_bin, f"{name}-add-t{i}", ["album", "add-track", "--project", proj, "--mgl",
                                                                       genres[g], "--id", f"t{i}"], paths)
                assert code == 0, (name, i)
            code, _ = CAP.direct("", dev_bin, name, ["album", "duplicates", "--project", proj], paths)
            assert code == 0, name
    finally:
        cleanup_temp(work)
    CAP.write_manifest("real studio recordings on development inputs (slot Release build, offline): the E32 step list "
                       "through the runner (dry, RESAMPLES 200) on a planted root with the development songs "
                       "tests/fixtures/mgl/genres as main-01..main-24, a planted two-pair fixture and the development "
                       "album brief clean-4 (test_e32_entry.py --capture; the run ends at the route check, not_run route_missing, as this build lacks the routes E32 needs), plus direct `album create/add-track/duplicates` calls on development songs (flagged and clear albums); per command the replies that add key paths; "
                       "absolute folders replaced by <capture>; help reduced to command ids and the parameter schemas "
                       "of the commands E32 needs; calls.json names each file's argv and exit")
    return 0


def main(argv=None) -> int:
    if EP.oracle_python_not_run("r7_equiv_e32"):  # chore C48-2 rule: the stats.py oracle is pinned to 3.12
        return 0
    a = EP.args(argv)
    c = EP.Checks("r7_equiv_e32")
    if CAPTURE:
        return capture(a.dev_bin)
    CAP.check(c, "E32", "", KEYS)
    CAP.check_planted(c, "E32", "", KEYS)
    helpdoc = json.loads((CAP.folder / "help.json").read_text(encoding="utf-8"))
    for _, key in ABSENT:
        c.expect(EP.has_path(helpdoc, ["result", "commands"]) and not EP.has_path(helpdoc["result"], key.split(".")),
                 f"E32 route check: {key} absent from this build's real catalog")
    old = load(Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e32" / "analysis.py", "e32_oracle")
    old.RESAMPLES = 200  # as the old test bounds it; the new side gets the same value as a test override
    text = NEW.read_text(encoding="utf-8")
    c.expect(source_problems(text) == [], f"step list 50-120 lines, no statistics: {source_problems(text)}")
    c.expect(source_problems(text + "\ndef grade(x):\n    pass\n") == ["def grade"], "source scan catches a planted function")
    describe_cases(c, old, a.dev_bin)
    d_route(c, Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e32" / "analysis.py", a.dev_bin)
    pos = p_cases(c, old, a.dev_bin)
    condition_cases(c, old, a.dev_bin, pos)
    not_compared_cases(c, old, a.dev_bin, lambda song, cid: 2.0)
    raising_cases(c, old, a.dev_bin)
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
