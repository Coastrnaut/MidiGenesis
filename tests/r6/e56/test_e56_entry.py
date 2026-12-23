"""research.r7_equiv_e56 (MG-944): the E56 step list plus `mg_evidence entry analyze --entry E56` against the old
analysis (the oracle export of scripts/experiments/e56 at the pre-migration revision, MG_R7_ORACLE).

P: every case of the old test (tests/r6/e56/test_e56.py: the synthetic 30-prompt corpus in the MG-286 cell schema with
X8-shaped Claude arms, A4 cells sharing the direct plans and a local plan whose sha256 differs from its cell, read with
the real attribute sidecar; a wrong realised key, a count differing from X8, a refused and a crashed realisation,
recorded sources absent) plus a crashed A4 refinement, run twice on identical simulators over planted roots: the oracle
in process, and the new step list with the simulator's answers recorded as MG-909 files and graded by `mg_evidence
entry analyze`. The declared `corpus read` is answered with the R6-220 loader's records of the same root (what the old
analysis read). Results, exclusion records, check lines, the studio argv sequence (temp folder and root normalised),
the brief bytes passed to adherence and the bytes of cells.json, arms.json and x8.json must be identical. Also: the
source scan, describe (every old constant and the three notes; none overridable), condition 9/10, the MG-909 refusals,
an extra and a reordered call, the required --root, one planted differing case, and, when the slot has
midigenesis_ws, the real-binary dry run of old and new through the runner on a two-cell planted corpus. Offline only,
zero provider calls, never the holdout.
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
import run_experiment as RX  # noqa: E402

NEW = EP.REPO / "scripts" / "experiments" / "e56" / "analysis.py"
# T020 (condition 9): real studio captures of the dry run (development plan, slot build, offline) under
# tests/evidence/entries/e56/ with a sha256 manifest, written with --capture (never by ctest); every studio key
# e56.cpp reads must be in one of them (EP.Captures).
CAP = EP.Captures(HERE.parents[1] / "evidence" / "entries" / "e56")
CAPTURE = "--capture" in sys.argv
KEYS = [("corpus-read", "records.*.id"), ("corpus-read", "records.*.arm"), ("corpus-read", "records.*.prompt"),
        ("corpus-read", "records.*.plan_file"), ("corpus-read", "records.*.seed"), ("corpus-read", "records.*.provider"),
        ("corpus-read", "records.*.label"), ("corpus-read", "records.*.shares_plan_with"), ("snapshot", "output.written"), ("adherence", "plan_vs_brief.tempo.pass"),
        ("adherence", "plan_vs_brief.metre.pass"), ("adherence", "realised_key.key"), ("adherence", "declared_key"),
        ("lab-critique-loop", "refinement")]
FILES = ("cells.json", "arms.json", "x8.json")


def load(path, name):
    spec = importlib.util.spec_from_file_location(name, path)
    mod = importlib.util.module_from_spec(spec)
    sys.path.insert(0, str(Path(path).parent))
    spec.loader.exec_module(mod)
    return mod


os.environ.setdefault("MG_R7_ORACLE", "")
OLDTEST = load(HERE / "test_e56.py", "e56_old_test")  # Sim, corpus_files, default_cells (the old synthetic corpus)


class S(OLDTEST.Sim):
    """The old simulator: snapshot results carry `output.sha256` and `output.written` as the real command's do
    (studio_core.cpp snapshot output object); check lines and the brief bytes recorded; `a4_crash` names A4 song
    stems whose refinement crashes."""

    def __init__(self, tmp, files, a4_crash=(), **kw):
        super().__init__(tmp, files, **kw)
        self.checks, self.briefs, self.a4_crash = [], [], set(a4_crash)

    def check(self, *a):
        self.checks.append(a)

    def studio(self, config, program, args, **kw):
        if args[0] == "adherence":
            self.briefs.append(Path(args[args.index("--brief") + 1]).read_bytes())
        if args[:2] == ["lab", "critique-loop"] and Path(args[args.index("--song") + 1]).stem in self.a4_crash:
            self.calls.append(list(args))
            return None, None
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
        self.run_id, self.fallback_active, self.mode = "r7-e56", False, "dry"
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




def pair_run(old, dev_bin, cells=None, files=None, mutate=None, keep=False, **kw):
    out = []
    for side in ("old", "new"):
        tmp = Path(tempfile.mkdtemp(prefix=f"r7_e56_{side}_"))
        try:
            sim = S(tmp, OLDTEST.corpus_files(cells or OLDTEST.default_cells()) if files is None else files, **kw)
            rec = None
            try:
                if side == "old":
                    res = old.analyze(sim)
                else:
                    rec = Recorder(sim, dev_bin, mutate)
                    res = load(NEW, "e56_steps").analyze(rec)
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
    return [str(Path("<tmp>") / Path(a).name) if a.endswith((".mid", ".json")) and not a.startswith(str(sim.root / "ev"))
            else a.replace(str(sim.root), "<root>") for a in args]


def same(c, name, old, new):
    (ro, so, _, fo, _), (rn, sn, rec, fn, _) = old, new
    c.expect(strip(ro) == strip(rn), f"P {name}: result identical: old {strip(ro)[:300]} new {strip(rn)[:300]}")
    c.expect(so.excluded == sn.excluded, f"P {name}: exclusions identical {so.excluded[:3]} {sn.excluded[:3]}")
    c.expect(so.checks == rec.checks, f"P {name}: check lines identical {so.checks} {rec.checks}")
    a = [norm(x, so) for x in so.calls]
    b = [norm(x, sn) for x in rec.argv if x[:2] != ["corpus", "read"]]
    c.expect(a == b, f"P {name}: studio argv sequence identical ({len(a)} vs {len(b)}) {a[:2]} {b[:2]}")
    c.expect(so.briefs == sn.briefs, f"P {name}: brief bytes identical ({len(so.briefs)} vs {len(sn.briefs)})")
    for f in FILES:
        c.expect(fo[f] == fn[f], f"P {name}: {f} bytes identical ({fo[f] is None} {fn[f] is None})")
    return rn


def p_cases(c, old, dev_bin):
    rn = same(c, "X8-shaped corpus", *pair_run(old, dev_bin))
    c.expect(rn.get("outcome") == "support" and rn["primary"]["n_units"] == 30 and "p_raw" not in rn["primary"],
             f"P support: {rn.get('outcome')} {rn.get('reason')}")
    same(c, "wrong realised key", *pair_run(old, dev_bin, wrong_key={"claude-tools_P001_2026"}))
    cells = [x if (x[1], x[2]) != ("claude-tools", "P005") else x[:4] + ("failed", None, None)
             for x in OLDTEST.default_cells()]
    rn = same(c, "count differing from X8", *pair_run(old, dev_bin, cells=cells))
    c.expect(rn.get("outcome") == "contrary" and "X8 30, observed 29" in rn.get("reason", ""), f"P contrary: {rn.get('reason')}")
    same(c, "refused realisation", *pair_run(old, dev_bin, refuse={"local-llm-tools_P002_99"}))
    rn = same(c, "crashed realisation", *pair_run(old, dev_bin, crash={"claude-tools_P010_2026"}))
    c.expect(rn.get("outcome") == "not_estimable", f"P crash: not_estimable {rn.get('reason')}")
    rn = same(c, "crashed A4 refinement", *pair_run(old, dev_bin, a4_crash={"claude-direct-mgl_P001_2026"}))
    c.expect(rn.get("outcome") == "not_estimable" and "1 cell(s)" in rn.get("reason", ""), f"P A4 crash: {rn.get('reason')}")
    src = {corpus.SOURCES_FILE:
           OLDTEST.corpus_files(OLDTEST.default_cells())[corpus.SOURCES_FILE]}
    o, n = pair_run(old, dev_bin, files=src)
    rn = same(c, "recorded sources absent", o, n)
    c.expect(rn.get("outcome") == "not_estimable" and not n[2].argv, "P absent sources: not_estimable, no studio call")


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
            ("snapshot written", "snapshot", lambda e: e["result"]["output"].pop("written"), "written"),
            ("adherence plan_vs_brief", "adherence", lambda e: e["result"].pop("plan_vs_brief"), "plan_vs_brief"),
            ("adherence tempo pass", "adherence", lambda e: e["result"]["plan_vs_brief"]["tempo"].pop("pass"), "pass"),
            ("adherence realised_key.key", "adherence", lambda e: e["result"]["realised_key"].pop("key"), "key"),
            ("adherence declared_key", "adherence", lambda e: e["result"].pop("declared_key"), "declared_key"),
            ("critique-loop refinement", "lab", lambda e: e["result"].pop("refinement"), "refinement")):
        _, (rn, _, rec, _, _) = pair_run(old, dev_bin, mutate=mutating(lambda a, cmd=cmd: a[0] == cmd, change))
        code, env = rec.envelopes[-1]
        c.expect(code == 5 and env["error"]["code"] == "entry.validation.missing_key" and key in env["error"]["message"]
                 and "recorded/call-" in env["error"]["message"],
                 f"condition 10: missing {name} exits 5 naming key and file: {code} {env and env.get('error')}")
    _, (rn, sim, rec, _, tmp) = pair_run(old, dev_bin, keep=True)
    try:
        out = sim.out_dir

        def analyze(mode="dry", *extra):
            return tool(dev_bin, "entry", "analyze", "--entry", "E56", "--run", out, "--mode", mode, "--root", sim.root,
                        *extra)
        target = 3  # an adherence call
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
        swapped = [steps["calls"][0], steps["calls"][2], steps["calls"][1]] + steps["calls"][3:]
        (out / "steps.json").write_text(json.dumps(dict(steps, calls=swapped)), encoding="utf-8")
        code, env = analyze()
        c.expect(code == 5 and env["error"]["code"] == "entry.validation.steps", f"reordered calls refused: {code}")
        (out / "steps.json").write_text(json.dumps(steps), encoding="utf-8")
        ov = out.parent / "overrides.json"
        ov.write_text(json.dumps({"X8_SEED": 1}), encoding="utf-8")
        code, env = analyze("dry", "--test-overrides", ov)
        c.expect(code != 0, f"no E56 constant is overridable (X8_SEED refused): {code} {env and env.get('error')}")
        registered_cases(c, dev_bin, "E56", out, sim.root)
        code, env = tool(dev_bin, "entry", "analyze", "--entry", "E56", "--run", out, "--mode", "dry")
        c.expect(code == 2 and env["error"]["code"] == "entry.usage.root_required", "--root is required for E56")
        lines = [dict(x) for x in rec.lines]
        adh = next(x for x in lines if x["argv"][2] == "adherence")
        p = out / adh["path"]
        env = json.loads(p.read_bytes())
        env["result"]["realised_key"]["key"] = "C# major"
        data = json.dumps(env).encode("utf-8")
        p.write_bytes(data)
        adh["sha256"] = hashlib.sha256(data).hexdigest()
        rec.write_index(lines)
        bad = analyze()[1]["result"]["result"]
        c.expect(strip(good) != strip(bad) and bad["secondary"]["arms"]["claude-direct-mgl"]["attributes"]["key"]["met"]
                 == good["secondary"]["arms"]["claude-direct-mgl"]["attributes"]["key"]["met"] - 1,
                 "planted differing case: a changed recorded realised key fails that cell's key")
    finally:
        cleanup_temp(tmp)


def registered_cases(c, dev_bin, eid, out, root):
    """T017: test overrides in registered mode exit 7 entry.refused.overrides_registered (the empty set too, since
    E56 has no overridable constant), and `entry check-result` rejects a registered result carrying overrides (2 of 2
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
    """T015 (R8, condition 5): a planted raising statistic. The old side: the Hodges-Lehmann shift
    (stats.hodges_lehmann) raises ZeroDivisionError on the old test's corpus. The new side: `entry analyze` with
    the R8 test-mode throw hook (`__raise`) through the runner's real Context.evidence. Both give Run's record not_run "analysis_error: ZeroDivisionError"."""
    import entry_sim
    old = load(old_path, "e56_oracle_raise")
    old.stats = entry_sim.stats_raising(old.stats, "hodges_lehmann")
    tmp = Path(tempfile.mkdtemp(prefix="r7_e56_raise_"))
    try:
        (tmp / "old").mkdir()
        sim = S(tmp / "old", OLDTEST.corpus_files(OLDTEST.default_cells()))
        rec_old = entry_sim.raised_record(lambda: old.analyze(sim))
        exits, rec_new = entry_sim.planted_raise("E56", dev_bin, tmp / "new")
        c.expect(rec_old == "analysis_error: ZeroDivisionError" and rec_new == rec_old and exits == [1],
                 f"T015 raising: same not_run record old {rec_old} new {rec_new} (analysis exits {exits})")
    finally:
        cleanup_temp(tmp)


def describe_cases(c, old, dev_bin):
    code, e = tool(dev_bin, "entry", "describe", "--entry", "E56")
    k = {n: v["value"] for n, v in e["result"]["constants"].items()}
    want = {"FIELDS": list(old.FIELDS), "PAIRINGS": [list(p) for p in old.PAIRINGS], "X8_SEED": old.X8_SEED,
            "X8_ACCEPTED": {a: list(b) for a, b in old.X8_ACCEPTED.items()}, "LLM_ARMS": list(corpus.LLM_ARMS),
            "TUNING_SIDECAR": corpus.TUNING_SIDECAR}
    for name, v in want.items():
        c.expect(k.get(name) == v, f"describe: {name} equals the old constant ({k.get(name)} vs {v})")
    c.expect(not [n for n, v in e["result"]["constants"].items() if v["overridable"]], "describe: no overridable constant")
    c.expect(e["result"]["deviations"] == old.DEVIATIONS, "describe: the three method notes verbatim")


def dry_runs(c, old_path, dev_bin):
    """Old and new through the runner on the old test's two-cell planted corpus (a dev plan), real binaries."""
    pop = (EP.REPO / "tests/fixtures/mgl/genres/pop.mgl").read_bytes().replace(b"\r\n", b"\n").decode("utf-8")
    cells = [(OLDTEST.CLA, "claude-direct-mgl", "P001", 2026, "ok", pop, None),
             (OLDTEST.CLA, "claude-tools", "P001", 2026, "failed", None, None)]
    base = {"scripts/experiments/corpus.py": None, corpus.TUNING_SIDECAR: None}
    base.update({k: v.encode("utf-8") for k, v in OLDTEST.corpus_files(cells).items()})
    runs = {}
    for side, extra in (("old", {"scripts/experiments/e56/analysis.py": old_path.read_text(encoding="utf-8")}), ("new", {})):
        with EP.EntryRoot("E56", dict(base, **extra)) as p:
            r, res = p.run(dev_bin=dev_bin, timeout=1500)
            if CAPTURE and side == "new":
                CAP.harvest("", p.out, [p.root, p.tmp, Path(dev_bin), EP.REPO, Path(tempfile.gettempdir())])
            got = {f: (p.out / f).read_bytes() if (p.out / f).is_file() else None for f in FILES}
            calls = [x["args"] for x in p.attempts() if x.get("kind") == "call"]
            runs[side] = (res, got, calls, r)
    (ro, fo, ko, _), (rn, fn, kn, r_new) = runs["old"], runs["new"]
    c.expect(ro is not None and rn is not None and strip(ro) == strip(rn),
             f"dry run: old and new results identical: {str(ro)[:300]} {str(rn)[:300]} {r_new.stderr[-500:]}")
    c.expect(all(fo[f] == fn[f] and fo[f] is not None for f in FILES), "dry run: the three run files byte-identical")
    c.expect(len(kn) == len(ko) + 1, f"dry run: the old studio calls plus the declared corpus read ({len(ko)} vs {len(kn)})")


def capture(old_path, dev_bin):
    """T020: the real replies of the new side's dry run and the A4 critique loop on a development song."""
    if CAP.folder.exists():
        shutil.rmtree(CAP.folder)
    c = EP.Checks("capture")
    dry_runs(c, old_path, dev_bin)
    pop = EP.REPO / "tests/fixtures/mgl/genres/pop.mgl"  # the A4 refinement, not reached by the two-cell corpus
    CAP.direct("", dev_bin, "lab-critique-loop", ["lab", "critique-loop", "--song", pop, "--compile-seed", 2026,
                                                   "--seed", 2026, "--mode", "a1"], [EP.REPO, Path(dev_bin)])
    CAP.write_manifest("real studio outputs on development inputs (slot Release build, offline): the replies of the "
                       "E56 dry run on the old test's planted corpus with a development plan (test_e56_entry.py "
                       "--capture) plus `lab critique-loop --mode a1` on a development song; "
                       "absolute folders replaced by <capture>; calls.json names each file's argv and exit")


def source_problems(text):
    lines = text.count("\n")
    banned = ("import stats", "import math", "import re\n", "import hashlib", "corpus.load", "brief_targets",
              "key_met", "def verdicts", "def passes", "def pairing", "def prompt_means", "hodges")
    return ([] if 50 <= lines <= 120 else [f"{lines} lines"]) + [b for b in banned if b in text.split('"""', 2)[-1]]


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r7_equiv_e56")
    old_path = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e56" / "analysis.py"
    old = load(old_path, "e56_oracle")
    text = NEW.read_text(encoding="utf-8")
    c.expect(source_problems(text) == [], f"step list 50-120 lines, no loader, verdicts or statistics: {source_problems(text)}")
    c.expect(source_problems(text + "\ndef pairing(a, b):\n    pass\n") == ["def pairing"],
             "source scan catches a planted function")
    if CAPTURE:  # rewrite the real captures (dry run, plus the calls it does not make), then the manifest
        capture(old_path, a.dev_bin)
        return c.done()
    CAP.check(c, "E56", "", KEYS)
    CAP.check_planted(c, "E56", "", KEYS)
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
