"""research.r7_equiv_e50 (MG-943): the E50 step list plus `mg_evidence entry analyze --entry E50` against the old
analysis (the oracle export of scripts/experiments/e50 at the pre-migration revision, MG_R7_ORACLE).

P: every simulated studio case of the old test (tests/r6/e50/test_e50.py: support, varying code means, null, contrary,
too few codes, a missing command, drops and an unreachable code, a crashed and a worse attempt, the raw-table scenario,
the method-gate fallback) runs twice on identical simulators over a planted root whose SONGS folder holds three dev songs
(tests/fixtures/mgl/genres; never the 24 R6-004 songs): the oracle in process, and the new step list with the
simulator's answers recorded as MG-909 files and graded by `mg_evidence entry analyze`. Results (minus the test
`overrides` block), exclusion records, check lines, the studio argv sequence and the bytes of items.json, per-code.json
and raw.json must be identical. Also: the source scan (50-120 lines, no statistics), describe (every old constant and
the four notes; MAX_CODES and RESAMPLES overridable), condition 9/10 (a missing required key exits 5 naming key and
file; optional keys keep old defaults), the MG-909 refusals, an extra call, registered-mode refusal, one planted
differing case, and, when the slot has midigenesis_ws, the bounded real-binary dry run of old and new through the
runner (three codes, three dev songs). Offline only, mock provider only, never registered, never the holdout.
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
import freeze  # noqa: E402

NEW = EP.REPO / "scripts" / "experiments" / "e50" / "analysis.py"
DEV_SONGS = ("pop.mgl", "rock.mgl", "trap.mgl")  # tests/fixtures/mgl/genres: dev songs, never the 24 R6-004 songs
RES = 400  # as the old test bounds its simulated runs; the new side gets the same value as a test override


def load(path, name):
    spec = importlib.util.spec_from_file_location(name, path)
    mod = importlib.util.module_from_spec(spec)
    sys.path.insert(0, str(Path(path).parent))
    spec.loader.exec_module(mod)
    return mod


OLDTEST = load(HERE / "test_e50.py", "e50_old_test")  # Sim (the old simulated studio)


def tool(dev_bin, *args):
    r = subprocess.run([str(Path(dev_bin) / ("mg_evidence.exe" if os.name == "nt" else "mg_evidence")), *map(str, args), "--json"], capture_output=True,
                       timeout=900)
    return r.returncode, (json.loads(r.stdout) if r.stdout.strip() else None)


class Recorder:
    """The runner context for the new step list: studio calls answered by the old simulator and recorded as MG-909
    files (recorded/index.jsonl, call-NNNN.json), `ctx.evidence` through the slot's mg_evidence."""

    def __init__(self, sim, dev_bin, overrides, mutate=None):
        self.sim, self.dev_bin, self.mutate = sim, dev_bin, mutate
        self.root, self.out_dir, self.bin_dirs = sim.root, sim.out_dir, sim.bin_dirs
        self.run_id, self.seeds, self.fallback_active, self.mode = "r7-e50", [20261203], sim.fallback_active, "dry"
        self.calls, self.lines, self.argv, self.checks, self.envelopes = 0, [], [], [], []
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
        return code, env

    def write_index(self, lines=None):
        (self.out_dir / RX.RECORDED_INDEX).write_text("".join(json.dumps(x) + "\n" for x in (lines or self.lines)),
                                                      encoding="utf-8")

    def evidence(self, args, timeout=900):
        args = [str(a) for a in args]
        if args[:1] == ["entry"]:
            args += ["--test-overrides", str(self.overrides)]
        if args[:2] == ["entry", "analyze"]:
            args += ["--root", str(self.root)]
            self.write_index()
        code, env = tool(self.dev_bin, *args)
        self.envelopes.append((code, env))
        if code == 0 and args[:2] == ["entry", "analyze"]:
            for x in env["result"]["exclusions"]:
                self.sim.exclude(x["unit"], x["reason"])
        return code, env


FILES = ("items.json", "per-code.json", "raw.json")


def dev_root(root):
    """A planted root (research S10, E50 S): three dev songs as the SONGS folder, the taxonomy and the repairer files."""
    songs = root / "tests" / "fixtures" / "r6" / "main" / "songs"
    songs.mkdir(parents=True, exist_ok=True)
    for name in DEV_SONGS:
        shutil.copyfile(EP.REPO / "tests" / "fixtures" / "mgl" / "genres" / name, songs / name)
    for rel in ("tests/r6/mgl/taxonomy/taxonomy.json", "src/mgl/repair_turn.cpp", "include/midigenesis/mgl/repair_turn.h"):
        (root / rel).parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(EP.REPO / rel, root / rel)
    return root


def pair_run(old, dev_bin, mutate=None, keep=False, **kw):
    """((old result, old sim, files), (new result, new sim, recorder, files)) on two identical simulators."""
    out = []
    for side in ("old", "new"):
        tmp = Path(tempfile.mkdtemp(prefix=f"r7_e50_{side}_"))
        try:
            sim = OLDTEST.Sim(tmp, **kw)
            sim.root = dev_root(tmp / "root")
            if side == "old":
                res = old.analyze(sim)
                rec = None
            else:
                rec = Recorder(sim, dev_bin, {"RESAMPLES": RES}, mutate)
                try:
                    res = load(NEW, "e50_steps").analyze(rec)
                except RuntimeError as e:
                    res = {"error": str(e)}
            files = {f: (sim.out_dir / f).read_bytes() if (sim.out_dir / f).is_file() else None for f in FILES}
            out.append((res, sim, rec, files, tmp if keep else None))
        finally:
            if not keep or side == "old":  # the caller of keep=True looks at the new side only (MG-4426)
                cleanup_temp(tmp)
    return out[0], out[1]


def strip(res):
    r = copy.deepcopy(res)
    r.pop("overrides", None)
    return json.dumps(r, sort_keys=True)


def same(c, name, old, new):
    (ro, so, _, fo, _), (rn, sn, rec, fn, _) = old, new
    c.expect(strip(ro) == strip(rn), f"P {name}: result identical: old {strip(ro)[:300]} new {strip(rn)[:300]}")
    c.expect(so.excluded == sn.excluded, f"P {name}: exclusions identical {so.excluded[:3]} {sn.excluded[:3]}")
    c.expect(so.checks == rec.checks, f"P {name}: check lines identical {so.checks} {rec.checks}")
    norm = [[x.replace(str(so.out_dir), "<out>") for x in map(str, a)] for a in so.calls]
    normn = [[x.replace(str(sn.out_dir), "<out>") for x in a] for a in rec.argv]
    c.expect(norm == normn, f"P {name}: studio argv sequence identical ({len(norm)} vs {len(normn)})")
    for f in FILES:
        c.expect(fo[f] == fn[f], f"P {name}: {f} bytes identical ({fo[f] is None} {fn[f] is None})")
    return rn


def p_cases(c, old, dev_bin):
    vary = lambda k, o, info: info in ("hint", "fix") if (k + len(o)) % 3 else info == "fix"  # noqa: E731
    rn = same(c, "support", *pair_run(old, dev_bin))
    c.expect(rn.get("outcome") == "support" and rn["primary"]["n"] == 30 and rn["secondary"]["items"] == 30 * 4,
             f"P support: outcome {rn.get('outcome')}")
    rn = same(c, "varying code means", *pair_run(old, dev_bin, succeed=vary))
    c.expect(rn["primary"]["test"] == "cluster_mean_t", "P varying: cluster_mean_t")
    same(c, "null", *pair_run(old, dev_bin, succeed=lambda k, o, info: info == "fix"))
    rn = same(c, "contrary", *pair_run(old, dev_bin, succeed=lambda k, o, info: info in ("locator", "fix")))
    c.expect(rn.get("outcome") == "contrary", "P contrary: outcome contrary")
    same(c, "too few codes", *pair_run(old, dev_bin, n=24))
    same(c, "missing command", *pair_run(old, dev_bin, catalog=("mgl diagnostics", "mgl validate")))
    same(c, "drops", *pair_run(old, dev_bin, drops={("c.k03", "pop"), ("c.k07", "example")}))
    o, n = pair_run(old, dev_bin, crash=("c.k05", "rock", "hint"), worse=("c.k01", "code"))
    same(c, "crash and worse", o, n)
    c.expect(len(n[1].excluded) == 1, "P crash: one exclusion applied through the runner context")
    same(c, "raw table", *pair_run(old, dev_bin, succeed=vary, crash=("c.k05", "rock", "hint")))
    rn = same(c, "fallback", *pair_run(old, dev_bin, succeed=vary, fallback=True))
    c.expect(rn["primary"]["test"] == "sign_test", "P fallback: sign test")


def mutating(pred, change):
    def mutate(n, args, data):
        if data and pred(args):
            env = json.loads(data)
            change(env)
            return json.dumps(env).encode("utf-8")
        return data
    return mutate


def is_repair(a):
    return a[:2] == ["mgl", "repair"]


def is_validate(a):
    return a[:2] == ["mgl", "validate"]


def condition_cases(c, old, dev_bin):
    for name, pred, change, key in (
            ("repair errors_after", is_repair, lambda e: e["result"].pop("errors_after"), "errors_after"),
            ("repair outcome", is_repair, lambda e: e["result"].pop("outcome"), "outcome"),
            ("validate severity", is_validate, lambda e: e["result"]["diagnostics"][0].pop("severity"), "severity"),
            ("fix edit end", is_validate, lambda e: e["result"]["diagnostics"][0]["fixes"][0]["edits"][0].pop("end"),
             "end")):
        _, (rn, _, rec, _, _) = pair_run(old, dev_bin, mutate=mutating(pred, change), n=25)
        code, env = rec.envelopes[-1]
        c.expect(code == 5 and env["error"]["code"] == "entry.validation.missing_key" and key in env["error"]["message"]
                 and "recorded/call-" in env["error"]["message"],
                 f"condition 10: missing {name} exits 5 naming key and file: {code} {env and env.get('error')}")

    def no_reply(e):  # optional: omitted on the errors_before == 0 path (old default None)
        e["result"].pop("reply_sha256", None)

    def no_fixes(e):  # optional: omitted when empty (old default [])
        e["result"]["diagnostics"][0].pop("fixes", None)
    for name, pred, change in (("reply_sha256", is_repair, no_reply), ("fixes", is_validate, no_fixes)):
        o, n = pair_run(old, dev_bin, mutate=mutating(pred, change), n=25)
        c.expect("error" not in n[0], f"condition 10: an omitted optional {name} keeps the old default: {str(n[0])[:200]}")

    # MG-909 refusals, extra and reordered calls, registered refusal, a planted differing case
    _, (rn, sim, rec, _, tmp) = pair_run(old, dev_bin, keep=True, n=25)
    try:
        out = sim.out_dir

        def analyze(mode="dry", *extra):
            return tool(dev_bin, "entry", "analyze", "--entry", "E50", "--run", out, "--mode", mode, "--root",
                        sim.root, "--test-overrides", rec.overrides, *extra)
        target = 5  # a validate call
        for kind in ("hash_mismatch", "missing", "unlisted", "other_run"):
            lines = [dict(x) for x in rec.lines]
            if kind == "hash_mismatch":
                lines[target - 1]["sha256"] = "0" * 64
            elif kind == "missing":
                lines[target - 1]["path"] = "recorded/call-9999.json"
            elif kind == "unlisted":
                lines = [x for x in lines if x["call"] != target]
            elif kind == "other_run":
                lines[target - 1]["run_id"] = "another"
            rec.write_index(lines)
            code, env = analyze()
            c.expect(code == 7 and env["error"]["code"] == f"entry.refused.recorded.{kind}",
                     f"MG-909 {kind}: the analysis is refused with the MG-909 reason: {code} {env and env.get('error')}")
        rec.write_index()
        steps = json.loads((out / "steps.json").read_text(encoding="utf-8"))
        good = analyze()[1]["result"]["result"]
        c.expect(strip(good) == strip(rn), "the recorded run re-grades identically")
        (out / "steps.json").write_text(json.dumps(dict(steps, calls=steps["calls"] + [steps["calls"][-1]])), "utf-8")
        code, env = analyze()
        c.expect(code == 5 and "extra call" in env["error"]["message"], f"an extra listed call is refused: {code}")
        swapped = [steps["calls"][0], steps["calls"][1], steps["calls"][3], steps["calls"][2]] + steps["calls"][4:]
        (out / "steps.json").write_text(json.dumps(dict(steps, calls=swapped)), encoding="utf-8")
        code, env = analyze()
        c.expect(code == 5 and env["error"]["code"] == "entry.validation.steps", f"reordered calls refused: {code}")
        (out / "steps.json").write_text(json.dumps(steps), encoding="utf-8")
        code, env = analyze("registered")
        c.expect(code == 7 and env["error"]["code"] == "entry.refused.overrides_registered", "overrides refused in registered mode")
        code, env = tool(dev_bin, "entry", "analyze", "--entry", "E50", "--run", out, "--mode", "dry")
        c.expect(code == 2 and env["error"]["code"] == "entry.usage.root_required", "--root is required for E50")
        lines = [dict(x) for x in rec.lines]
        rep = next(x for x in lines if x["argv"][2:4] == ["mgl", "repair"] and x["argv"][-1] == "hint")
        p = out / rep["path"]
        env = json.loads(p.read_bytes())
        env["result"]["errors_after"] = 1
        data = json.dumps(env).encode("utf-8")
        p.write_bytes(data)
        rep["sha256"] = hashlib.sha256(data).hexdigest()
        rec.write_index(lines)
        bad = analyze()[1]["result"]["result"]
        c.expect(strip(good) != strip(bad), "planted differing case: a changed recorded repair is detected as a difference")
    finally:
        cleanup_temp(tmp)


def raising_case(c, old_path, dev_bin):
    """T015 (R8, condition 5): a planted raising statistic. The old side: stats.cluster_mean_t raises ZeroDivisionError
    in the support case. The new side: `entry analyze` with the R8 test-mode throw hook (`__raise`) through the
    runner's real Context.evidence. Both give Run's record not_run "analysis_error: ZeroDivisionError"."""
    import entry_sim
    old = load(old_path, "e50_oracle_raise")
    old.RESAMPLES = RES
    old.stats = entry_sim.stats_raising(old.stats, "cluster_mean_t")
    tmp = Path(tempfile.mkdtemp(prefix="r7_e50_raise_"))
    try:
        (tmp / "old").mkdir()
        sim = OLDTEST.Sim(tmp / "old")
        sim.root = dev_root(tmp / "old" / "root")
        rec_old = entry_sim.raised_record(lambda: old.analyze(sim))
        exits, rec_new = entry_sim.planted_raise("E50", dev_bin, tmp / "new")
        c.expect(rec_old == "analysis_error: ZeroDivisionError" and rec_new == rec_old and exits == [1],
                 f"T015 raising: same not_run record old {rec_old} new {rec_new} (analysis exits {exits})")
    finally:
        cleanup_temp(tmp)


def describe_cases(c, old, dev_bin):
    code, e = tool(dev_bin, "entry", "describe", "--entry", "E50")
    k = {n: v["value"] for n, v in e["result"]["constants"].items()}
    for name in ("ARMS", "MIN_CODES", "MAX_CODES", "ALPHA", "MDE", "RESAMPLES", "SONGS", "TAXONOMY", "REPAIRER",
                 "COMMANDS"):
        v = 10000 if name == "RESAMPLES" else getattr(old, name)  # stats.BOOTSTRAP_RESAMPLES (the test lowers it)
        v = [list(x) if isinstance(x, tuple) else x for x in v] if isinstance(v, tuple) else v
        c.expect(k.get(name) == v, f"describe: {name} equals the old constant ({k.get(name)} vs {v})")
    over = {n for n, v in e["result"]["constants"].items() if v["overridable"]}
    c.expect(over == {"MAX_CODES", "RESAMPLES"}, f"describe: MAX_CODES and RESAMPLES overridable {over}")
    c.expect(e["result"]["deviations"] == old.DEVIATIONS, "describe: the four method notes verbatim")


def bounded_dry_runs(c, old_path, dev_bin, full=False):
    """The old test's bounded real-binary dry run (three codes) on the three dev songs, old and new through the runner.
    full=True (T024, `--full-s`, never in ctest): the S class with the full code registry and RESAMPLES 200, old and
    new compared field by field (contrasts included) and with `mg_evidence equiv compare --class S`."""
    recorded = json.loads((EP.REPO / freeze.FROZEN).read_text(encoding="utf-8"))["entries"]["E50"]
    frozen = json.dumps({"schema": freeze.SCHEMA, "runner_version": freeze.RUNNER_VERSION, "entries": {"E50": recorded},
                         "claim_table_rules": {"path": freeze.RULES, "sha256": None}}, indent=2)
    base = {f"{OLDTEST.SONGS}/{n}": (EP.REPO / "tests/fixtures/mgl/genres" / n).read_bytes() for n in DEV_SONGS}
    base.update({"scripts/experiments/validated_methods.json": None, "tests/r6/mgl/taxonomy/taxonomy.json": None,
                 "src/mgl/repair_turn.cpp": None, "include/midigenesis/mgl/repair_turn.h": None, freeze.FROZEN: frozen})
    old_text = old_path.read_text(encoding="utf-8")
    if full:
        line = "RESAMPLES = stats.BOOTSTRAP_RESAMPLES"
        c.expect(old_text.count(line) == 1, "full S: the oracle has the RESAMPLES line to bound")
        old_text, ov = old_text.replace(line, "RESAMPLES = 200"), {"RESAMPLES": 200}
    else:
        old_text, ov = old_text.replace("MAX_CODES = None", "MAX_CODES = 3"), {"MAX_CODES": 3}
    runs, tables = {}, {}
    work = Path(tempfile.mkdtemp(prefix="r7_e50_full_")) if full else None
    for side, extra in (("old", {"scripts/experiments/e50/analysis.py": old_text}),
                        ("new", {"scripts/experiments/e50/test-overrides.json": json.dumps(ov)})):
        with EP.EntryRoot("E50", dict(base, **extra)) as p:
            r, res = p.run(dev_bin=dev_bin, timeout=14400 if full else 1500)
            if full:
                shutil.copytree(p.out, work / side)
            items = (p.out / "items.json").read_bytes() if (p.out / "items.json").is_file() else None
            calls = [x["args"] for x in p.attempts() if x.get("kind") == "call"]
            man = json.loads((p.out / "manifest.json").read_text(encoding="utf-8")) if (p.out / "manifest.json").is_file() else {}
            raw = RX.sha256((p.out / "raw.json").read_bytes()) if (p.out / "raw.json").is_file() else None
            runs[side] = (res, items, calls, r)
            tables[side] = (man.get("raw_tables"), raw)
    (ro, io, co, r_old), (rn, inew, cn, r_new) = runs["old"], runs["new"]
    # T025 (pinned raw table): the new run's manifest names raw.json in raw_tables with the file's sha256, as the old
    # run's does (or both name no raw table: the three-code run stops not_estimable before the table)
    (to, ho), (tn, hn) = tables["old"], tables["new"]
    c.expect(to == tn and ho == hn and (hn is None or (tn or {}).get("raw.json") == hn),
             f"dry run: raw_tables identical and naming raw.json with its sha256: old {to} {ho} new {tn} {hn}")
    c.expect(ro is not None and rn is not None and strip(ro) == strip(rn),
             f"dry run: old and new results identical: {ro} {rn} {r_new.stdout[-300:]} {r_new.stderr[-500:]}")
    c.expect(io is not None and io == inew, "dry run: items.json bytes identical (real validate replies)")
    c.expect(len(co) == len(cn) and len(cn) > 3, f"dry run: same number of studio calls ({len(co)} vs {len(cn)})")
    if full:
        code, env = tool(dev_bin, "equiv", "compare", work / "old", work / "new", "--class", "S", "--exclude", "overrides",
                         "--exclude", "scripts_r6_sha256", "--out", work / "comparison.json")
        res = (env or {}).get("result") or {}
        c.expect(code == 0 and res.get("verdict") == "identical", f"full S: equiv compare {code} {json.dumps(res)[:1500]}")
        print(f"full S: outcome {(rn or {}).get('outcome')}; items.json {len(inew or b'')} bytes; "
              f"contrasts {json.dumps((rn or {}).get('contrasts') or (rn or {}).get('primary'))[:600]}; "
              f"equiv verdict {res.get('verdict')}; calls {len(co)} vs {len(cn)}")
        cleanup_temp(work)
        return
    c.expect((rn or {}).get("outcome") == "not_estimable" and "reachable codes" in (rn or {}).get("reason", ""),
             f"dry run: three codes -> not_estimable: {rn}")


def source_problems(text):
    lines = text.count("\n")
    banned = ("import stats", "import math", "import random", "import hashlib", "import re\n", "def build_items",
              "def contrast", "def paired", "def mcnemar", "def raw_table", "def apply_fix", "def first_error",
              "cluster_mean_t(", "sign_test(")
    return ([] if 50 <= lines <= 120 else [f"{lines} lines"]) + [b for b in banned if b in text]


def main(argv=None) -> int:
    if EP.oracle_python_not_run("r7_equiv_e50"):  # chore C48-2 rule: the stats.py oracle is pinned to 3.12
        return 0
    a = EP.args(argv)
    c = EP.Checks("r7_equiv_e50")
    old_path = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e50" / "analysis.py"
    old = load(old_path, "e50_oracle")
    text = NEW.read_text(encoding="utf-8")
    c.expect(source_problems(text) == [], f"step list 50-120 lines, no statistics: {source_problems(text)}")
    c.expect(source_problems(text + "\ndef contrast(x):\n    pass\n") == ["def contrast"], "source scan catches a planted function")
    if "--full-s" in sys.argv:  # T024: one manual S run with the full code registry (never in ctest)
        bounded_dry_runs(c, old_path, a.dev_bin, full=True)
        return c.done()
    describe_cases(c, old, a.dev_bin)
    old.RESAMPLES = RES
    p_cases(c, old, a.dev_bin)
    condition_cases(c, old, a.dev_bin)
    raising_case(c, old_path, a.dev_bin)
    if (Path(a.dev_bin) / ("midigenesis_ws.exe" if os.name == "nt" else "midigenesis_ws")).is_file():
        bounded_dry_runs(c, old_path, a.dev_bin)
    else:
        print("skip: the bounded dry run needs midigenesis_ws beside mg_evidence")
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
