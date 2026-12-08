"""Round 7 M8 (MG-949: E34, E35, E36, E41, E46, E65): the shared Track C harness of the six wave-8 entries, the M4
harness (tests/evidence/entries/m4/equiv_m4.py) cut into a library so each entry's research.r7_equiv_eNN
(tests/r6/eNN/test_eNN_entry.py) only lists its scenarios.

P (simulated studio): each scenario of the entry's old test (its simulated studio CLI with planted reports) runs twice:
the oracle's analyze() (the export of scripts/experiments at the pre-migration revision, MG_R7_ORACLE) on one simulated
studio, the new step list on a second one whose replies are recorded as the runner records them (MG-909) and analysed
by `mg_evidence entry analyze`. Result, exclusions, the entry's run files (bytes), stats-method log (MG-706) and notes
must be equal. S/D (real binaries, dry, never of record): the bounded entry through the repository's runner on two
planted roots (old: the oracle text bounded by line edits; new: the step list with test-overrides.json), compared with
`mg_evidence equiv compare` and the call log. R: the MG-909 refusals, a missing required key, override refusals, the
result check, the describe census and the source check. --plant-difference changes one field of the new result first:
the run must fail (research.r7_equiv_eNN_failing_verdict, WILL_FAIL). Offline only; never registered, never the holdout.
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

REPO = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(Path(__file__).resolve().parent))
import entry_plant as EP  # noqa: E402  (puts scripts/experiments on the path)
import run_experiment as RX  # noqa: E402
import stats  # noqa: E402
from tmpclean import cleanup_temp  # noqa: E402

ORACLE = Path(os.environ["MG_R7_ORACLE"]) if os.environ.get("MG_R7_ORACLE") else None


def load(path, name):
    spec = importlib.util.spec_from_file_location(name, path)
    mod = importlib.util.module_from_spec(spec)
    sys.path.insert(0, str(Path(path).parent))
    spec.loader.exec_module(mod)
    return mod


def canon(x):
    return json.dumps(x, sort_keys=True, allow_nan=True)


def first_difference(a, b, path=""):
    if type(a) is not type(b) and not (isinstance(a, (int, float)) and isinstance(b, (int, float))):
        return f"{path}: {str(a)[:200]} != {str(b)[:200]}"
    if isinstance(a, dict):
        for k in sorted(set(a) | set(b), key=str):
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
    the runner's own entry methods bound to it; root, out folder, seeds and bin folders come from the old test's Sim."""

    entry_constants = RX.Context.entry_constants
    entry_step = RX.Context.entry_step
    _steps_file = RX.Context._steps_file
    entry_analyze = RX.Context.entry_analyze
    evidence = RX.Context.evidence
    _record = RX.Context._record
    rel = RX.Context.rel

    def __init__(self, inner, dev_bin, overrides=None):
        self.inner, self.root, self.out_dir = inner, Path(inner.root), Path(inner.out_dir)
        self.seeds = list(getattr(inner, "seeds", []) or [])
        self.fallback_active = getattr(inner, "fallback_active", False)
        self.mode, self.run_id, self.calls, self.seq = "dry", "m8-equiv", 0, 0
        self.bin_dirs = {"release": Path(dev_bin)} if "release" in getattr(inner, "bin_dirs", {"release": 1}) else {}
        self.cluster_bootstraps, self.attempts, self.notes, self.checks = [], [], [], []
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
        self.checks.append(list(a))
        if hasattr(self.inner, "check"):
            self.inner.check(*a)

    def log(self, note):
        (self.inner.log if hasattr(self.inner, "log") else self.notes.append)(note)

    def short(self, value):
        return self.inner.short(value) if hasattr(self.inner, "short") else value

    def studio(self, config, program, args, **kw):
        accepted = inspect.signature(self.inner.studio).parameters
        code, env = self.inner.studio(config, program, args, **{k: v for k, v in kw.items() if k in accepted})
        self.calls += 1
        self.seq += 1
        self._record(program, config, args, code, json.dumps(env).encode("utf-8") if env is not None else b"")
        return code, env


class CheckSpy:
    """Wraps an old Sim to record its ctx.check calls (the old Sims drop them)."""

    def __init__(self, inner):
        self.__dict__["inner"], self.__dict__["checks"] = inner, []

    def check(self, *a):
        self.checks.append(list(a))

    def __getattr__(self, name):
        return getattr(self.inner, name)

    def __setattr__(self, name, value):
        setattr(self.inner, name, value)


def run_side(fn):
    try:
        return fn(), None
    except Exception as e:  # condition 5: an old raise stays a crash; the new side then fails the run too
        return None, f"{type(e).__name__}: {str(e)[:300]}"


class Entry:
    """What one entry's harness declares."""

    def __init__(self, eid, old_test, scenarios, files, banned, frozen, bounds=None, d_files=None, real_check=None,
                 declared=(), real_timeout=1500, min_calls=3):
        self.eid, self.nn = eid, eid[1:]
        self.old_test, self.scenarios, self.files, self.banned, self.frozen = old_test, scenarios, files, banned, frozen
        self.bounds, self.d_files, self.real_check = bounds, d_files or (lambda: {}), real_check
        self.declared, self.real_timeout = list(declared), real_timeout
        self.min_calls = min_calls  # the calls a recorded P run needs before the R checks use it (E35 makes two)


def compare_scenario(c, e, name, oracle_loader, new_path, make_sim, overrides, dev_bin, work, plant=False):
    """One P scenario: oracle analyze() vs step list + entry analyze on two copies of the simulated studio. Scenario
    names starting with `raise-` expect both sides to fail the run (an old KeyError, a new exit 5)."""
    old = oracle_loader()
    for k, v in (overrides or {}).items():
        setattr(old, k, v)
    stats.CALLS.clear()
    d_old, d_new = work / f"{name}-old", work / f"{name}-new"
    d_old.mkdir(parents=True)
    d_new.mkdir(parents=True)
    sim_old = CheckSpy(make_sim(d_old, old))
    res_old, err_old = run_side(lambda: old.analyze(sim_old))
    calls_old = [dict(x) for x in stats.CALLS]
    new = load(new_path, f"{e.eid.lower()}_steps_{name}")
    sim_new = make_sim(d_new, oracle_loader())
    rec = Recorder(sim_new, dev_bin, overrides)
    res_new, err_new = run_side(lambda: new.analyze(rec))
    if plant and res_new is not None:
        res_new = dict(res_new, planted_difference=True)
    calls_new = [{"function": a["function"], "method": a["method"]} for a in rec.attempts if a.get("kind") == "stats"]
    if name.startswith("raise-"):
        c.expect(bool(err_old) and bool(err_new),
                 f"{e.eid} {name}: the old analysis raises and the new one fails the run: old {err_old} new {err_new}")
        return rec
    if err_old or err_new:
        c.expect(False, f"{e.eid} {name}: a side raised: old {err_old} new {err_new}")
        return rec
    a, b = copy.deepcopy(res_old), copy.deepcopy(res_new)
    c.expect(b.pop("overrides", None) == (overrides or None) and "overrides" not in a,
             f"{e.eid} {name}: the overrides are named in the new result only")
    c.expect(canon(a) == canon(b), f"{e.eid} {name}: result identical ({a.get('outcome')} vs {b.get('outcome')}):"
                                   f" {first_difference(a, b)}")
    c.expect(list(sim_old.excluded) == list(getattr(sim_new, "excluded", [])),
             f"{e.eid} {name}: exclusions identical: {sim_old.excluded[:3]} vs {getattr(sim_new, 'excluded', [])[:3]}")
    c.expect(sim_old.checks == rec.checks, f"{e.eid} {name}: checks identical: {sim_old.checks} vs {rec.checks}")
    files_old = run_files(Path(sim_old.out_dir), e.files)
    files_new = run_files(Path(sim_new.out_dir), e.files)
    for f in sorted(set(files_old) | set(files_new)):
        c.expect(files_old.get(f) == files_new.get(f),
                 f"{e.eid} {name}: {f} byte-identical (old {len(files_old.get(f) or b'')} bytes, new "
                 f"{len(files_new.get(f) or b'')}): {(files_old.get(f) or b'')[:160]!r} | {(files_new.get(f) or b'')[:160]!r}")
    c.expect(calls_old == calls_new, f"{e.eid} {name}: stats-method log identical ({calls_old[:4]} vs {calls_new[:4]})")
    return rec


def run_files(out_dir, patterns):
    """The entry's run files under out_dir (names or folder prefixes ending in /), as bytes."""
    out = {}
    for p in sorted(out_dir.rglob("*")) if out_dir.is_dir() else []:
        rel = p.relative_to(out_dir).as_posix()
        if p.is_file() and any(rel == x or (x.endswith("/") and rel.startswith(x)) for x in patterns):
            out[rel] = p.read_bytes()
    return out


# ------------------------------------------------------------------------------------------------- refusals (R)
def evidence(dev_bin, *args):
    r = subprocess.run([str(Path(dev_bin) / ("mg_evidence.exe" if os.name == "nt" else "mg_evidence")), *map(str, args), "--json"], capture_output=True,
                       timeout=600)
    try:
        return r.returncode, json.loads(r.stdout) if r.stdout.strip() else None
    except ValueError:
        return r.returncode, None


def rewrite_call(d, target, data):
    """Replace a recorded reply's bytes and its listing sha256 (the read itself stays valid)."""
    (d / target).write_bytes(data)
    p = d / RX.RECORDED_INDEX
    rows = [json.loads(x) for x in p.read_text(encoding="utf-8").splitlines() if x.strip()]
    for x in rows:
        if x["path"] == target:
            x["sha256"], x["exit"] = RX.sha256(data), 0
    p.write_text("".join(json.dumps(x, sort_keys=True) + "\n" for x in rows), encoding="utf-8")


def refusals(c, e, dev_bin, run_dir, work, ov=None, missing_key=None):
    """MG-909 refusals on a recorded run: each reason is either a technical failure or the refusal of a required read;
    missing_key(listing) -> (path, bytes) plants a reply without a required key (exit 5 naming key and file)."""
    eid = e.eid
    lines = RX.read_listing(run_dir / RX.RECORDED_INDEX)
    c.expect(len(lines) >= 2, f"{eid} R: the recorded run has calls ({len(lines)})")
    if len(lines) < 2:
        return
    target = lines[-1]["path"]
    ovs = ["--test-overrides", ov] if ov else []

    def case(reason, mutate):
        d = work / f"refusal-{reason}"
        shutil.copytree(run_dir, d)
        mutate(d)
        code, env = evidence(dev_bin, "entry", "analyze", "--entry", eid, "--run", d, "--mode", "dry", *ovs)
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
             RX.call_log_difference(base, [base[1], base[0]] + base[2:])["kind"] == "reordered",
             f"{eid} R: planted extra and reordered calls give their call-log record")
    case("hash_mismatch", lambda d: (d / target).write_bytes(b'{"ok": true, "result": {"tampered": 1}}'))
    case("missing", lambda d: (d / target).unlink())
    case("unlisted", unlisted)
    case("other_run", other_run)
    case("no_manifest", lambda d: (d / RX.RECORDED_INDEX).unlink())
    if missing_key:
        path, data, key = missing_key(run_dir, lines)
        d = work / "missing-key"
        shutil.copytree(run_dir, d)
        rewrite_call(d, path, data)
        code, env = evidence(dev_bin, "entry", "analyze", "--entry", eid, "--run", d, "--mode", "dry", *ovs)
        err = (env or {}).get("error") or {}
        c.expect(code == 5 and err.get("code") == "entry.validation.missing_key" and path in err.get("message", "")
                 and key in err.get("message", ""),
                 f"{eid} R: a missing required key ({key}) fails the analysis naming the key and {path}: {code} {err}")


def overrides_refused(c, e, dev_bin, run_dir, work, ov=None):
    """Control (the run's own overrides analyse), a frozen constant refused, overrides refused in registered mode, and
    `entry check-result` rejecting a registered result that carries overrides."""
    base = json.loads(Path(ov).read_text(encoding="utf-8")) if ov else {}
    good = work / "good-overrides.json"
    good.write_text(json.dumps(base), encoding="utf-8")
    code, env = evidence(dev_bin, "entry", "analyze", "--entry", e.eid, "--run", run_dir, "--mode", "dry",
                         "--test-overrides", good)
    c.expect(code == 0, f"{e.eid} R: control, the run's own overrides analyse: exit {code} {str(env)[:300]}")
    bad = work / "bad-overrides.json"
    bad.write_text(json.dumps(dict(base, **{e.frozen: 1})), encoding="utf-8")
    code, env = evidence(dev_bin, "entry", "analyze", "--entry", e.eid, "--run", run_dir, "--mode", "dry",
                         "--test-overrides", bad)
    err = ((env or {}).get("error") or {}).get("code", "")
    c.expect(code != 0 and "override" in err, f"{e.eid} R: an override of the frozen {e.frozen} is refused: {code} {err}")
    code, env = evidence(dev_bin, "entry", "analyze", "--entry", e.eid, "--run", run_dir, "--mode", "registered",
                         "--test-overrides", good)
    err = ((env or {}).get("error") or {}).get("code", "")
    c.expect(code == 7 and err == "entry.refused.overrides_registered",
             f"{e.eid} R: test overrides are refused in registered mode: {code} {err}")
    res = work / "registered-result.json"
    res.write_text(json.dumps({"outcome": "support", "mode": "registered", "overrides": base}), encoding="utf-8")
    code, env = evidence(dev_bin, "entry", "check-result", res)
    err = ((env or {}).get("error") or {}).get("code", "")
    c.expect(code == 5 and err == "entry.validation.overrides_registered",
             f"{e.eid} R: a registered result with overrides is rejected: {code} {err}")


def describe_census(c, e, dev_bin, oracle_mod):
    """B1: every constant of `entry describe` that the oracle module has equals the oracle's value (tuples as lists)."""
    code, env = evidence(dev_bin, "entry", "describe", "--entry", e.eid)
    consts = ((env or {}).get("result") or {}).get("constants") or {}
    c.expect(code == 0 and consts, f"{e.eid} R: describe answers ({code})")
    shared = 0
    for name, k in consts.items():
        if not hasattr(oracle_mod, name):
            continue
        shared += 1
        want = json.loads(json.dumps(getattr(oracle_mod, name)))
        c.expect(canon(want) == canon(k["value"]), f"{e.eid} R: constant {name} equals the oracle's: {str(k['value'])[:120]}")
    upper = sorted(n for n in vars(oracle_mod) if n.isupper() and not n.startswith("_") and
                   isinstance(getattr(oracle_mod, n), (str, int, float, list, tuple, dict)))
    c.expect(set(upper) <= set(consts), f"{e.eid} R: every old module constant is described: missing "
                                        f"{sorted(set(upper) - set(consts))}")
    devs = ((env or {}).get("result") or {}).get("deviations")
    c.expect(devs == list(getattr(oracle_mod, "DEVIATIONS", [])), f"{e.eid} R: the deviation notes equal the oracle's")
    return shared


def source_check(c, e, path):
    text = Path(path).read_text(encoding="utf-8")
    n = text.count("\n")
    c.expect(50 <= n <= 120, f"{e.eid} FR-002: the step list is 50-120 lines ({n})")
    defs = [b for b in e.banned if f"def {b}(" in text]
    c.expect(not defs, f"{e.eid} FR-002: no analysis function in the step list: {defs}")
    c.expect(not any(f"import {m}" in text for m in ("subprocess", "socket", "stats", "urllib", "http")),
             f"{e.eid} FR-002: no stats, process or network module")
    c.expect(f'EVIDENCE_ENTRY = "{e.eid}"' in text, f"{e.eid}: the step list names its entry")
    planted = text + f"\n\ndef {e.banned[0]}(x):\n    return x\n"
    c.expect(any(f"def {b}(" in planted for b in e.banned), f"{e.eid}: a planted analysis function is found")


# ------------------------------------------------------------------------------------------------- real runs (S/D)
def real_class(c, e, dev_bin, work, klass):
    """The bounded entry through the runner on two planted roots; equiv compare and the call log."""
    edits, overrides = e.bounds
    text = (ORACLE / f"scripts/experiments/e{e.nn}/analysis.py").read_text(encoding="utf-8")
    for a, b in edits:
        c.expect(text.count(a) == 1, f"{e.eid} {klass}: the oracle has the line to bound: {a}")
        text = text.replace(a, b)
    runs = {}
    for side in ("old", "new"):
        files = dict(e.d_files())
        files["scripts/experiments/validated_methods.json"] = None
        if side == "old":
            files[f"scripts/experiments/e{e.nn}/analysis.py"] = text
            files["scripts/experiments/stats.py"] = (ORACLE / "scripts/experiments/stats.py").read_bytes()
        elif overrides:
            files[f"scripts/experiments/e{e.nn}/test-overrides.json"] = json.dumps(overrides)
        with EP.EntryRoot(e.eid, files) as p:
            r, res = p.run("--seeds", "11", dev_bin=dev_bin, timeout=e.real_timeout)
            c.expect(res is not None, f"{e.eid} {klass} {side}: result written {r.stdout[-300:]} {r.stderr[-800:]}")
            shutil.copytree(p.out, work / f"real-{side}")
            runs[side] = res or {}
    old_dir, new_dir = work / "real-old", work / "real-new"
    print(f"{e.eid} {klass}: real dry runs done (outcome category {runs['new'].get('outcome')}; values not printed)")
    att = [json.loads(x) for x in (new_dir / "attempts.jsonl").read_text(encoding="utf-8").splitlines() if x.strip()] \
        if (new_dir / "attempts.jsonl").is_file() else []
    missing = [a for a in att if a.get("kind") == "technical_failure" and a.get("source") == "studio_output"]
    c.expect(att and not missing, f"{e.eid} {klass}: condition 9, every required key present in the real replies: "
                                  f"{missing[:2]}")
    c.expect(runs["old"].get("outcome") == runs["new"].get("outcome"),
             f"{e.eid} {klass}: same outcome category ({runs['old'].get('outcome')} vs {runs['new'].get('outcome')})")
    diff = RX.call_log_difference(RX.read_listing(old_dir / RX.RECORDED_INDEX), RX.read_listing(new_dir / RX.RECORDED_INDEX))
    c.expect(diff is None, f"{e.eid} {klass}: call log identical (row O10): {diff}")
    if e.real_check:  # entries whose real values differ run to run (E46 timings) check structure instead
        e.real_check(c, old_dir, new_dir, runs)
        return new_dir
    args = ["equiv", "compare", old_dir, new_dir, "--class", klass, "--exclude", "overrides", "--exclude",
            "scripts_r6_sha256", "--out", work / "real-comparison.json"]
    for pat in e.declared:
        args += ["--exclude", pat]
    code, env = evidence(dev_bin, *args)
    res = (env or {}).get("result") or {}
    c.expect(code == 0 and res.get("verdict") == "identical",
             f"{e.eid} {klass}: equiv compare identical: exit {code} {json.dumps(res)[:1500]}")
    for f, data in run_files(old_dir, e.files).items():
        c.expect(run_files(new_dir, e.files).get(f) == data, f"{e.eid} {klass}: {f} byte-identical")
    return new_dir


def main(e, klass="S", missing_key=None, argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--plant-difference", action="store_true")
    ap.add_argument("--skip-real", action="store_true")
    a, rest = ap.parse_known_args(argv)
    dev = EP.args(rest)
    tag = f"r7_equiv_{e.eid.lower()}" + ("_failing_verdict" if a.plant_difference else "")
    c = EP.Checks(tag)
    if ORACLE is None or not dev.dev_bin:
        print(f"{tag}: FAIL needs MG_R7_ORACLE and --studio-core")
        return 1
    oracle_path = ORACLE / f"scripts/experiments/e{e.nn}/analysis.py"
    new_path = REPO / f"scripts/experiments/e{e.nn}/analysis.py"
    sys.path.insert(0, str(ORACLE / "scripts" / "experiments"))  # the oracle's own stats.py for the old side
    work = Path(tempfile.mkdtemp(prefix=f"m8-{e.eid.lower()}-"))
    try:
        source_check(c, e, new_path)
        describe_census(c, e, dev.dev_bin, load(oracle_path, f"{e.eid.lower()}_oracle_census"))
        first_run, first_ov = None, None
        for i, (name, make_sim, overrides) in enumerate(e.scenarios(e.old_test)):
            rec = compare_scenario(c, e, name, lambda n=name: load(oracle_path, f"{e.eid.lower()}_oracle_{n}"), new_path,
                                   make_sim, overrides, dev.dev_bin, work, plant=a.plant_difference and i == 0)
            idx = Path(rec.out_dir) / RX.RECORDED_INDEX
            if first_run is None and idx.is_file() and len(RX.read_listing(idx)) >= e.min_calls and not name.startswith("raise-"):
                first_run, first_ov = Path(rec.out_dir), rec.test_overrides()
            if a.plant_difference:
                break
        if a.plant_difference:  # WILL_FAIL: exit 1 only when the planted difference is the one failure found
            planted = [f for f in c.failures if "result identical" in f and "planted_difference" in f]
            print(f"{tag}: planted difference {'detected' if planted else 'MISSED'}; failures {len(c.failures)}")
            return 1 if planted and len(c.failures) == len(planted) else 0
        c.expect(first_run is not None, f"{e.eid} R: a recorded P run with at least {e.min_calls} calls exists")
        if first_run is not None:
            refusals(c, e, dev.dev_bin, first_run, work, first_ov, missing_key)
            overrides_refused(c, e, dev.dev_bin, first_run, work, first_ov)
        if not a.skip_real and e.bounds is not None and (Path(dev.dev_bin) / ("midigenesis_ws.exe" if os.name == "nt" else "midigenesis_ws")).is_file():
            real_class(c, e, dev.dev_bin, work, klass)
    finally:
        cleanup_temp(work)
    return c.done()


def entry_main(e, **kw):
    """The harness's process exit: a crash under --plant-difference is not the planted verdict (exit 0, so the
    WILL_FAIL test fails)."""
    if "--plant-difference" in sys.argv:
        try:
            return main(e, **kw)
        except Exception as ex:
            print(f"guard crashed: {type(ex).__name__}: {ex}")
            return 0
    return main(e, **kw)
