"""Round 7 M7 (MG-947/948): shared pieces of the E13, E60, E14, E15 and E26 equivalence harnesses
(tests/r6/<entry>/test_<entry>_entry.py), on top of entry_sim.py (the old analysis and the new step list on the same
simulated studio) and entry_plant.py (planted roots through the repository's runner).

- Ctx: SimCtx whose workspace import goes to a responder and is recorded as the runner's setup attempt;
- compare_runs: entry_sim.compare plus the run files, leaving out the step list's kept inputs/ copies;
- refusals: the five MG-909 refusals on a copied run; overrides_refused and describe;
- not_run_case: the runner's not_run record (planted entry text changed after the freeze) old vs new;
- real_compare: a dry run on a planted root with the real binaries, old (oracle text) vs new (test overrides), compared
  with `mg_evidence equiv compare` and the call log.
Planted, synthetic and development inputs only; never registered mode, never the holdout.
"""
import importlib.util
import json
import os
import re
import shutil
import subprocess
from pathlib import Path

import entry_plant as EP
import entry_sim as ES
import run_experiment as RX

ORACLE = Path(os.environ["MG_R7_ORACLE"]) if os.environ.get("MG_R7_ORACLE") else None


def load(path, name):
    spec = importlib.util.spec_from_file_location(name, path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def tool(dev_bin, *args, timeout=600):
    r = subprocess.run([str(Path(dev_bin) / ("mg_evidence.exe" if os.name == "nt" else "mg_evidence")), *map(str, args), "--json"], capture_output=True,
                       timeout=timeout)
    return r.returncode, (json.loads(r.stdout) if r.stdout.strip() else None)


def source_problems(text, banned):
    """The step list is 50-120 lines, imports no process or stats module and defines none of the analysis functions."""
    lines = text.count("\n")
    out = [] if 50 <= lines <= 120 else [f"{lines} lines"]
    out += [f"def {b}" for b in banned if f"def {b}(" in text]
    out += [m for m in ("import subprocess", "import stats", "import statistics") if m in text]
    return out


def source_check(c, eid, path, banned):
    text = Path(path).read_text(encoding="utf-8")
    c.expect(source_problems(text, banned) == [], f"{eid} source: step list checks {source_problems(text, banned)}")
    planted = text + f"\ndef {banned[0]}(x):\n    return x\n"
    c.expect(f"def {banned[0]}" in source_problems(planted, banned), f"{eid} source: a planted {banned[0]} is found")


class Ctx(ES.SimCtx):
    """SimCtx with a workspace-import responder, recorded as the runner's setup attempt (not a studio call)."""

    def __init__(self, *a, importer=None, **k):
        super().__init__(*a, **k)
        self.importer = importer

    def workspace_import(self, config, source, into, seed):
        code, env = self.importer(config, source, into, seed)
        out = json.dumps(env).encode("utf-8") if env is not None else b""
        self._append({"kind": "setup", "program": "midigenesis_ws", "config": config,
                      "args": ["import", self.short(str(source)), "--into", self.short(str(into)), "--format", "mgl",
                               "--seed", str(int(seed))], "exit": code if code is not None else "timeout",
                      "ok": (env or {}).get("ok"), "error_code": ((env or {}).get("error") or {}).get("code"),
                      "envelope_sha256": RX.sha256(out) if out else None})
        return code, env


def run_files(out_dir, skip=("inputs/",)):
    return {k: v for k, v in ES.run_files(out_dir).items() if not k.startswith(skip)}


def rebase(rows, old, new):
    """Listed calls with the old side's root folder in their arguments replaced by the new side's (an absolute path the
    runner does not shorten, such as `mock:<path>`). The long form of each root is rebased too: a temp folder given as a
    Windows 8.3 short name (the RUNNER~1 user folder on CI runners) reaches the call log in its long form."""
    pairs = [(old, new), (str(Path(old).resolve()), str(Path(new).resolve()))]

    def one(x):
        for a, b in pairs:
            x = x.replace(a, b)
        return x
    return [dict(r, argv=[one(x) for x in r["argv"]]) for r in rows]


def compare_runs(co, cn, ro, rn, extra_calls=None, plant=False):
    """The differences of two simulated runs: result, exclusions, checks, call log (old root rebased onto the new) and
    run files (inputs/ left out). plant=True changes one field of the new result first (the failing-verdict guard)."""
    if plant:
        rn = dict(rn or {}, planted_difference=True)
    want = lambda rows: rebase(extra_calls(rows) if extra_calls else rows, str(co.root), str(cn.root))  # noqa: E731
    diffs = ES.compare(co, cn, ro, rn, extra_calls=want, files=False)
    if plant:  # the result line is cut at 700 characters; name the planted key on the result difference
        diffs = [f"(planted_difference) {d}" if d.startswith("result:") else d for d in diffs]
    fo, fn = run_files(co.out_dir), run_files(cn.out_dir)
    for name in sorted(set(fo) | set(fn)):
        if fo.get(name) != fn.get(name):
            diffs.append(f"run file {name}: old {len(fo.get(name) or b'')} bytes, new {len(fn.get(name) or b'')} bytes")
    return diffs


def copy_run(src, work, name, mutate):
    d = Path(work) / name
    shutil.copytree(src, d)
    mutate(d)
    return d


def listing(d):
    return RX.read_listing(Path(d) / RX.RECORDED_INDEX)


def write_listing(d, rows):
    (Path(d) / RX.RECORDED_INDEX).write_text("".join(json.dumps(x) + "\n" for x in rows), encoding="utf-8")


def rewrite_call(d, row, change):
    """Replace a recorded call's envelope with change(envelope) and fix its listed sha256 (a real-shaped plant)."""
    env = json.loads((Path(d) / row["path"]).read_bytes())
    data = json.dumps(change(env)).encode("utf-8")
    (Path(d) / row["path"]).write_bytes(data)
    write_listing(d, [dict(r, sha256=RX.sha256(data)) if r["call"] == row["call"] else r for r in listing(d)])


def analyze_dir(dev_bin, eid, d, overrides=None):
    args = ["entry", "analyze", "--entry", eid, "--run", d, "--mode", "dry"]
    if overrides is not None:
        p = Path(d) / "test-overrides.json"
        p.write_text(json.dumps(overrides), encoding="utf-8")
        args += ["--test-overrides", p]
    return tool(dev_bin, *args)


def refusals(c, eid, dev_bin, run, work, pick, unit, overrides=None):
    """The MG-909 refusals on copies of a run: hash mismatch, missing and unlisted give a technical-failure record and
    exclude `unit`; no listing and another run id refuse the analysis."""
    first = pick(run)
    for reason, mutate in (("recorded.hash_mismatch", lambda d: (d / pick(d)["path"]).write_bytes(b"{}")),
                           ("recorded.missing", lambda d: (d / pick(d)["path"]).unlink()),
                           ("recorded.unlisted", lambda d: write_listing(d, [x for x in listing(d)
                                                                            if x["call"] != first["call"]]))):
        code, e = analyze_dir(dev_bin, eid, copy_run(run, work, reason, mutate), overrides)
        r = (e or {}).get("result") or {}
        c.expect(code == 0 and reason in [t["reason"] for t in r.get("technical_failures", [])] and
                 any(x["unit"] == unit and reason in x["reason"] for x in r.get("exclusions", [])),
                 f"{eid} P: {reason} -> technical failure and {unit} excluded: {code} {str(e)[:500]}")
    code, e = analyze_dir(dev_bin, eid, copy_run(run, work, "no_manifest", lambda d: (d / RX.RECORDED_INDEX).unlink()),
                          overrides)
    c.expect(code == 7 and e["error"]["code"] == "entry.refused.recorded.no_manifest", f"{eid} P: no_manifest: {e}")

    def other(d):
        s = json.loads((d / "steps.json").read_text(encoding="utf-8"))
        s["run_id"] = "another-run"
        (d / "steps.json").write_text(json.dumps(s), encoding="utf-8")
    code, e = analyze_dir(dev_bin, eid, copy_run(run, work, "other_run", other), overrides)
    c.expect(code == 7 and e["error"]["code"] == "entry.refused.recorded.other_run", f"{eid} P: other_run: {e}")


def describe(dev_bin, eid):
    code, e = tool(dev_bin, "entry", "describe", "--entry", eid)
    r = e["result"]
    return ({n: v["value"] for n, v in r["constants"].items()},
            {n for n, v in r["constants"].items() if v["overridable"]}, r["deviations"])


def overrides_refused(c, eid, dev_bin, work, fixed, ok):
    """A fixed constant is refused, the override mode is refused in registered mode, a registered result with
    overrides is rejected."""
    work = Path(work)
    work.mkdir(parents=True, exist_ok=True)
    (work / "bad.json").write_text(json.dumps({fixed: 1}), encoding="utf-8")
    code, e = tool(dev_bin, "entry", "describe", "--entry", eid, "--test-overrides", work / "bad.json")
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.override_fixed", f"{eid}: fixed {fixed} refused")
    (work / "ok.json").write_text(json.dumps(ok), encoding="utf-8")
    code, e = tool(dev_bin, "entry", "analyze", "--entry", eid, "--run", work, "--mode", "registered",
                   "--test-overrides", work / "ok.json")
    c.expect(code == 7 and e["error"]["code"] == "entry.refused.overrides_registered", f"{eid}: registered refused")
    (work / "res.json").write_text(json.dumps({"outcome": "null", "mode": "registered", "overrides": ok}),
                                   encoding="utf-8")
    code, e = tool(dev_bin, "entry", "check-result", work / "res.json")
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.overrides_registered",
             f"{eid}: result check rejects overrides")


def not_run_case(c, eid, dev_bin, old_files, new_files):
    """The runner's not_run record for a planted root whose entry text changed after the freeze (freeze_mismatch):
    identical old and new (the runner refuses before any analysis line runs)."""
    out = {}
    for side, files in (("old", old_files), ("new", new_files)):
        with EP.EntryRoot(eid, files) as p:
            f = p.root / EP.EXPERIMENTS
            text = f.read_text(encoding="utf-8")
            at = text.rindex("the ")
            f.write_text(text[:at] + "thee " + text[at + 4:], encoding="utf-8")
            _, res = p.run(dev_bin=dev_bin)
            out[side] = {k: (res or {}).get(k) for k in ("outcome", "reason")}
    c.expect(out["old"] == out["new"] and out["old"]["outcome"] == "not_run",
             f"{eid} not_run: same runner record old and new: {out}")


REVISION = re.compile(r"rev_[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}")


def canonical_calls(rows):
    """Listed calls with workspace revision ids (time-ordered UUIDs the studio makes per run) replaced by `rev_*`."""
    return [dict(r, argv=[REVISION.sub("rev_*", x) for x in r["argv"]]) for r in rows]


def real_compare(c, eid, dev_bin, work, old_files, new_files, excludes=(), declared_calls=None, timeout=1500):
    """A dry run of the entry on two planted roots with the real binaries: equiv compare (identical) and the call log
    (declared_calls(old listing) gives the expected new listing; revision ids compared as `rev_*`). Returns the new run
    folder."""
    runs, roots = {}, {}
    for side, files in (("old", old_files), ("new", new_files)):
        with EP.EntryRoot(eid, files) as p:
            roots[side] = str(p.root)
            r, res = p.run(dev_bin=dev_bin, timeout=timeout)
            c.expect(res is not None, f"{eid} real {side}: result written {r.stdout[-300:]} {r.stderr[-800:]}")
            shutil.copytree(p.out, Path(work) / f"real-{side}")
            runs[side] = res or {}
    old_dir, new_dir = Path(work) / "real-old", Path(work) / "real-new"
    c.expect(runs["old"].get("outcome") == runs["new"].get("outcome"),
             f"{eid} real: same outcome ({runs['old'].get('outcome')} vs {runs['new'].get('outcome')})")
    args = ["equiv", "compare", old_dir, new_dir, "--class", "S", "--exclude", "overrides", "--exclude",
            "scripts_r6_sha256", "--out", Path(work) / "real-comparison.json"]
    for pat in excludes:
        args += ["--exclude", pat]
    code, env = tool(dev_bin, *args)
    res = (env or {}).get("result") or {}
    c.expect(code == 0 and res.get("verdict") == "identical",
             f"{eid} real: equiv compare identical: exit {code} {json.dumps(res)[:1500]}")
    want = listing(old_dir) if (old_dir / RX.RECORDED_INDEX).is_file() else []
    if declared_calls:
        want = declared_calls(want)
    want = rebase(want, roots["old"], roots["new"])  # absolute paths the runner does not shorten (mock:<path>)
    got = listing(new_dir) if (new_dir / RX.RECORDED_INDEX).is_file() else []
    diff = RX.call_log_difference(canonical_calls(want), canonical_calls(got))
    c.expect(diff is None, f"{eid} real: call log as declared: {diff}")
    return new_dir


def finish(c, tag, plant):
    """The exit of a harness: with --plant-difference only a detected planted difference fails (WILL_FAIL guard)."""
    if plant:
        planted = [f for f in c.failures if "planted_difference" in f]
        print(f"{tag}: planted difference {'detected' if planted else 'MISSED'}; failures {len(c.failures)}")
        return 1 if planted and len(c.failures) == len(planted) else 0
    return c.done()
