"""research.r7_equiv_e04 (MG-943): the E04 step list plus `mg_evidence entry analyze --entry E04` against the old
analysis (the oracle export of scripts/experiments/e04 at main 99dda71f1, chore C36 included, MG_R7_ORACLE).

P: every simulated studio case of the old test (tests/r6/e04/test_e04.py: found with noisy songs, all found (limit p),
a missed type, three missed types (contrary), a missing command, the related-pair flag, a crash, refused plantings
(C36 listing and sensitivity), a crash on the same cases, source c through the loader with flagged negatives) plus no
accepted MG-286 plan and one song only, run twice on identical simulators over one planted root (research S10: dev
songs from tests/fixtures/mgl/genres placed as main-01..24, the planted seed fixture, the genre folder; never the 24
R6-004 songs): the oracle in process, and the new step list with the answers recorded as MG-909 files and graded by
`mg_evidence entry analyze`. Results (minus the test `overrides` block), exclusion records, check lines, the studio
argv sequence (the new side's declared `corpus read` call aside) and the bytes of cases.json and every file under
cases/ must be identical. Also: the source scan, describe (every old constant; BRIEFS, USE_TRANSFORMS, LEVELS and
RESAMPLES overridable), condition 9/10 (a missing required key exits 5 naming key and file; omitted optional keys keep
the old defaults), the MG-909 refusals, an extra and a reordered call, registered-mode refusal, one planted differing
case and, when the slot has midigenesis_ws, the bounded real-binary dry run (2 songs x 2 transforms x 2 levels) of old
and new through the runner. Offline only, never registered, never the holdout.
"""
import contextlib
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
from types import SimpleNamespace

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[0] / "runner"))
import entry_plant as EP  # noqa: E402
from tmpclean import cleanup_temp  # noqa: E402
sys.path.insert(0, str(EP.REPO / "scripts" / "experiments"))
import corpus  # noqa: E402
import freeze  # noqa: E402
import run_experiment as RX  # noqa: E402

NEW = EP.REPO / "scripts" / "experiments" / "e04" / "analysis.py"
DEV_SONGS = ("pop.mgl", "rock.mgl", "trap.mgl")  # tests/fixtures/mgl/genres: dev songs, never the 24 R6-004 songs
MISSING = [".autonomy/evidence/mg286/claude", ".autonomy/evidence/mg286/qwen"]  # a planted absent-sources list
RES = 200  # as the old test bounds its simulated runs; the new side gets the same value as a test override
NARROW = (["main-02", "main-13"], ["transpose", "fragment"], [1, 2])


def load(path, name):
    spec = importlib.util.spec_from_file_location(name, path)
    mod = importlib.util.module_from_spec(spec)
    sys.path.insert(0, str(Path(path).parent))
    spec.loader.exec_module(mod)
    return mod


OLDTEST = load(HERE / "test_e04.py", "e04_old_test")  # Sim (the old simulated studio)


class S(OLDTEST.Sim):
    """The old simulator on the planted root, recording check lines; `drop` omits optional keys, `labels_drop` a
    required labels key (both sides see the same answers)."""

    def __init__(self, out, root, drop=(), labels_drop=None, **kw):
        super().__init__(out, **kw)
        self.root, self.checks, self.drop, self.labels_drop = root, [], drop, labels_drop

    def check(self, *a):
        self.checks.append(a)

    def studio(self, config, program, args, request=None, timeout=300):
        code, env = super().studio(config, program, args, request, timeout)
        res = (env or {}).get("result") or {}
        if "max_overlap" in self.drop and args[0] == "screen":
            res.pop("max_overlap", None)
        if "score" in self.drop and args[:2] == ["lab", "detect"]:
            for m in res.get("matches") or []:
                m.pop("score", None)
        if self.labels_drop and args[:2] == ["lab", "plant"] and code == 0:
            p = Path(args[args.index("--labels-out") + 1])
            doc = json.loads(p.read_text(encoding="utf-8"))
            for o in doc["occurrences"]:
                o.pop(self.labels_drop, None)
            p.write_text(json.dumps(doc), encoding="utf-8")
        return code, env


def tool(dev_bin, *args):
    r = subprocess.run([str(Path(dev_bin) / ("mg_evidence.exe" if os.name == "nt" else "mg_evidence")), *map(str, args), "--json"], capture_output=True,
                       timeout=900)
    return r.returncode, (json.loads(r.stdout) if r.stdout.strip() else None)


class Recorder:
    """The runner context for the new step list: studio calls answered by the old simulator (the declared `corpus read`
    by the planted records) and recorded as MG-909 files; `ctx.evidence` through the slot's mg_evidence."""

    def __init__(self, sim, dev_bin, overrides, records, mutate=None):
        self.sim, self.dev_bin, self.mutate, self.records = sim, dev_bin, mutate, records
        self.root, self.out_dir, self.bin_dirs = sim.root, sim.out_dir, {"release": dev_bin}
        self.run_id, self.seeds, self.fallback_active, self.mode = "r7-e04", [20261203], False, "dry"
        self.calls, self.lines, self.argv, self.checks, self.envelopes = 0, [], [], [], []
        self.overrides = self.out_dir.parent / "overrides.json"
        self.overrides.write_text(json.dumps(overrides), encoding="utf-8")
        (self.out_dir / "recorded").mkdir(parents=True, exist_ok=True)

    def check(self, *a):
        self.checks.append(a)

    def studio(self, config, program, args, **_):
        if list(args[:2]) == ["corpus", "read"]:
            recs = self.records or []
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


def dev_root(root):
    """The planted root (research S10, E04 D/P): dev songs as main-01..24, the seed fixture, the genre folder."""
    songs = root / "tests" / "fixtures" / "r6" / "main" / "songs"
    songs.mkdir(parents=True, exist_ok=True)
    for i in range(24):
        shutil.copyfile(EP.REPO / "tests/fixtures/mgl/genres" / DEV_SONGS[i % 3], songs / f"main-{i + 1:02d}.mgl")
    for rel in ["tests/fixtures/r6/main/planted-transform-seeds.json"] + \
            [f"tests/fixtures/mgl/genres/{p.name}" for p in sorted((EP.REPO / "tests/fixtures/mgl/genres").glob("*.mgl"))]:
        (root / rel).parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(EP.REPO / rel, root / rel)
    return root


@contextlib.contextmanager
def mg286(missing, records):
    """corpus.missing_local_sources and corpus.load answer the planted lists on both sides (the module is shared)."""
    saved = corpus.missing_local_sources, corpus.load
    corpus.missing_local_sources = lambda root=None, sources_path=None: list(missing)
    corpus.load = lambda root=None, sources_path=None: SimpleNamespace(records=copy.deepcopy(records or []))
    try:
        yield
    finally:
        corpus.missing_local_sources, corpus.load = saved


def tree(out):
    files = {"cases.json": (out / "cases.json").read_bytes() if (out / "cases.json").is_file() else None}
    if (out / "cases").is_dir():
        files.update({p.relative_to(out).as_posix(): p.read_bytes() for p in sorted((out / "cases").rglob("*"))
                      if p.is_file()})
    return files


def pair_run(old, dev_bin, root, missing=MISSING, records=None, narrow=None, mutate=None, keep=False, sim=None, **kw):
    """((old result, old sim, None, files, tmp), (new result, new sim, recorder, files, tmp)) on identical simulators."""
    out = []
    defaults = (old.BRIEFS, old.USE_TRANSFORMS, old.LEVELS)
    overrides = {"RESAMPLES": RES}
    if narrow:
        overrides.update(BRIEFS=narrow[0], USE_TRANSFORMS=narrow[1], LEVELS=narrow[2])
    for side in ("old", "new"):
        tmp = Path(tempfile.mkdtemp(prefix=f"r7_e04_{side}_"))
        try:
            s = (sim or S)(tmp / "run", root, **kw)
            s.out_dir.mkdir(parents=True, exist_ok=True)
            rec = None
            with mg286(missing, records):
                try:
                    if side == "old":
                        if narrow:
                            old.BRIEFS, old.USE_TRANSFORMS, old.LEVELS = list(narrow[0]), list(narrow[1]), list(narrow[2])
                        res = old.analyze(s)
                    else:
                        rec = Recorder(s, dev_bin, overrides, records, mutate)
                        res = load(NEW, "e04_steps").analyze(rec)
                except (RuntimeError, KeyError) as e:
                    res = {"error": f"{type(e).__name__}: {e}"}
                finally:
                    old.BRIEFS, old.USE_TRANSFORMS, old.LEVELS = defaults
            out.append((res, s, rec, tree(s.out_dir), tmp if keep else None))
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
    studio = [a for a in rec.argv if a[:2] != ["corpus", "read"]]
    normn = [[x.replace(str(sn.out_dir), "<out>") for x in a] for a in studio]
    c.expect(norm == normn, f"P {name}: studio argv sequence identical ({len(norm)} vs {len(normn)})")
    c.expect(fo.keys() == fn.keys() and all(fo[k] == fn[k] for k in fo),
             f"P {name}: cases.json and cases/ bytes identical ({len(fo)} vs {len(fn)} files; "
             f"{[k for k in fo if fo.get(k) != fn.get(k)][:3]})")
    return rn


def p_cases(c, old, dev_bin, root):
    rn = same(c, "found, noisy songs", *pair_run(old, dev_bin, root, noisy=("main-05", "main-06")))
    c.expect(rn.get("outcome") == "support" and rn["primary"]["cases"] == 672, f"P found: {rn.get('outcome')}")
    o, n = pair_run(old, dev_bin, root)
    rn = same(c, "all found", o, n)
    # T003 (inputs_read): every labels.json the analysis read is listed with its sha256, inside the run folder
    code, env = n[2].envelopes[-1]
    read = (env or {}).get("result", {}).get("inputs_read") or []
    labels = sorted(k for k in n[3] if k.startswith("cases/") and k.endswith("/labels.json"))
    c.expect(code == 0 and sorted(x["path"] for x in read) == labels and len(read) > 0 and
             all(x["sha256"] == hashlib.sha256(n[3][x["path"]]).hexdigest() for x in read),
             f"T003 inputs_read: the {len(labels)} labels.json files read, each with its sha256 ({len(read)} listed)")
    c.expect("limit p" in rn["primary"].get("note", ""), "T019 limit p: every per-song recall equal")
    c.expect(rn["secondary"]["folds"] == old.folds(), "T019 folds: the old random.Random(20261203) split")
    same(c, "missed type", *pair_run(old, dev_bin, root, miss=("ornament",), noisy=("main-07",)))
    rn = same(c, "three missed types", *pair_run(old, dev_bin, root, miss=("ornament", "fragment", "augment"),
                                                 noisy=("main-07",)))
    c.expect(rn.get("outcome") == "contrary", f"P contrary: {rn.get('outcome')}")
    o, n = pair_run(old, dev_bin, root, catalog=("lab plant", "screen"))
    same(c, "missing command", o, n)
    c.expect(n[2].checks == [("catalog", "missing", "lab detect")], f"P missing command: check line {n[2].checks}")
    rn = same(c, "related flag", *pair_run(old, dev_bin, root, related_flag=True, noisy=("main-05",)))
    fpa = rn["secondary"]["false_positive"]["motif"]["a"]
    c.expect(fpa["primary_view"]["k"] == 0 and fpa["sensitivity_view"]["k"] == 1 and
             [x["id"] for x in rn["secondary"]["related_flags"]] == ["a-main-02-transpose"],
             f"T019 related pairs only in the sensitivity view: {fpa}")
    same(c, "crash", *pair_run(old, dev_bin, root, crash=("main-04-augment-L3",), noisy=("main-05",)))
    refused = ("main-01-ornament-L4", "main-02-ornament-L4")
    o, n = pair_run(old, dev_bin, root, refuse=refused, noisy=("main-05",))
    rn = same(c, "refused plantings", o, n)
    sens = rn["secondary"]["recall_refusals_as_misses"]
    c.expect(sorted(rn["secondary"]["refused_plantings"]) == ["main-01", "main-02"] and sens["refused"] == 2 and
             sens["denominator"] == 672 and rn["primary"]["cases"] == 670 and
             ("main-01-ornament-L4|plant", "refused exit 2 transform.no_source") in n[1].excluded,
             f"T019 refused planting excluded from the primary, named in the exclusions, listed and counted as a miss: {sens}")
    same(c, "crash on the refused cases", *pair_run(old, dev_bin, root, crash=refused, noisy=("main-05",)))
    genres = sorted((root / old.GENRES).glob("*.mgl"))
    recs = [{"id": f"rec-{i}", "source": "mg286-claude", "plan_file": p.relative_to(root).as_posix(),
             "plan_sha256_ok": True} for i, p in enumerate(genres)]
    recs += [{"id": "rec-x", "source": "p1-claude", "plan_file": recs[0]["plan_file"], "plan_sha256_ok": True},
             {"id": "rec-y", "source": "mg286-qwen", "plan_file": recs[0]["plan_file"], "plan_sha256_ok": False}]
    o, n = pair_run(old, dev_bin, root, missing=[], records=recs, noisy=("main-05",), neg_flag=0.3)
    rn = same(c, "source c through the loader", o, n)
    fpc = rn["secondary"]["false_positive"]["motif"]["c"]
    c.expect(fpc["primary_view"]["n"] == 168 and 0 < fpc["primary_view"]["k"] < 168 and
             sum(a[:2] == ["corpus", "read"] for a in n[2].argv) == 1,
             f"P source c: 168 negatives, flagged rate measured, one declared corpus read: {fpc}")
    rn = same(c, "no accepted MG-286 plan", *pair_run(old, dev_bin, root, missing=[], records=recs[-2:], narrow=NARROW))
    c.expect(rn["secondary"]["false_positive"]["motif"]["c"].get("reason") == "no accepted MG-286 plan",
             "P no accepted plan: source c not_estimable with the old reason")
    rn = same(c, "one song", *pair_run(old, dev_bin, root, narrow=(["main-01"], ["transpose"], [1, 2])))
    c.expect(rn.get("outcome") == "not_estimable", f"P one song: not_estimable {rn.get('reason')}")


def mutating(pred, change):
    def mutate(n, args, data):
        if data and pred(args):
            env = json.loads(data)
            change(env)
            return json.dumps(env).encode("utf-8")
        return data
    return mutate


def is_detect(a):
    return a[:2] == ["lab", "detect"]


def condition_cases(c, old, dev_bin, root):
    for name, pred, change, key in (
            ("detect report.occurrences", is_detect, lambda e: e["result"]["report"].pop("occurrences"), "occurrences"),
            ("detect matches", is_detect, lambda e: e["result"].pop("matches"), "matches"),
            ("screen outcome", lambda a: a[0] == "screen", lambda e: e["result"].pop("outcome"), "outcome")):
        _, (rn, _, rec, _, _) = pair_run(old, dev_bin, root, mutate=mutating(pred, change), narrow=NARROW)
        code, env = rec.envelopes[-1]
        c.expect(code == 5 and env["error"]["code"] == "entry.validation.missing_key" and key in env["error"]["message"]
                 and "recorded/call-" in env["error"]["message"],
                 f"condition 10: missing {name} exits 5 naming key and file: {code} {env and env.get('error')}")
    _, (rn, _, rec, _, _) = pair_run(old, dev_bin, root, narrow=NARROW, labels_drop="track")
    code, env = rec.envelopes[-1]
    c.expect(code == 5 and "track" in env["error"]["message"] and "labels.json" in env["error"]["message"],
             f"condition 10: a labels occurrence without track exits 5 naming key and file: {code} {env and env.get('error')}")
    rn = same(c, "omitted optional max_overlap and score", *pair_run(old, dev_bin, root, narrow=NARROW,
                                                                     drop=("max_overlap", "score")))
    c.expect("error" not in rn, f"condition 10: omitted optional keys keep the old defaults: {str(rn)[:200]}")

    _, (rn, sim, rec, _, tmp) = pair_run(old, dev_bin, root, keep=True, narrow=NARROW)
    try:
        out = sim.out_dir

        def analyze(mode="dry", *extra):
            return tool(dev_bin, "entry", "analyze", "--entry", "E04", "--run", out, "--mode", mode, "--root",
                        sim.root, "--test-overrides", rec.overrides, *extra)
        target = 3  # a detect call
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
        code, env = tool(dev_bin, "entry", "analyze", "--entry", "E04", "--run", out, "--mode", "dry")
        c.expect(code == 2 and env["error"]["code"] == "entry.usage.root_required", "--root is required for E04")
        lines = [dict(x) for x in rec.lines]
        det = next(x for x in lines if x["argv"][2:4] == ["lab", "detect"])
        p = out / det["path"]
        env = json.loads(p.read_bytes())
        env["result"]["matches"], env["result"]["report"]["occurrences"] = [], []
        data = json.dumps(env).encode("utf-8")
        p.write_bytes(data)
        det["sha256"] = hashlib.sha256(data).hexdigest()
        rec.write_index(lines)
        bad = analyze()[1]["result"]["result"]
        c.expect(strip(good) != strip(bad), "planted differing case: a changed recorded detect is detected as a difference")
    finally:
        cleanup_temp(tmp)


def raising_case(c, old, dev_bin, root):
    """T015 (R8, condition 5): a planted raising statistic. The old side: stats.cluster_mean_t raises ZeroDivisionError
    in the all-found case. The new side: `entry analyze` with the R8 test-mode throw hook (`__raise`) through the
    runner's real Context.evidence. Both give Run's record not_run "analysis_error: ZeroDivisionError"."""
    import entry_sim
    saved = old.stats
    tmp = Path(tempfile.mkdtemp(prefix="r7_e04_raise_"))
    try:
        old.stats = entry_sim.stats_raising(saved, "cluster_mean_t")
        s = S(tmp / "old" / "run", root)
        s.out_dir.mkdir(parents=True, exist_ok=True)
        with mg286(MISSING, None):
            rec_old = entry_sim.raised_record(lambda: old.analyze(s))
        exits, rec_new = entry_sim.planted_raise("E04", dev_bin, tmp / "new")
        c.expect(rec_old == "analysis_error: ZeroDivisionError" and rec_new == rec_old and exits == [1],
                 f"T015 raising: same not_run record old {rec_old} new {rec_new} (analysis exits {exits})")
    finally:
        old.stats = saved
        cleanup_temp(tmp)


def describe_cases(c, old, dev_bin):
    code, e = tool(dev_bin, "entry", "describe", "--entry", "E04")
    k = {n: v["value"] for n, v in e["result"]["constants"].items()}
    for name in ("RAW_TABLE_NOT_REPRESENTABLE", "RELATED_SOURCE", "RELATED_BY_CONSTRUCTION", "SONGS", "SEEDS", "GENRES",
                 "ALL_SONGS", "TRANSFORMS", "DETECTORS", "BRIEFS", "USE_TRANSFORMS", "LEVELS", "MU", "D_MDE",
                 "FOLD_SEED", "RESAMPLES"):
        v = 10000 if name == "RESAMPLES" else getattr(old, name)  # stats.BOOTSTRAP_RESAMPLES (the test lowers it)
        v = [list(x) if isinstance(x, tuple) else x for x in v] if isinstance(v, list) else v
        c.expect(k.get(name) == v, f"describe: {name} equals the old constant ({str(k.get(name))[:80]} vs {str(v)[:80]})")
    over = {n for n, v in e["result"]["constants"].items() if v["overridable"]}
    c.expect(over == {"BRIEFS", "USE_TRANSFORMS", "LEVELS", "RESAMPLES"}, f"describe: overridable {over}")
    c.expect(e["result"]["deviations"] == [], "describe: no method notes (the old entry wrote none)")


def bounded_dry_runs(c, old_path, dev_bin):
    """The old test's bounded real-binary dry run on dev songs placed as main-NN, old and new through the runner."""
    recorded = json.loads((EP.REPO / freeze.FROZEN).read_text(encoding="utf-8"))["entries"]["E04"]
    frozen = json.dumps({"schema": freeze.SCHEMA, "runner_version": freeze.RUNNER_VERSION, "entries": {"E04": recorded},
                         "claim_table_rules": {"path": freeze.RULES, "sha256": None}}, indent=2)
    base = {f"tests/fixtures/r6/main/songs/main-{i + 1:02d}.mgl":
            (EP.REPO / "tests/fixtures/mgl/genres" / DEV_SONGS[i % 3]).read_bytes() for i in range(24)}
    base.update({rel: None for rel in ("scripts/experiments/validated_methods.json", corpus.SOURCES_FILE,
                                       "tests/fixtures/r6/main/planted-transform-seeds.json")})
    base.update({f"tests/fixtures/mgl/genres/{p.name}": None for p in (EP.REPO / "tests/fixtures/mgl/genres").glob("*.mgl")})
    base[freeze.FROZEN] = frozen
    old_text = old_path.read_text(encoding="utf-8").replace(
        "BRIEFS, USE_TRANSFORMS, LEVELS = list(ALL_SONGS), list(TRANSFORMS), [1, 2, 3, 4]",
        f"BRIEFS, USE_TRANSFORMS, LEVELS = {NARROW[0]!r}, {NARROW[1]!r}, {NARROW[2]!r}")
    runs = {}
    for side, extra in (("old", {"scripts/experiments/e04/analysis.py": old_text}),
                        ("new", {"scripts/experiments/e04/test-overrides.json": json.dumps(
                            {"BRIEFS": NARROW[0], "USE_TRANSFORMS": NARROW[1], "LEVELS": NARROW[2]})})):
        with EP.EntryRoot("E04", dict(base, **extra)) as p:
            r, res = p.run(dev_bin=dev_bin, timeout=1500)
            cases = (p.out / "cases.json").read_bytes() if (p.out / "cases.json").is_file() else None
            calls = [x["args"] for x in p.attempts() if x.get("kind") == "call"]
            runs[side] = (res, cases, calls, r)
    (ro, co_, ko, _), (rn, cn, kn, r_new) = runs["old"], runs["new"]
    c.expect(ro is not None and rn is not None and strip(ro) == strip(rn),
             f"dry run: old and new results identical: {str(ro)[:300]} {str(rn)[:300]} {r_new.stderr[-500:]}")
    c.expect(co_ is not None and co_ == cn, "dry run: cases.json bytes identical (real plant, detect and screen replies)")
    c.expect(len(kn) == len(ko) and len(kn) > 8, f"dry run: same number of studio calls ({len(ko)} vs {len(kn)})")


def source_problems(text):
    lines = text.count("\n")
    banned = ("import stats", "import math", "import random", "import hashlib", "import re\n", "def folds",
              "def negative_targets", "def positive_result", "def recall_row", "def auc_row", "def calibrate",
              "def primary_test", "def refused_listing", "cluster_bootstrap_ci(", "wilson(", "corpus.load")
    return ([] if 50 <= lines <= 120 else [f"{lines} lines"]) + [b for b in banned if b in text]


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r7_equiv_e04")
    old_path = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e04" / "analysis.py"
    old = OLDTEST.load()  # the oracle export (test_e04.py's load path)
    text = NEW.read_text(encoding="utf-8")
    c.expect(source_problems(text) == [], f"step list 50-120 lines, no statistics or selection: {source_problems(text)}")
    c.expect(source_problems(text + "\ndef calibrate(x):\n    pass\n") == ["def calibrate"],
             "source scan catches a planted function")
    describe_cases(c, old, a.dev_bin)
    old.RESAMPLES = RES
    root_tmp = Path(tempfile.mkdtemp(prefix="r7_e04_root_"))
    try:
        root = dev_root(root_tmp / "root")
        p_cases(c, old, a.dev_bin, root)
        condition_cases(c, old, a.dev_bin, root)
        raising_case(c, old, a.dev_bin, root)
    finally:
        cleanup_temp(root_tmp)
    if (Path(a.dev_bin) / ("midigenesis_ws.exe" if os.name == "nt" else "midigenesis_ws")).is_file():
        bounded_dry_runs(c, old_path, a.dev_bin)
    else:
        print("skip: the bounded dry run needs midigenesis_ws beside mg_evidence")
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
