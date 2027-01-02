"""research.r7_equiv_eNN (MG-940 E51/E48/E49, MG-941 E42/E47): the step list plus `mg_evidence entry analyze` against the
old analysis (the oracle export of scripts/experiments/eNN at the pre-migration revision, MG_R7_ORACLE).

  python -I equiv_m4.py --entry E49 --midigenesis <exe> --studio-core <exe> [--plant-difference]

S/P (simulated studio): each scenario of the entry's old test (tests/r6/eNN/test_eNN.py, its simulated studio CLI with
planted findings, short replies, crashes and timeouts) runs twice: the oracle's analyze() on one simulated studio, the
new step list on a second one whose replies are recorded as the runner records them (MG-909 recorded/index.jsonl) and
analysed by `mg_evidence entry analyze`. Result, exclusions, written evidence files (bytes), stats-method log (MG-706),
cluster counts (MG-721) and deviation notes must be equal; a declared difference is named per entry (DECLARED).
D (real binaries, dry, never of record): the bounded registered entry through the repository's runner on two planted
roots (old: the oracle text bounded as its old test bounds it; new: the step list with test-overrides.json), compared
with `mg_evidence equiv compare --class S` and the call log. R: the MG-909 refusals on a recorded run, overrides
refusals, describe census against the oracle's constants and the FR-001 source check (50-120 lines, no analysis
function, no process module). --plant-difference changes one field of the new result first: the run must fail (the
failing-verdict guard, research.r7_equiv_eNN_failing_verdict, WILL_FAIL). Offline only; never the holdout.
"""
import argparse
import copy
import importlib.util
import inspect
import json
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

REPO = Path(__file__).resolve().parents[4]
sys.path.insert(0, str(REPO / "tests" / "r6" / "runner"))
import entry_plant as EP  # noqa: E402  (puts scripts/experiments on the path)
import run_experiment as RX  # noqa: E402
import stats  # noqa: E402
from tmpclean import cleanup_temp  # noqa: E402

ORACLE = Path(os.environ["MG_R7_ORACLE"]) if os.environ.get("MG_R7_ORACLE") else None
EVIDENCE_FILES = {"E42": ["pairs.json", "agreement.json"], "E47": ["raw.json"], "E48": ["statement-verdicts.json"],
                  "E49": ["calls.json", "counterexamples.json"], "E51": ["per-rule.json", "disagreements.json"]}
# Declared differences (docs/lab/engineering/rounds/round7/equivalence/eNN.md): result paths left out of the S/P
# comparison. None so far: the E51 kappa interval, suspected to follow Python's per-process set order, came out equal
# on every run under -I (hash randomisation on); the comparison keeps it.
DECLARED = {}
BANNED = {"E42": ("rate", "compare", "plan_fields", "set_problems", "mock_check", "outcome"),
          "E47": ("song_difference", "wilcoxon", "per_class", "hodges", "mde", "outcome", "clean"),
          "E48": ("verdict", "tally", "proportion", "stored_facts", "consistency_totals", "outcome"),
          "E49": ("classify", "census", "predicate", "rule_of_three", "outcome", "counterexamples"),
          "E51": ("tally", "verdict", "kappa", "category", "detect", "disagreements", "outcome")}


def load(path, name):
    spec = importlib.util.spec_from_file_location(name, path)
    mod = importlib.util.module_from_spec(spec)
    sys.path.insert(0, str(Path(path).parent))
    spec.loader.exec_module(mod)
    return mod


def canon(x):
    return json.dumps(x, sort_keys=True, allow_nan=True)


def drop(doc, pattern):
    """Remove a dotted path (a `*` matches every key at that level) from a result copy."""
    parts = pattern.split(".")

    def walk(node, i):
        if not isinstance(node, dict):
            return
        keys = list(node) if parts[i] == "*" else [parts[i]]
        for k in keys:
            if k not in node:
                continue
            if i == len(parts) - 1:
                node.pop(k)
            else:
                walk(node[k], i + 1)
    walk(doc, 0)
    return doc


def first_difference(a, b, path=""):
    if type(a) is not type(b) and not (isinstance(a, (int, float)) and isinstance(b, (int, float))):
        return f"{path}: {str(a)[:200]} != {str(b)[:200]}"
    if isinstance(a, dict):
        for k in sorted(set(a) | set(b)):
            if k not in a or k not in b:
                return f"{path}.{k}: only in {'new' if k not in a else 'old'}"
            d = first_difference(a[k], b[k], f"{path}.{k}")
            if d:
                return d
        return None
    if isinstance(a, list):
        if len(a) != len(b):
            return f"{path}: {len(a)} vs {len(b)} items"
        for i, (x, y) in enumerate(zip(a, b)):
            d = first_difference(x, y, f"{path}[{i}]")
            if d:
                return d
        return None
    return None if canon(a) == canon(b) else f"{path}: {str(a)[:200]} != {str(b)[:200]}"


class Recorder:
    """The new side's context: a simulated studio whose replies are recorded as the runner records them (MG-909), with
    the runner's own entry methods (entry_constants, entry_step, entry_analyze, evidence) bound to it."""

    entry_constants = RX.Context.entry_constants
    entry_step = RX.Context.entry_step
    _steps_file = RX.Context._steps_file
    entry_analyze = RX.Context.entry_analyze
    evidence = RX.Context.evidence
    _record = RX.Context._record

    def __init__(self, inner, dev_bin, overrides=None):
        self.inner, self.root, self.out_dir = inner, inner.root, Path(inner.out_dir)
        self.seeds = list(getattr(inner, "seeds", []) or [])
        self.fallback_active = getattr(inner, "fallback_active", False)
        self.mode, self.run_id, self.calls, self.seq = "dry", "m4-equiv", 0, 0
        self.bin_dirs = {"release": Path(dev_bin)}
        self.cluster_bootstraps, self.attempts, self.notes = [], [], []
        self._overrides = None
        if overrides:
            self._overrides = self.out_dir.parent / f"{self.out_dir.name}-test-overrides.json"
            self._overrides.write_text(json.dumps(overrides), encoding="utf-8")

    def test_overrides(self):
        return self._overrides

    def _append(self, rec):
        self.attempts.append(rec)

    def exclude(self, unit, reason):
        self.inner.exclude(unit, reason)

    def check(self, *a):
        pass

    def log(self, note):
        (self.inner.log if hasattr(self.inner, "log") else self.notes.append)(note)

    def short(self, value):
        return self.inner.short(value) if hasattr(self.inner, "short") else value

    def workspace_import(self, *a):
        return self.inner.workspace_import(*a)

    def studio(self, config, program, args, **kw):
        accepted = inspect.signature(self.inner.studio).parameters
        code, env = self.inner.studio(config, program, args, **{k: v for k, v in kw.items() if k in accepted})
        self.calls += 1
        self.seq += 1
        self._record(program, config, args, code, json.dumps(env).encode("utf-8") if env is not None else b"")
        return code, env


def run_side(fn):
    try:
        return fn(), None
    except Exception as e:  # condition 5: an old raise stays a crash; the new side then fails the run too
        return None, f"{type(e).__name__}: {str(e)[:300]}"


def compare_scenario(c, eid, name, old_mod_loader, new_path, make_sim, overrides, dev_bin, work, plant=False,
                     patch_new=None):
    """One S/P scenario: oracle analyze() vs step list + entry analyze on two copies of the simulated studio."""
    old = old_mod_loader()
    for k, v in (overrides or {}).items():
        setattr(old, k, v)
    stats.CALLS.clear()
    stats.CLUSTER_BOOTSTRAPS.clear()
    d_old, d_new = work / f"{name}-old", work / f"{name}-new"
    d_old.mkdir(parents=True)
    d_new.mkdir(parents=True)
    sim_old = make_sim(d_old, old)
    res_old, err_old = run_side(lambda: old.analyze(sim_old))
    calls_old = [dict(x) for x in stats.CALLS]
    clusters_old = list(stats.CLUSTER_BOOTSTRAPS)
    new = load(new_path, f"{eid.lower()}_steps_{name}")
    if patch_new:
        patch_new(new)
    if eid == "E51":  # MG-4624: the oracle has the recorded comparison, analysis version 1
        new.ANALYSIS_VERSION = 1
    sim_new = make_sim(d_new, old_mod_loader())
    rec = Recorder(sim_new, dev_bin, overrides)
    res_new, err_new = run_side(lambda: new.analyze(rec))
    if plant and res_new is not None:
        res_new = dict(res_new, planted_difference=True)
    calls_new = [{"function": a["function"], "method": a["method"]} for a in rec.attempts if a.get("kind") == "stats"]
    if name.startswith("missing-key-"):  # condition 10: a required key the old script defaulted fails the new run
        c.expect(err_old is None and "entry.validation.missing_key" in (err_new or ""),
                 f"{eid} {name}: old default, new exit 5 missing_key: old {err_old} new {err_new}")
        return rec
    if name.startswith("raise-"):  # FR-019: an old raise keeps its unit class (the run fails on the new side too)
        c.expect(bool(err_old) and bool(err_new),
                 f"{eid} {name}: the old analysis raises and the new one fails the run (exit 5): old {err_old} new {err_new}")
        return rec
    if err_old or err_new:
        c.expect(bool(err_old) == bool(err_new), f"{eid} {name}: both sides raise or neither: old {err_old} new {err_new}")
        return rec
    a, b = copy.deepcopy(res_old), copy.deepcopy(res_new)
    c.expect(b.pop("overrides", None) == (overrides or None) and "overrides" not in a,
             f"{eid} {name}: the overrides are named in the new result only")
    for pat in DECLARED.get(eid, []):
        drop(a, pat)
        drop(b, pat)
    c.expect(canon(a) == canon(b), f"{eid} {name}: result identical ({res_old.get('outcome')} vs {res_new.get('outcome')}):"
                                   f" {first_difference(a, b)}")
    c.expect(list(sim_old.excluded) == list(sim_new.excluded),
             f"{eid} {name}: exclusions identical: {sim_old.excluded[:3]} vs {sim_new.excluded[:3]}")
    for f in EVIDENCE_FILES[eid]:
        po, pn = Path(sim_old.out_dir) / f, Path(sim_new.out_dir) / f
        same = (po.is_file() == pn.is_file()) and (not po.is_file() or po.read_bytes() == pn.read_bytes())
        diff = None
        if not same and po.is_file() and pn.is_file():
            diff = first_difference(json.loads(po.read_text(encoding="utf-8")), json.loads(pn.read_text(encoding="utf-8")))
        c.expect(same, f"{eid} {name}: {f} byte-identical (old {po.is_file()}, new {pn.is_file()}): {diff}")
    c.expect(calls_old == calls_new, f"{eid} {name}: stats-method log identical ({len(calls_old)} vs {len(calls_new)})")
    c.expect(clusters_old == rec.cluster_bootstraps, f"{eid} {name}: MG-721 cluster counts identical")
    c.expect(getattr(sim_old, "notes", []) == getattr(sim_new, "notes", []),
             f"{eid} {name}: deviation notes identical")
    return rec


# ------------------------------------------------------------------------------------------------- refusals (R)
def evidence(dev_bin, *args):
    r = subprocess.run([str(Path(dev_bin) / ("mg_evidence.exe" if os.name == "nt" else "mg_evidence")), *map(str, args), "--json"], capture_output=True,
                       timeout=600)
    try:
        return r.returncode, json.loads(r.stdout) if r.stdout.strip() else None
    except ValueError:
        return r.returncode, None


def refusals(c, eid, dev_bin, run_dir, work, ov=None):
    """MG-909 refusals on a recorded run: each reason is either a technical failure or the refusal of a required read."""
    lines = RX.read_listing(run_dir / RX.RECORDED_INDEX)
    c.expect(len(lines) >= 2, f"{eid} R: the recorded run has calls ({len(lines)})")
    if len(lines) < 2:
        return
    target = lines[-1]["path"]

    def case(reason, mutate):
        d = work / f"refusal-{reason}"
        shutil.copytree(run_dir, d)
        mutate(d)
        code, env = evidence(dev_bin, "entry", "analyze", "--entry", eid, "--run", d, "--mode", "dry",
                             *(["--test-overrides", ov] if ov else []))
        tf = [t.get("reason") for t in (((env or {}).get("result") or {}).get("technical_failures") or [])]
        err = ((env or {}).get("error") or {}).get("code", "")
        c.expect((code == 0 and f"recorded.{reason}" in tf) or (code == 7 and err == f"entry.refused.recorded.{reason}"),
                 f"{eid} R: recorded.{reason} -> technical failure or refusal: exit {code} {tf} {err}")

    def unlisted(d):
        p = d / RX.RECORDED_INDEX
        rows = p.read_text(encoding="utf-8").splitlines()
        p.write_text("".join(r + "\n" for r in rows if json.loads(r)["path"] != target), encoding="utf-8")

    def other_run(d):
        s = json.loads((d / "steps.json").read_text(encoding="utf-8"))
        s["run_id"] = "another-run"
        (d / "steps.json").write_text(json.dumps(s), encoding="utf-8")

    base = lines[:3]
    c.expect(RX.call_log_difference(base, base + [base[0]])["kind"] == "extra" and
             (len(base) < 2 or RX.call_log_difference(base, [base[1], base[0]] + base[2:])["kind"] == "reordered"),
             f"{eid} R: planted extra and reordered calls give their call-log record")
    case("hash_mismatch", lambda d: (d / target).write_bytes(b'{"ok": true, "result": {"tampered": 1}}'))
    case("missing", lambda d: (d / target).unlink())
    case("unlisted", unlisted)
    case("other_run", other_run)
    case("no_manifest", lambda d: (d / RX.RECORDED_INDEX).unlink())

    # condition 10: a reply without its required keys (listing hash updated, so the read itself is valid) fails the
    # analysis with exit 5 naming the key and the recorded file, never an exclusion or a default
    d = work / "missing-key"
    shutil.copytree(run_dir, d)
    data = b'{"ok": true, "result": {}}'
    target = lines[0]["path"]  # the first call (catalog, or E42's probe): its keys are required in every entry
    (d / target).write_bytes(data)
    p = d / RX.RECORDED_INDEX
    rows = [json.loads(x) for x in p.read_text(encoding="utf-8").splitlines() if x.strip()]
    for x in rows:
        if x["path"] == target:
            x["sha256"], x["exit"] = RX.sha256(data), 0
    p.write_text("".join(json.dumps(x, sort_keys=True) + "\n" for x in rows), encoding="utf-8")
    code, env = evidence(dev_bin, "entry", "analyze", "--entry", eid, "--run", d, "--mode", "dry",
                         *(["--test-overrides", ov] if ov else []))
    err = (env or {}).get("error") or {}
    c.expect(code == 5 and err.get("code") == "entry.validation.missing_key" and target in err.get("message", ""),
             f"{eid} R: a missing required key fails the analysis naming the key and {target}: {code} {err}")


def overrides_refused(c, eid, dev_bin, run_dir, work, frozen_name, ov=None):
    """The run analyses with its own overrides (control), and is refused with a frozen constant added or in registered
    mode (FR-013: overrides only in dry runs, only for the declared overridable constants)."""
    base = json.loads(Path(ov).read_text(encoding="utf-8")) if ov else {}
    good = work / "good-overrides.json"
    good.write_text(json.dumps(base), encoding="utf-8")
    code, env = evidence(dev_bin, "entry", "analyze", "--entry", eid, "--run", run_dir, "--mode", "dry",
                         "--test-overrides", good)
    c.expect(code == 0, f"{eid} R: control, the run's own overrides analyse: exit {code} {str(env)[:300]}")
    bad = work / "bad-overrides.json"
    bad.write_text(json.dumps(dict(base, **{frozen_name: 1})), encoding="utf-8")
    code, env = evidence(dev_bin, "entry", "analyze", "--entry", eid, "--run", run_dir, "--mode", "dry",
                         "--test-overrides", bad)
    err = ((env or {}).get("error") or {}).get("code", "")
    c.expect(code != 0 and "override" in err, f"{eid} R: an override of the frozen {frozen_name} is refused: {code} {err}")
    code, env = evidence(dev_bin, "entry", "analyze", "--entry", eid, "--run", run_dir, "--mode", "registered",
                         "--test-overrides", good)
    err = ((env or {}).get("error") or {}).get("code", "")
    c.expect(code != 0 and "override" in err, f"{eid} R: test overrides are refused in registered mode: {code} {err}")


def describe_census(c, eid, dev_bin, oracle_mod):
    code, env = evidence(dev_bin, "entry", "describe", "--entry", eid)
    consts = ((env or {}).get("result") or {}).get("constants") or {}
    c.expect(code == 0 and consts, f"{eid} R: describe answers ({code})")
    for name, k in consts.items():
        if not hasattr(oracle_mod, name):
            continue  # constants taken from validity.py (E42 ROBUST_PROBE_TEXT) are checked in the report
        want = json.loads(json.dumps(getattr(oracle_mod, name)))
        c.expect(canon(want) == canon(k["value"]), f"{eid} R: constant {name} equals the oracle's: {str(k['value'])[:120]}")


def source_check(c, eid, path):
    text = Path(path).read_text(encoding="utf-8")
    n = text.count("\n")
    c.expect(50 <= n <= 120, f"{eid} FR-001: the step list is 50-120 lines ({n})")
    defs = [b for b in BANNED[eid] if f"def {b}(" in text]
    c.expect(not defs, f"{eid} FR-001: no analysis function in the step list: {defs}")
    c.expect("import subprocess" not in text and "import socket" not in text, f"{eid} FR-001: no process or network module")
    c.expect(f'EVIDENCE_ENTRY = "{eid}"' in text, f"{eid}: the step list names its entry")


# ------------------------------------------------------------------------------------------------- scenarios
def old_test(nn):
    return load(REPO / "tests" / "r6" / f"e{nn}" / f"test_e{nn}.py", f"m4_old_test_e{nn}")


def scenarios(eid, t):
    """(name, make_sim(dir, oracle module), overrides, patch_new) per entry, from its old test's planted cases."""
    if eid == "E49":
        f = t.finding
        mk = lambda **kw: (lambda d, m: t.Sim(d, **kw))  # noqa: E731
        ov = {"TARGET": 300, "MAX_CASES_PER_CALL": 100}
        first = Path(load(ORACLE / "scripts/experiments/e49/analysis.py", "e49_docs").seed_documents(REPO)[0]).name
        class NoCases(t.Sim):
            def studio(self, config, program, args, **kw):
                code, env = t.Sim.studio(self, config, program, args, **kw)
                if args[:2] == ["mgl", "fuzz"] and env and env.get("result"):
                    env["result"].pop("cases", None)
                return code, env
        class ExtraProperty(t.Sim):
            def studio(self, config, program, args, **kw):
                code, env = t.Sim.studio(self, config, program, args, **kw)
                if args[:2] == ["mgl", "roundtrip"] and env and env.get("result"):
                    env["result"]["properties"].append({"id": "P9", "outcome": "held", "reason": ""})
                return code, env
        out = [("clean", mk(), ov), ("clean-frozen-counts", mk(), {})]
        for kind in ("exception", "timeout", "unbounded", "disagreement", "roundtrip", "weird"):
            out.append((f"plant-{kind}", mk(plants={("grammar", 2): [f(kind, index=11)]}), ov))
        out += [("ablation-unsanitized", mk(plants={("uniform", 1): [f("unsanitized", "format")]}), ov),
                ("expectation-misses", mk(plants={("grammar", 2): [f("expectation", "label"),
                                                                    f("expectation", "label", 4)]}), ov),
                ("bytes-timeout", mk(plants={("bytes", 2): "timeout"}), ov),
                ("bytes-crash", mk(plants={("bytes", 2): "crash"}), ov),
                ("short-arm", mk(per_call={"grammar": 0}, plants={("grammar", 1): "zero"}), ov),
                ("no-roundtrip-command", mk(catalog=("mgl fuzz",)), ov),
                ("roundtrip-P2", mk(rt={first: "P2"}), ov), ("roundtrip-not-loadable", mk(rt={first: 4}), ov),
                # condition 10 (declared): `cases` is required by the fuzz schema; the old loop ended the arm short
                ("missing-key-reply-without-cases", lambda d, m: NoCases(d), ov),
                ("raise-unknown-roundtrip-property", lambda d, m: ExtraProperty(d), ov),
                # condition 10 (declared): `kind` is required by the fuzz schema; the old script read it as None
                ("missing-key-finding-kind", mk(plants={("grammar", 1): [{"stage": "parse", "index": 3}]}), ov)]
        return [(n, s, o, None) for n, s, o in out]
    if eid == "E47":
        mk = lambda mention, **kw: (lambda d, m: t.Sim(d, m, mention, **kw))  # noqa: E731
        ov = {"RESAMPLES": 400}
        CLASSES = load(ORACLE / "scripts/experiments/e47/analysis.py", "e47_classes").CLASSES

        class Broken(t.Sim):
            def studio(self, config, program, args, request=None, timeout=300):
                song = args[args.index("--song-id") + 1] if "--song-id" in args else None
                if song == self.mod.SONGS[3]:
                    self.calls.append(list(args))
                    return 3221225477, None
                code, env = t.Sim.studio(self, config, program, args, request, timeout)
                if song == self.mod.SONGS[5]:
                    for p in env["result"]["pairs"]:
                        p["arms"][self.mod.PRIMARY]["status"] = "not_applicable"
                return code, env
        class NoClass(t.Sim):
            def studio(self, config, program, args, request=None, timeout=300):
                code, env = t.Sim.studio(self, config, program, args, request, timeout)
                if args[:2] == ["critique", "counterfactual"]:
                    env["result"]["pairs"][0].pop("class")
                return code, env
        out = [("perfect", mk(lambda s, c_, z, a: True), ov),
               ("chance", mk(lambda s, c_, z, a: c_ in ("register_collision", "off_key_notes") and z == 2 or
                             c_ == "leap_insertion" and z == 8), ov),
               ("varying", mk(lambda s, c_, z, a: (s + CLASSES.index(c_) + z) % 4 == 0), ov),
               ("blind", mk(lambda s, c_, z, a: False), ov),
               ("fallback-sign-test", mk(lambda s, c_, z, a: True, fallback=True), ov),
               ("broken-units", lambda d, m: Broken(d, m, lambda s, c_, z, a: (s + z) % 3 == 0), ov),
               ("no-command", mk(lambda s, c_, z, a: True, commands=False), ov),
               ("changed-mapping", mk(lambda s, c_, z, a: True, mapping="0" * 64), ov),
               ("class-missed-away", mk(lambda s, c_, z, a: c_ != "density_spike" and
                                        not (a == "mock" and c_ == "off_key_notes"), away=True), ov),
               ("raise-pair-without-class", lambda d, m: NoClass(d, m, lambda s, c_, z, a: True), ov),
               ("two-songs-frozen-resamples", mk(lambda s, c_, z, a: (s + z) % 2 == 0),
                {"SONGS": ["main-01", "main-02"]})]
        return [(n, s, o, None) for n, s, o in out]
    if eid == "E48":
        mk = lambda **kw: (lambda d, m: t.Sim(d, **kw))  # noqa: E731
        sup = sorted(i for i, s in t.STATEMENTS.items() if s["label"] == "supported")[:6]

        class BadMatches(t.Sim):
            def studio(self, config, program, args, request=None, timeout=300):
                code, env = t.Sim.studio(self, config, program, args, request, timeout)
                if args[:2] == ["critique", "check"]:
                    env["result"]["matches"] = 5
                return code, env
        out = [("perfect", mk(), {}),
               ("contradiction-blind", mk(judge=lambda st: "supported" if st["label"] == "contradicted" else st["label"]), {}),
               ("over-flagging", mk(judge=lambda st: "contradicted" if st["id"] in sup else st["label"]), {}),
               ("no-commands", mk(commands=False), {}),
               ("limit-12", mk(), {"LIMIT": 12}),
               ("raise-matches-not-a-list", lambda d, m: BadMatches(d), {"LIMIT": 12})]
        return [(n, s, o, None) for n, s, o in out]
    if eid == "E51":
        mk = lambda **kw: (lambda d, m: t.Sim(d, **kw))  # noqa: E731
        ov = {"SPLIT": "dev", "RESAMPLES": 200, "SONGS": ["main-01", "main-02"], "SONG_SEEDS": [20261203]}
        fake = {"rule_id": "vl.range", "subtype": "above", "voices": ["S"], "tick": 99999, "evidence": {}, "tracks": [0]}
        with tempfile.TemporaryDirectory(prefix="mg-e51-") as td:
            labs = sorted({lab["passage_id"] for lab in t.Sim(Path(td)).labels.values()})
        pid = "rg.above-chorale-k00maj-0001" if "rg.above-chorale-k00maj-0001" in labs else \
            [p for p in labs if p.startswith("rg.")][0]

        def bad_label(d, m):
            """A planted root whose first dev label lacks `expected_absent` (the old script raised KeyError)."""
            sim = t.Sim(d)
            root = d / "root"
            dev = "tests/r6/theory/fixtures/dev"
            shutil.copytree(REPO / dev, root / dev)
            shutil.copyfile(REPO / "tests/r6/theory/fixtures/manifest.json", root / "tests/r6/theory/fixtures/manifest.json")
            first = sorted((root / dev).glob("*.label.json"))[0]
            lab = json.loads(first.read_text(encoding="utf-8"))
            lab.pop("expected_absent")
            first.write_text(json.dumps(lab), encoding="utf-8")
            sim.root = root
            return sim

        def blind(mod):
            real = mod.reference

            class Blind:
                def check(self, doc, version=1):
                    r = real().check(doc, version=version)
                    r["findings"] = [f for f in r["findings"] if f["rule_id"] != "vl.range"]
                    return r
            mod.reference = Blind
        out = [("perfect", mk(), ov, None), ("missed-rule", mk(miss="vl.voice_crossing"), ov, None),
               ("control-inside", mk(), dict(ov, PASS=0.0), None), ("no-commands", mk(commands=False), ov, None),
               ("product-false-positive", mk(extra={pid: fake}), ov, None),
               ("limit-2", mk(), dict(ov, LIMIT=2), None),
               ("extra-finding-without-rule-id", mk(extra={pid: {"subtype": "above", "voices": ["S"], "tick": 1,
                                                                  "evidence": {}}}), ov, None),
               ("raise-label-without-expected-absent", bad_label, ov, None)]
        # the reference miss: both sides use a reference blind to vl.range
        out.append(("reference-miss", mk(), ov, blind))
        return out
    if eid == "E42":
        mk = lambda **kw: (lambda d, m: t.Sim(d, **kw))  # noqa: E731
        out = [("perfect", mk(), {}), ("tempo-defect", mk(tempo_template="syn_tempo_unit"), {"RESAMPLES": 1000}),
               ("mild-defect", mk(drop_template="syn_lex_melody"), {}),
               ("parse-failure-and-crash", mk(fail={"main-03-p01"}, crash={"main-05-orig"}), {"RESAMPLES": 1000})]

        def changed(d, m):
            sim = t.Sim(d)
            f = d / t.SET_DIR / "main-07.json"
            f.write_bytes(f.read_bytes() + b"\n")
            return sim
        out.append(("changed-set", changed, {}))

        class BadTempo(t.Sim):
            def studio(self, config, program, args, **kw):
                code, env = t.Sim.studio(self, config, program, args, **kw)
                if "--plan-out" in args and code == 0:
                    out = Path(args[args.index("--plan-out") + 1])
                    out.write_text(out.read_text(encoding="utf-8").replace("TEMPO 120", "TEMPO fast"), encoding="utf-8")
                return code, env
        out.append(("raise-plan-tempo-not-a-number", lambda d, m: BadTempo(d), {"RESAMPLES": 200}))
        return [(n, s, o, None) for n, s, o in out]
    raise SystemExit(f"unknown entry {eid}")


# ----------------------------------------------------------------------------- condition 9: real captures (FR-017)
# MG-940 T006/T031, MG-941 T005/T024: real studio replies on D inputs (the slot build, mock provider only, no network),
# harvested from the bounded D run of each entry (its MG-909 recorded files) plus the calls a bounded D run does not
# make (E51 `theory fixtures generate --split dev`; E42 has no D run, so its plan calls on development briefs, the
# announced genre fallback and the mock-provider plan are made directly). Absolute paths are replaced by <capture>,
# the help catalog is reduced to the ids and output schemas of the commands the entries call. Written with
# `--capture` (never by ctest); the sha256 manifest is checked and every key below must be found on every run.
CAPTURES = Path(__file__).resolve().parent / "fixtures" / "captures"
CAPTURE = {"on": False}
M4_COMMANDS = {"theory check", "theory export-notes", "theory fixtures generate", "critique check", "critique run",
               "critique consistency", "critique counterfactual", "mgl fuzz", "mgl roundtrip", "song create",
               "consent record", "budget set"}
# Every studio key the C++ entries read (required or optional): (capture file prefix, dotted path; `*` is any list
# item or object key), found in at least one real reply. ("schema", command, path): a key only a defect emits (a fuzz
# finding, a failed roundtrip property), found in that command's output_schema in the real help capture instead.
KEYS = {
    "E49": [("help", "commands.*.id"), ("mgl-fuzz-mode-grammar", "cases"), ("mgl-fuzz-mode-grammar", "finding_list"),
            ("mgl-fuzz-mode-grammar", "invalid"), ("mgl-fuzz-mode-uniform", "cases"),
            ("mgl-fuzz-mode-uniform", "invalid"), ("mgl-fuzz-mode-bytes", "cases"),
            ("mgl-fuzz-mode-bytes", "finding_list"), ("mgl-roundtrip", "properties.*.id"),
            ("mgl-roundtrip", "properties.*.outcome"), ("mgl-roundtrip", "properties.*.reason"),
            ("schema", "mgl fuzz", "finding_list.*.kind"), ("schema", "mgl fuzz", "finding_list.*.stage"),
            ("schema", "mgl fuzz", "finding_list.*.index")],
    "E51": [("help", "commands.*.id"), ("theory-fixtures-generate", "groups.*.sha256"),
            ("theory-check-notes", "families.voice.findings"), ("theory-check-notes", "families.voice.findings.*.rule_id"),
            ("theory-check-notes", "families.voice.findings.*.subtype"),
            ("theory-check-notes", "families.voice.findings.*.voices"),
            ("theory-check-notes", "families.voice.findings.*.tick"),
            ("theory-check-notes", "families.voice.findings.*.evidence"),
            ("theory-check-input", "families.cadence.chord_map.findings"),
            ("theory-check-input", "families.cadence.chord_map.not_applicable"),
            ("theory-check-input", "families.cadence.chord_map.findings.*.evidence.none_reason"),
            ("theory-check-refused", "families.voice.error")],
    "E48": [("help", "commands.*.id"), ("critique-check", "matches.*.label"), ("critique-check", "matches.*.fact_id"),
            ("critique-run", "report.findings.*.value"), ("critique-run", "report.findings.*.metric"),
            ("critique-run", "report.findings.*.bar"), ("critique-run", "report.findings.*.bars"),
            ("critique-consistency", "totals.unchanged"), ("critique-consistency", "totals.flips"),
            ("critique-consistency", "repeat_identity.identical")],
    "E47": [("help", "commands.*.id"), ("critique-counterfactual", "mapping_sha256"),
            ("critique-counterfactual", "pairs.*.status"), ("critique-counterfactual", "pairs.*.class"),
            ("critique-counterfactual", "pairs.*.size"), ("critique-counterfactual", "pairs.*.arms"),
            ("critique-counterfactual", "pairs.*.reason"),
            ("critique-counterfactual", "pairs.*.arms.*.status"), ("critique-counterfactual", "pairs.*.arms.*.mentioned"),
            ("critique-counterfactual", "pairs.*.arms.*.baseline")],
    "E42": [("song-create", "genre.used"), ("song-create", "genre.fallback_announced"),
            ("song-create-fallback", "genre.fallback_announced"), ("song-create-mock", "provider.is_mock")],
}


CAP = EP.Captures(CAPTURES, M4_COMMANDS)


def harvest(eid, run_dir, paths):
    CAP.harvest(eid.lower(), run_dir, paths)


def capture_direct(eid, dev_bin, work):
    """The calls a bounded D run does not make, on development inputs only."""
    paths = [work, Path(dev_bin), REPO]

    def direct(name, args):
        return CAP.direct(eid.lower(), dev_bin, name, args, paths)
    if eid == "E51":
        (work / "split-gen").mkdir(parents=True, exist_ok=True)
        direct("theory-fixtures-generate", ["theory", "fixtures", "generate", "--split", "dev", "--out", work / "split-gen"])
        # a refused family ({error: ...}), the old `"error" in fam` branch: the voice checker on a development song
        k = {n: v["value"] for n, v in evidence(dev_bin, "entry", "describe", "--entry", "E51")[1]["result"]["constants"].items()}
        direct("theory-check-refused", ["theory", "check", "--input", REPO / "tests/fixtures/mgl/genres/pop.mgl",
                                        "--rules", ",".join(k["VOICE_RULES"])])
    if eid == "E42":
        song = REPO / "tests/fixtures/mgl/genres/pop.mgl"
        k = {n: v["value"] for n, v in evidence(dev_bin, "entry", "describe", "--entry", "E42")[1]["result"]["constants"].items()}
        prose = {"schema": "mg.composer.brief/1", "prompt": "A bright pop song in C major at 120 bpm with a catchy chorus."}
        # the announced genre fallback: a synthetic brief-targets sidecar whose genre hint names no genre profile
        fallback = {"schema": "midigenesis.r6.brief_targets.v1", "brief_id": "capture-fallback",
                    "tempo_bpm": {"value": 96, "stated_in_text": True}, "metre": {"value": "4/4", "stated_in_text": True},
                    "key": {"value": "A minor", "stated_in_text": True}, "length_bars": {"value": 16, "stated_in_text": False},
                    "sections": {"value": [{"name": "verse", "bars": 8}, {"name": "chorus", "bars": 8}],
                                 "stated_in_text": True}, "hints": {"genre": "zydeco"}}

        def plan(name, doc, extra):
            cell = work / name
            cell.mkdir(parents=True, exist_ok=True)
            (cell / "brief.json").write_text(json.dumps(doc), encoding="utf-8")
            return direct(name, ["song", "create", "--brief", cell / "brief.json", "--until", "generate", "--seed",
                                 k["SEED"], "--plan-out", cell / "plan.mgl", "--overwrite", *extra])
        plan("song-create", prose, ["--input", song])
        plan("song-create-fallback", fallback, ["--input", song])
        project = work / "mock-project"  # the mock pipeline check's setup, as the step list makes it
        r = subprocess.run([str(Path(dev_bin) / ("midigenesis_ws.exe" if os.name == "nt" else "midigenesis_ws")), "import", str(song), "--into", str(project),
                            "--format", "mgl", "--seed", str(int(k["SEED"])), "--json"], capture_output=True,
                           timeout=300, env=RX.qt_path_env(Path(dev_bin)))
        assert r.returncode == 0, r.stdout[-500:]
        direct("consent-record", ["consent", "record", "--project", project, "--scope", "mock", "--i-agree"])
        direct("budget-set", ["budget", "set", "--project", project, "--session", "studio", "--max-requests", "6"])
        script = {"format": "mg.mock_script", "version": 1, "name": "e42-capture", "replies": {
            "format": "mg.authored_replies", "version": 1,
            "replies": [{"text": json.dumps({"mgl": (work / "song-create" / "plan.mgl").read_text(encoding="utf-8")})}]}}
        (work / "capture.mock.json").write_text(json.dumps(script, sort_keys=True), encoding="utf-8")
        plan("song-create-mock", prose, ["--project", project, "--provider", "mock:" + str(work / "capture.mock.json")])


def write_manifest():
    CAP.write_manifest("real studio outputs on development inputs (slot Release build, offline, mock provider only): "
                       "the replies of each entry's bounded D run (equiv_m4.py --capture) plus the calls it does not "
                       "make; absolute folders replaced by <capture>; help reduced to command ids and the M4 output "
                       "schemas; per-entry calls.json names each file's argv and exit")


def condition9(c, eid):
    """FR-017 / FR-013: the capture manifest holds, and every key the entry reads is in a real capture."""
    CAP.check(c, eid, eid.lower(), KEYS[eid])


def condition9_planted(c, eid):
    CAP.check_planted(c, eid, eid.lower(), KEYS[eid])


# ------------------------------------------------------------------------------------------------- real runs (D)
BOUNDS = {
    # D16 (research 2026-12-08): both sides fuzz off the registered seeds, like for like: the new side by the test-mode
    # override SEED_SHIFT 10000000 (the dry run's base), the old oracle by the same shift as a text bound on SEED0
    "E49": ([("TARGET = 20000", "TARGET = 300"), ("MAX_CASES_PER_CALL = 5000", "MAX_CASES_PER_CALL = 100"),
             ("SEED0 = 20261203", "SEED0 = 20261203 + 10000000")],
            {"TARGET": 300, "MAX_CASES_PER_CALL": 100, "SEED_SHIFT": 10000000}),
    "E47": ([('SONGS = [f"main-{n:02d}" for n in range(1, 25)]', 'SONGS = ["main-01", "main-02"]'),
             ("RESAMPLES, BOOT_SEED = 10000, 20261203", "RESAMPLES, BOOT_SEED = 400, 20261203")], {"SONGS": ["main-01", "main-02"], "RESAMPLES": 400}),
    "E48": ([("LIMIT = None", "LIMIT = 12")], {"LIMIT": 12}),
    "E51": ([('SPLIT = "test"', 'SPLIT = "dev"'), ("LIMIT = None", "LIMIT = 2"),
             ('SONGS = [f"main-{n:02d}" for n in range(1, 25)]', 'SONGS = ["main-01", "main-02"]'),
             ("SONG_SEEDS = [20261203, 20261204, 20261205]", "SONG_SEEDS = [20261203]"),
             ("RESAMPLES, BOOT_SEED = 10000, 20261203", "RESAMPLES, BOOT_SEED = 200, 20261203")],
            {"SPLIT": "dev", "LIMIT": 2, "SONGS": ["main-01", "main-02"], "SONG_SEEDS": [20261203], "RESAMPLES": 200}),
    "E42": ([('BRIEFS = [f"main-{n:02d}" for n in range(1, 25)]', 'BRIEFS = ["main-01", "main-08"]'),
             ("RESAMPLES = 10000", "RESAMPLES = 1000")], None),
}
DEV_SONGS = {"main-01": "pop", "main-02": "rock"}


def d_files(eid):
    songs = {f"tests/fixtures/r6/main/songs/{s}.mgl": (REPO / f"tests/fixtures/mgl/genres/{g}.mgl").read_bytes()
             for s, g in DEV_SONGS.items()}
    files = dict(songs)
    if eid == "E49":
        files.update({f"tests/fixtures/round5/{p.name}": None for p in sorted((REPO / "tests/fixtures/round5").glob("*.mgl"))[:1]})
    if eid == "E48":
        files.update({f"tests/r6/critique/validation_set/{r}": None for r in
                      ("manifest.json", "statements.jsonl", "facts.json", "README.md")})
        files.update({"tests/r6/e48/stored-fact-map.json": None, "scripts/experiments/critique_templates.json": None})
    if eid == "E51":
        dev = "tests/r6/theory/fixtures/dev"
        files["tests/r6/theory/fixtures/manifest.json"] = None
        files.update({f"{dev}/{p.name}": None for p in (REPO / dev).iterdir()})
    if eid == "E47":
        files.update({"tests/r6/e47/frozen-mapping.json": None, "tests/r6/critique/counterfactual/mapping.json": None,
                      "scripts/experiments/validated_methods.json": None})
    if eid == "E42":
        sd = "tests/r6/metamorphic/briefs"
        files.update({f"{sd}/{n}": None for n in ["manifest.json", "README.md"] + [f"main-{k:02d}.json" for k in range(1, 25)]})
    return files


def d_class(c, eid, dev_bin, work):
    edits, overrides = BOUNDS[eid]
    if overrides is None:  # E42: BRIEFS is frozen (not overridable); its real-binary run stays the old test's (I class)
        print(f"{eid} D: no real-binary S comparison (BRIEFS frozen); the class I pair-fields check covers real plans")
        return None
    text = (ORACLE / f"scripts/experiments/e{eid[1:]}/analysis.py").read_text(encoding="utf-8")
    for a, b in edits:
        c.expect(text.count(a) == 1, f"{eid} D: the oracle has the line to bound: {a}")
        text = text.replace(a, b)
    runs = {}
    for side in ("old", "new"):
        files = d_files(eid)
        if side == "old":
            files[f"scripts/experiments/e{eid[1:]}/analysis.py"] = text
        else:
            files[f"scripts/experiments/e{eid[1:]}/test-overrides.json"] = json.dumps(overrides)
            if eid == "E51":  # MG-4624: as in compare_scenario, analysis version 1 against the oracle
                steps = (REPO / "scripts/experiments/e51/analysis.py").read_text(encoding="utf-8")
                c.expect(steps.count("ANALYSIS_VERSION = 2") == 1, "E51 D: the step list names analysis version 2")
                files["scripts/experiments/e51/analysis.py"] = steps.replace("ANALYSIS_VERSION = 2", "ANALYSIS_VERSION = 1")
        # E47 was recorded before MG-708: the planted root carries its recorded hash (never re-judged), as test_e47 does
        with EP.EntryRoot(eid, files, recorded=eid == "E47") as p:
            r, res = p.run(dev_bin=dev_bin, timeout=1500)
            c.expect(res is not None, f"{eid} D {side}: result written {r.stdout[-300:]} {r.stderr[-800:]}")
            shutil.copytree(p.out, work / f"d-{side}")
            runs[side] = res or {}
            if side == "new" and CAPTURE["on"]:  # T006/T031, T005/T024: the real replies of this D run
                harvest(eid, work / "d-new", [p.root, p.tmp, Path(dev_bin), REPO])
    old_dir, new_dir = work / "d-old", work / "d-new"
    # FR-017 (live form): every required key the analysis reads was present in the real studio replies of this run;
    # a missing one would be a studio_output technical failure (condition 10) and an exit-5 not_run
    att = [json.loads(x) for x in (new_dir / "attempts.jsonl").read_text(encoding="utf-8").splitlines() if x.strip()] \
        if (new_dir / "attempts.jsonl").is_file() else []
    missing = [a for a in att if a.get("kind") == "technical_failure" and a.get("source") == "studio_output"]
    c.expect(att and not missing, f"{eid} D: every required key present in the real replies: {missing[:2]}")
    if not c.expect(runs["old"].get("outcome") == runs["new"].get("outcome"),
                    f"{eid} D: same outcome category ({runs['old'].get('outcome')} vs {runs['new'].get('outcome')})"):
        for d in (old_dir, new_dir):  # the failing side's manifest names its error (diagnostic only)
            m = d / "deviations.md"
            print(f"{eid} D {d.name} deviations: {m.read_text(encoding='utf-8')[:1500] if m.is_file() else '<none>'}")
    args = ["equiv", "compare", old_dir, new_dir, "--class", "S", "--exclude", "overrides", "--exclude",
            "scripts_r6_sha256", "--out", work / "d-comparison.json"]
    for pat in DECLARED.get(eid, []):
        args += ["--exclude", pat]
    code, env = evidence(dev_bin, *args)
    res = (env or {}).get("result") or {}
    c.expect(code == 0 and res.get("verdict") == "identical",
             f"{eid} D: equiv compare identical: exit {code} {json.dumps(res)[:1500]}")
    diff = RX.call_log_difference(RX.read_listing(old_dir / RX.RECORDED_INDEX), RX.read_listing(new_dir / RX.RECORDED_INDEX))
    c.expect(diff is None, f"{eid} D: call log identical: {diff}")
    if eid == "E49":  # E49-D16-EQ (research 2026-12-08): every recorded fuzz seed of the D run is off run_seeds
        run_seeds = set(json.loads((REPO / "tests/fixtures/r6/manifest.json").read_text(encoding="utf-8"))["run_seeds"])
        for side, d in (("old", old_dir), ("new", new_dir)):
            seeds = [int(a[i + 1]) for row in RX.read_listing(d / RX.RECORDED_INDEX) for a in [row.get("argv") or []]
                     for i in range(len(a) - 1) if a[i] == "--seed"]
            c.expect(bool(seeds) and all(s >= 10000000 and s not in run_seeds for s in seeds),
                     f"E49-D16-EQ {side}: every fuzz seed >= 10000000 and off run_seeds: {sorted(set(seeds))[:8]}")
    for f in EVIDENCE_FILES[eid]:
        if (old_dir / f).is_file() or (new_dir / f).is_file():
            c.expect((old_dir / f).is_file() and (new_dir / f).is_file() and
                     (old_dir / f).read_bytes() == (new_dir / f).read_bytes(), f"{eid} D: {f} byte-identical")
    return new_dir


def class_i_e42(c, dev_bin, work):
    """E42 class I: the pair rows of `entry step --step pair-fields` on the old test's simulated plans equal the old
    pairs.json rows (parse records only: no rate, interval or outcome)."""
    t = old_test("42")
    d = work / "i-new"
    d.mkdir()
    new = load(REPO / "scripts/experiments/e42/analysis.py", "e42_steps_i")
    rec = Recorder(t.Sim(d), dev_bin, {"RESAMPLES": 200})
    new.analyze(rec)
    pairs = json.loads((Path(rec.out_dir) / "pairs.json").read_text(encoding="utf-8"))["pairs"]
    code, env = evidence(dev_bin, "entry", "step", "--entry", "E42", "--step", "pair-fields", "--run", rec.out_dir,
                         "--mode", "dry", "--test-overrides", rec.test_overrides())
    rows = (((env or {}).get("result") or {}).get("result") or {}).get("pairs")
    c.expect(code == 0 and rows == pairs and len(rows) == 240, f"E42 I: pair-fields rows equal pairs.json ({code})")


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--entry", required=True)
    ap.add_argument("--plant-difference", action="store_true")
    ap.add_argument("--skip-real", action="store_true")
    ap.add_argument("--capture", action="store_true", help="rewrite the real captures (never in ctest)")
    a, rest = ap.parse_known_args(argv)
    dev = EP.args(rest)
    eid, nn = a.entry, a.entry[1:]
    tag = f"r7_equiv_{eid.lower()}" + ("_failing_verdict" if a.plant_difference else "")
    if eid == "E47" and EP.oracle_python_not_run(tag):  # chore C48-2 rule: E47's sign and binomial tests need 3.12
        return 0
    c = EP.Checks(tag)
    if ORACLE is None or not dev.dev_bin:
        print(f"{tag}: FAIL needs MG_R7_ORACLE and --studio-core")
        return 1
    oracle_path = ORACLE / f"scripts/experiments/e{nn}/analysis.py"
    new_path = REPO / f"scripts/experiments/e{nn}/analysis.py"
    t = old_test(nn)
    work = Path(tempfile.mkdtemp(prefix=f"m4-{eid.lower()}-"))
    if a.capture:  # rewrite this entry's real captures, then the manifest; no comparison
        try:
            CAPTURE["on"] = True
            if (CAPTURES / eid.lower()).exists():
                shutil.rmtree(CAPTURES / eid.lower())
            capture_direct(eid, dev.dev_bin, work)
            if eid != "E42":
                d_class(c, eid, dev.dev_bin, work)
            write_manifest()
        finally:
            cleanup_temp(work)
        return c.done()
    try:
        if not a.plant_difference:
            condition9(c, eid)
            condition9_planted(c, eid)
        source_check(c, eid, new_path)
        describe_census(c, eid, dev.dev_bin, load(oracle_path, f"{eid.lower()}_oracle_census"))
        first_run = None
        for i, (name, make_sim, overrides, patch) in enumerate(scenarios(eid, t)):
            def oracle_loader(name=name, patch=patch):
                m = load(oracle_path, f"{eid.lower()}_oracle_{name}")
                if patch:
                    patch(m)
                return m
            rec = compare_scenario(c, eid, name, oracle_loader, new_path, make_sim, overrides, dev.dev_bin, work,
                                   plant=a.plant_difference and i == 0, patch_new=patch)
            if first_run is None and (Path(rec.out_dir) / RX.RECORDED_INDEX).is_file() and \
                    len(RX.read_listing(Path(rec.out_dir) / RX.RECORDED_INDEX)) >= 2:
                first_run, first_ov = Path(rec.out_dir), rec.test_overrides()
        if a.plant_difference:  # WILL_FAIL: exit 1 only when the planted difference is the one failure found
            planted = [f for f in c.failures if "result identical" in f and "planted_difference" in f]
            print(f"{tag}: planted difference {'detected' if planted else 'MISSED'}; failures {len(c.failures)}")
            return 1 if planted and len(c.failures) == len(planted) else 0
        if first_run is not None:
            refusals(c, eid, dev.dev_bin, first_run, work, first_ov)
            frozen = {"E49": "SEED0", "E47": "BOOT_SEED", "E48": "SONGS", "E51": "RULES", "E42": "BRIEFS"}[eid]
            overrides_refused(c, eid, dev.dev_bin, first_run, work, frozen, first_ov)
        if eid == "E42":
            class_i_e42(c, dev.dev_bin, work)
        if not a.skip_real and (Path(dev.dev_bin) / ("midigenesis_ws.exe" if os.name == "nt" else "midigenesis_ws")).is_file():
            d_class(c, eid, dev.dev_bin, work)
    finally:
        cleanup_temp(work)
    return c.done()


if __name__ == "__main__":
    if "--plant-difference" in sys.argv:
        try:
            code = main()
        except Exception as e:  # a crash is not the planted verdict: exit 0, so the WILL_FAIL test fails
            print(f"guard crashed: {type(e).__name__}: {e}")
            code = 0
        sys.exit(code)
    sys.exit(main())
