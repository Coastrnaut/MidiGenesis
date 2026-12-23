"""research.r7_equiv_e58 (MG-944): the E58 step list plus `mg_evidence entry analyze --entry E58` against the old
analysis (the oracle export of scripts/experiments/e58 at the pre-migration revision, MG_R7_ORACLE).

P: every case of the old test (tests/r6/e58/test_e58.py: the synthetic three-prompt corpus in the MG-286 cell schema
with a failed cell and a plan whose sha256 differs from its cell; every plan identical, CADENCE and ENERGY drift, an
unexplained drift, recorded sources absent, a crashed realisation) plus a refused realisation and failing metrics and
adherence calls, run twice on identical simulators over planted roots: the oracle in process, and the new step list
with the simulator's answers recorded as MG-909 files and graded by `mg_evidence entry analyze`. The declared
`corpus read` is answered with the R6-220 loader's records of the same root (what the old analysis read). The
simulated snapshot reports the written SMF's sha256 as the real one does. Results, exclusion records, check lines, the
studio argv sequence (temp folder and root normalised) and the bytes of drift-causes.json, constructs.json,
funnel.json and variance.json must be identical. Also: the source scan, describe (every old constant and the three
notes; none overridable), condition 9/10, the MG-909 refusals, an extra and a reordered call, registered-mode refusal,
one planted differing case, and, when the slot has midigenesis_ws, the real-binary dry run of old and new through the
runner on a planted corpus (one accepted dev plan). Offline only, zero provider calls, never the holdout.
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
sys.path.insert(0, str(EP.REPO / "scripts" / "experiments"))
import corpus  # noqa: E402
import freeze  # noqa: E402
import run_experiment as RX  # noqa: E402

NEW = EP.REPO / "scripts" / "experiments" / "e58" / "analysis.py"
# T020 (condition 9): real studio captures of the dry run (development plan, slot build, offline) under
# tests/evidence/entries/e58/ with a sha256 manifest, written with --capture (never by ctest); every studio key
# e58.cpp reads must be in one of them (EP.Captures).
CAP = EP.Captures(HERE.parents[1] / "evidence" / "entries" / "e58")
CAPTURE = "--capture" in sys.argv
KEYS = [("corpus-read", "records.*.id"), ("corpus-read", "records.*.arm"), ("corpus-read", "records.*.plan_file"),
        ("corpus-read", "records.*.seed"), ("corpus-read", "records.*.grade"), ("corpus-read", "records.*.provider"),
        ("corpus-read", "records.*.label"), ("corpus-read", "records.*.reason"), ("corpus-read", "records.*.requests"), ("corpus-read", "records.*.repairs"),
        ("snapshot", "output.written"), ("snapshot", "output.sha256"), ("metrics", "values"),
        ("adherence", "score_vs_plan.*.pass")]
FILES = ("drift-causes.json", "constructs.json", "funnel.json", "variance.json")


def load(path, name):
    spec = importlib.util.spec_from_file_location(name, path)
    mod = importlib.util.module_from_spec(spec)
    sys.path.insert(0, str(Path(path).parent))
    spec.loader.exec_module(mod)
    return mod


OLDTEST = load(HERE / "test_e58.py", "e58_old_test")  # Sim, corpus_files, PLANS (the old synthetic corpus)


class S(OLDTEST.Sim):
    """The old simulator: snapshot results carry `output.sha256` and `output.written` as the real command's do
    (studio_core.cpp snapshot output object); check lines recorded; `refuse` (stem, seed) refuses a realisation; `fail` names commands that
    exit 2; `drop` removes a required key from every answer of a command (condition 10)."""

    def __init__(self, tmp, files, refuse=None, fail=(), **kw):
        super().__init__(tmp, files, **kw)
        self.checks, self.refuse, self.fail = [], refuse, fail

    def check(self, *a):
        self.checks.append(a)

    def studio(self, config, program, args, **kw):
        if args[0] in self.fail or (args[0] == "snapshot" and self.refuse and
                                    (Path(args[args.index("--input") + 1]).stem, int(args[args.index("--seed") + 1])) == self.refuse):
            self.calls.append(list(args))
            return 2, {"ok": False, "error": {"code": "studio.refused", "message": "planted refusal"}}
        code, env = super().studio(config, program, args, **kw)
        if args[0] == "snapshot" and code == 0:
            out = Path(args[args.index("--out") + 1])
            env["result"] = {"output": {"format": "mid", "bytes": out.stat().st_size, "written": True,
                                        "sha256": hashlib.sha256(out.read_bytes()).hexdigest()}}
        return code, env


def tool(dev_bin, *args):
    r = subprocess.run([str(Path(dev_bin) / ("mg_evidence.exe" if os.name == "nt" else "mg_evidence")), *map(str, args), "--json"], capture_output=True,
                       timeout=900)
    return r.returncode, (json.loads(r.stdout) if r.stdout.strip() else None)


class Recorder:
    """The runner context for the new step list: studio calls answered by the simulator (the declared `corpus read` by
    the loader's records of the same root) and recorded as MG-909 files; `ctx.evidence` through the slot's mg_evidence."""

    def __init__(self, sim, dev_bin, mutate=None):
        self.sim, self.dev_bin, self.mutate = sim, dev_bin, mutate
        self.root, self.out_dir, self.bin_dirs, self.seeds = sim.root, sim.out_dir, sim.bin_dirs, sim.seeds
        self.run_id, self.fallback_active, self.mode = "r7-e58", False, "dry"
        self.calls, self.lines, self.argv, self.checks, self.envelopes = 0, [], [], [], []
        (self.out_dir / "recorded").mkdir(parents=True, exist_ok=True)

    def check(self, *a):
        self.checks.append(a)

    def studio(self, config, program, args, **_):
        if list(args[:2]) == ["corpus", "read"]:
            recs = [r for r in corpus.load(self.root).iter_records("cell")]
            code, env = 0, {"ok": True, "result": {"schema": "mg.corpus.records/1", "count": len(recs), "records": recs}}
        else:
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
        if args[:2] == ["entry", "analyze"]:
            args += ["--root", str(self.root)]
            self.write_index()
        code, env = tool(self.dev_bin, *args)
        self.envelopes.append((code, env))
        if code == 0 and args[:2] == ["entry", "analyze"]:
            for x in env["result"]["exclusions"]:
                self.sim.exclude(x["unit"], x["reason"])
        return code, env


def pair_run(old, dev_bin, files=None, mutate=None, keep=False, **kw):
    out = []
    for side in ("old", "new"):
        tmp = Path(tempfile.mkdtemp(prefix=f"r7_e58_{side}_"))
        try:
            sim = S(tmp, OLDTEST.corpus_files() if files is None else files, **kw)
            rec = None
            try:
                if side == "old":
                    res = old.analyze(sim)
                else:
                    rec = Recorder(sim, dev_bin, mutate)
                    res = load(NEW, "e58_steps").analyze(rec)
            except RuntimeError as e:
                res = {"error": str(e)}
            got = {f: (sim.out_dir / f).read_bytes() if (sim.out_dir / f).is_file() else None for f in FILES}
            out.append((res, sim, rec, got, tmp if keep else None))
        finally:
            if not keep or side == "old":  # the caller of keep=True looks at the new side only (MG-4426)
                cleanup_temp(tmp)
    return out[0], out[1]


def strip(res):
    r = copy.deepcopy(res)
    r.pop("overrides", None)
    return json.dumps(r, sort_keys=True)


def norm(args, sim):
    return [str(Path("<tmp>") / Path(a).name) if a.endswith(".mid") else a.replace(str(sim.root), "<root>") for a in args]


def same(c, name, old, new):
    (ro, so, _, fo, _), (rn, sn, rec, fn, _) = old, new
    c.expect(strip(ro) == strip(rn), f"P {name}: result identical: old {strip(ro)[:300]} new {strip(rn)[:300]}")
    c.expect(so.excluded == sn.excluded, f"P {name}: exclusions identical {so.excluded[:3]} {sn.excluded[:3]}")
    c.expect(so.checks == rec.checks, f"P {name}: check lines identical {so.checks} {rec.checks}")
    a = [norm(x, so) for x in so.calls]
    b = [norm(x, sn) for x in rec.argv if x[:2] != ["corpus", "read"]]
    c.expect(a == b, f"P {name}: studio argv sequence identical ({len(a)} vs {len(b)})")
    for f in FILES:
        c.expect(fo[f] == fn[f], f"P {name}: {f} bytes identical ({fo[f] is None} {fn[f] is None})")
    return rn


def p_cases(c, old, dev_bin):
    rn = same(c, "every plan identical", *pair_run(old, dev_bin))
    c.expect(rn.get("outcome") == "support" and rn["primary"]["n_units"] == 4 and "p_raw" not in rn["primary"],
             f"P support: {rn.get('outcome')}")
    o, n = pair_run(old, dev_bin, drift={"claude-direct-mgl_P001_2026"})
    rn = same(c, "CADENCE drift", o, n)
    c.expect(rn["primary"]["by_cause"] == {"a": 1, "b": 0}, f"P CADENCE drift: cause (a) {rn['primary']}")
    same(c, "ENERGY drift", *pair_run(old, dev_bin, drift={"claude-direct-mgl_P002_2026"}))
    rn = same(c, "unexplained drift", *pair_run(old, dev_bin, drift={"claude-tools_P001_7"}))
    c.expect(rn.get("outcome") == "contrary", f"P unexplained: contrary {rn.get('reason')}")
    src = {corpus.SOURCES_FILE: OLDTEST.corpus_files()[corpus.SOURCES_FILE]}
    o, n = pair_run(old, dev_bin, files=src)
    rn = same(c, "recorded sources absent", o, n)
    c.expect(rn.get("outcome") == "not_estimable" and not n[2].argv, "P absent sources: not_estimable, no studio call")
    rn = same(c, "crashed realisation", *pair_run(old, dev_bin, crash=("local-llm-tools_P003_2026", 2026)))
    c.expect(rn.get("outcome") == "not_estimable", f"P crash: not_estimable {rn.get('reason')}")
    rn = same(c, "refused realisation", *pair_run(old, dev_bin, refuse=("claude-tools_P001_7", 7)))
    c.expect(any(x["status"] == "refused:exit 2" for x in rn.get("coverage", [])), "P refused: status refused:exit 2")
    o, n = pair_run(old, dev_bin, fail=("metrics", "adherence"))
    rn = same(c, "failing metrics and adherence", o, n)
    fun = json.loads(n[3]["funnel.json"])
    c.expect(fun["claude-tools"]["cells"] == 2 and fun["claude-tools"]["status"] == {"failed": 1, "ok": 1},
             f"T019 funnel counts every cell, failed ones included: {fun['claude-tools']}")


def mutating(pred, change):
    def mutate(n, args, data):
        if data and pred(args):
            env = json.loads(data)
            change(env)
            return json.dumps(env).encode("utf-8")
        return data
    return mutate


def condition_cases(c, old, dev_bin):
    for name, cmd, change, key in (
            ("snapshot sha256", "snapshot", lambda e: e["result"]["output"].pop("sha256"), "sha256"),
            ("snapshot written", "snapshot", lambda e: e["result"]["output"].pop("written"), "written"),
            ("metrics values", "metrics", lambda e: e["result"].pop("values"), "values"),
            ("adherence score_vs_plan", "adherence", lambda e: e["result"].pop("score_vs_plan"), "score_vs_plan")):
        _, (rn, _, rec, _, _) = pair_run(old, dev_bin, mutate=mutating(lambda a, cmd=cmd: a[0] == cmd, change))
        code, env = rec.envelopes[-1]
        c.expect(code == 5 and env["error"]["code"] == "entry.validation.missing_key" and key in env["error"]["message"]
                 and "recorded/call-" in env["error"]["message"],
                 f"condition 10: missing {name} exits 5 naming key and file: {code} {env and env.get('error')}")
    _, (rn, sim, rec, _, tmp) = pair_run(old, dev_bin, keep=True)
    try:
        out = sim.out_dir

        def analyze(mode="dry", *extra):
            return tool(dev_bin, "entry", "analyze", "--entry", "E58", "--run", out, "--mode", mode, "--root", sim.root,
                        *extra)
        target = 3  # a metrics call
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
        ov = out.parent / "overrides.json"
        ov.write_text(json.dumps({"N_SEEDS": 1}), encoding="utf-8")
        code, env = analyze("dry", "--test-overrides", ov)
        c.expect(code != 0, f"no E58 constant is overridable (N_SEEDS refused): {code} {env and env.get('error')}")
        registered_cases(c, dev_bin, "E58", out, sim.root)
        code, env = tool(dev_bin, "entry", "analyze", "--entry", "E58", "--run", out, "--mode", "dry")
        c.expect(code == 2 and env["error"]["code"] == "entry.usage.root_required", "--root is required for E58")
        lines = [dict(x) for x in rec.lines]
        snap = next(x for x in lines if x["argv"][2] == "snapshot")
        p = out / snap["path"]
        env = json.loads(p.read_bytes())
        env["result"]["output"]["sha256"] = "f" * 64
        data = json.dumps(env).encode("utf-8")
        p.write_bytes(data)
        snap["sha256"] = hashlib.sha256(data).hexdigest()
        rec.write_index(lines)
        bad = analyze()[1]["result"]["result"]
        c.expect(strip(good) != strip(bad) and bad["primary"]["mismatches"] == 1,
                 "planted differing case: a changed recorded SMF hash is detected as a drift")
    finally:
        cleanup_temp(tmp)


def registered_cases(c, dev_bin, eid, out, root):
    """T017: test overrides in registered mode exit 7 entry.refused.overrides_registered (the empty set too, since
    E58 has no overridable constant), and `entry check-result` rejects a registered result carrying overrides (2 of 2
    planted: mode registered, of_record true; a dry result with overrides is the control)."""
    ov = out.parent / "empty-overrides.json"
    ov.write_text("{}", encoding="utf-8")
    code, env = tool(dev_bin, "entry", "analyze", "--entry", eid, "--run", out, "--mode", "registered", "--root", root,
                     "--test-overrides", ov)
    c.expect(code == 7 and env["error"]["code"] == "entry.refused.overrides_registered",
             f"T017: test overrides in registered mode exit 7: {code} {env and env.get('error')}")
    for name, doc, want in (("registered", {"mode": "registered", "of_record": False}, 5),
                            ("of record", {"mode": "dry", "of_record": True}, 5),
                            ("dry control", {"mode": "dry", "of_record": False}, 0)):
        res = out.parent / "check-result.json"
        res.write_text(json.dumps(dict(doc, entry=eid, outcome="support", overrides={"X": 1})), encoding="utf-8")
        code, env = tool(dev_bin, "entry", "check-result", res)
        ok = code == want and (want == 0 or env["error"]["code"] == "entry.validation.overrides_registered")
        c.expect(ok, f"T017: check-result on a {name} result with overrides exits {want}: {code}")


def raising_case(c, old_path, dev_bin):
    """T015 (R8, condition 5): a planted raising statistic. The old side: the per-cell variance split (pvar) raises
    ZeroDivisionError on the old test's corpus. The new side: `entry analyze` with
    the R8 test-mode throw hook (`__raise`) through the runner's real Context.evidence. Both give Run's record not_run "analysis_error: ZeroDivisionError"."""
    import entry_sim
    old = load(old_path, "e58_oracle_raise")
    old.pvar = lambda v: 1 / 0  # the variance split of the old analysis raises
    tmp = Path(tempfile.mkdtemp(prefix="r7_e58_raise_"))
    try:
        (tmp / "old").mkdir()
        sim = S(tmp / "old", OLDTEST.corpus_files())
        rec_old = entry_sim.raised_record(lambda: old.analyze(sim))
        exits, rec_new = entry_sim.planted_raise("E58", dev_bin, tmp / "new")
        c.expect(rec_old == "analysis_error: ZeroDivisionError" and rec_new == rec_old and exits == [1],
                 f"T015 raising: same not_run record old {rec_old} new {rec_new} (analysis exits {exits})")
    finally:
        cleanup_temp(tmp)


def describe_cases(c, old, dev_bin):
    code, e = tool(dev_bin, "entry", "describe", "--entry", "E58")
    k = {n: v["value"] for n, v in e["result"]["constants"].items()}
    want = {"GRAMMAR": old.GRAMMAR, "N_SEEDS": old.N_SEEDS, "CAUSES": {a: list(b) for a, b in old.CAUSES.items()},
            "NOT_TESTABLE": old.NOT_TESTABLE, "LLM_ARMS": list(corpus.LLM_ARMS)}
    for name, v in want.items():
        c.expect(k.get(name) == v, f"describe: {name} equals the old constant ({k.get(name)} vs {v})")
    c.expect(not [n for n, v in e["result"]["constants"].items() if v["overridable"]], "describe: no overridable constant")
    c.expect(e["result"]["deviations"] == old.DEVIATIONS, "describe: the three method notes verbatim")


def dry_runs(c, old_path, dev_bin):
    """Old and new through the runner on a planted corpus (plans A and F with a dev song text), real binaries."""
    pop = (EP.REPO / "tests/fixtures/mgl/genres/pop.mgl").read_bytes().replace(b"\r\n", b"\n").decode("utf-8")
    plans = {k: (v[0], v[1], v[2], v[3], v[4], pop if v[5] else None) for k, v in OLDTEST.PLANS.items() if k in "AF"}
    base = {"scripts/experiments/corpus.py": None, OLDTEST.GRAMMAR: None, "scripts/experiments/prompt_attributes.json": None}
    base.update({k: v.encode("utf-8") for k, v in OLDTEST.corpus_files(plans, lambda t, s: b"recorded elsewhere").items()})
    runs = {}
    for side, extra in (("old", {"scripts/experiments/e58/analysis.py": old_path.read_text(encoding="utf-8")}), ("new", {})):
        with EP.EntryRoot("E58", dict(base, **extra)) as p:
            r, res = p.run(dev_bin=dev_bin, timeout=1500)
            if CAPTURE and side == "new":
                CAP.harvest("", p.out, [p.root, p.tmp, Path(dev_bin), EP.REPO, Path(tempfile.gettempdir())])
            got = {f: (p.out / f).read_bytes() if (p.out / f).is_file() else None for f in FILES}
            calls = [x["args"] for x in p.attempts() if x.get("kind") == "call"]
            runs[side] = (res, got, calls, r)
    (ro, fo, ko, _), (rn, fn, kn, r_new) = runs["old"], runs["new"]
    c.expect(ro is not None and rn is not None and strip(ro) == strip(rn),
             f"dry run: old and new results identical: {str(ro)[:300]} {str(rn)[:300]} {r_new.stderr[-500:]}")
    c.expect(all(fo[f] == fn[f] and fo[f] is not None for f in FILES), "dry run: the four run files byte-identical")
    c.expect(len(kn) == len(ko) + 1, f"dry run: the old studio calls plus the declared corpus read ({len(ko)} vs {len(kn)})")


def capture(old_path, dev_bin):
    """T020: the real replies of the new side's dry run."""
    if CAP.folder.exists():
        shutil.rmtree(CAP.folder)
    c = EP.Checks("capture")
    dry_runs(c, old_path, dev_bin)
    CAP.write_manifest("real studio outputs on development inputs (slot Release build, offline): the replies of the "
                       "E58 dry run on the old test's planted corpus with a development plan (test_e58_entry.py "
                       "--capture); "
                       "absolute folders replaced by <capture>; calls.json names each file's argv and exit")


def source_problems(text):
    lines = text.count("\n")
    banned = ("import stats", "import math", "import re\n", "import hashlib", "corpus.load", "def words",
              "def variance_split", "def pvar", "def adherence_share", "funnel", "sha256(")
    return ([] if 50 <= lines <= 120 else [f"{lines} lines"]) + [b for b in banned if b in text.split('"""', 2)[-1]]


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r7_equiv_e58")
    old_path = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e58" / "analysis.py"
    old = load(old_path, "e58_oracle")
    text = NEW.read_text(encoding="utf-8")
    c.expect(source_problems(text) == [], f"step list 50-120 lines, no loader, hashing or statistics: {source_problems(text)}")
    c.expect(source_problems(text + "\ndef pvar(x):\n    pass\n") == ["def pvar"], "source scan catches a planted function")
    if CAPTURE:  # rewrite the real captures (dry run, plus the calls it does not make), then the manifest
        capture(old_path, a.dev_bin)
        return c.done()
    CAP.check(c, "E58", "", KEYS)
    CAP.check_planted(c, "E58", "", KEYS)
    describe_cases(c, old, a.dev_bin)
    p_cases(c, old, a.dev_bin)
    condition_cases(c, old, a.dev_bin)
    raising_case(c, old_path, a.dev_bin)
    if (Path(a.dev_bin) / ("midigenesis_ws.exe" if os.name == "nt" else "midigenesis_ws")).is_file():
        dry_runs(c, old_path, a.dev_bin)
    else:
        print("skip: the dry run needs midigenesis_ws beside mg_evidence")
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
