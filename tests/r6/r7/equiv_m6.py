"""research.r7_equiv_e05 / e08 / e09 / e11 / e10 (MG-945, MG-946, Round 7 M6): an entry's step list plus `mg_evidence
entry analyze` against the old analysis (the oracle export of scripts/experiments/eNN at the pre-migration revision,
MG_R7_ORACLE).

Both sides run in this process through the repository runner's own Context (recording, exclusions, technical failures,
kept songs), on the same planted root and the same run folder path, one after the other. Studio, workspace-import and
legacy calls go to a hook: a planted studio (P: outcomes chosen per unit, the old tests' simulated stores), the slot's
real binaries (S: development songs and synthetic plans under main-NN names, non-registered seeds) or, for E08, a
replay of a recorded real run (calls, replies and clock readings served in call order to the old module). mg_evidence
always runs for real. Compared: the result (exact, then `mg_evidence equiv compare --class S` with `overrides`
excluded), every file the analysis writes, byte for byte, the exclusions and technical failures of the attempt log, the
call log (argv, order, count) and the kept songs. Also: the source check of the step list, the describe census against
the oracle's constants, condition 9 (every key the C++ reads appears in a real capture, tests/evidence/entries/m6/real,
sha256 manifest), the MG-909 refusals, missing required keys (exit 5) and overrides. Offline only, never registered,
never the holdout.

`--planted-failure` plants one differing result field in the first comparison: the run must then fail
(research.r7_equiv_eNN_failing_verdict, WILL_FAIL).
"""
import importlib.util
import json
import math
import os
import random
import shutil
import subprocess
import sys
import tempfile
import time
import types
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "runner"))
import entry_plant as EP  # noqa: E402  (puts scripts/experiments on sys.path)
import run_experiment as RX  # noqa: E402

REAL = HERE.parents[2] / "tests" / "evidence" / "entries" / "m6" / "real"
SONG_DIR = "tests/fixtures/r6/main/songs"
SIDECAR_DIR = "tests/fixtures/r6/main/sidecars"
PLANT = {"on": False}
HELP_ALL = ("plan lint", "plan apply", "lab rank", "metrics", "adherence", "info", "branch create", "branch merge",
            "revision show")
KEYS = {  # condition 9: keys the C++ reads (required or optional), per real capture
    "E05": {"help": [("result", "commands", 0, "id")], "plan_lint_invalid": [("error", "code")],
            "plan_apply_refused": [("error", "code")]},
    "E08": {"help": [("result", "commands", 0, "id")], "info": [("revision",)], "plan_apply_project": [("revision",)],
            "plan_apply_branch": [("revision",)], "branch_merge": [("revision",)],
            "revision_show_revision": [("result", k) for k in ("revision", "content_hash", "score_hash", "parents")],
            "revision_show_branch": [("result", k) for k in ("revision", "content_hash", "score_hash", "parents")],
            "revision_show_missing": [("error", "code")]},
    "E09": {"help": [("result", "commands", 0, "id")],
            "lab_rank_composite_seed": [("result", "objectives"), ("result", "ranking", "order", 0, "id"),
                                        ("result", "ranking", "order", 0, "score")],
            "metrics": [("result", "values")]},
    "E11": {"help": [("result", "commands", 0, "id")], "adherence_input": [("result", "outcome")],
            **{f"lab_rank_{r}": [("result", "objectives", 0, "metric"), ("result", "objectives", 0, "sense"),
                                 ("result", "missing_objectives"), ("result", "ranking", "order", 0, "values"),
                                 ("result", "ranking", "order", 0, "id")]
               for r in ("pareto", "composite", "chebyshev", "sweep")}},
    "E10": {"help": [("result", "commands", 0, "id")], "adherence_score": [("result", "score_vs_plan")],
            "campaign_job_result": [("bestScore",), ("generationsRun",), ("flagged",)]},
}
BANNED = {"E05": ("make_items", "classify", "rate_row", "discover", "unknown_keyword", "bad_note", "_pick", "_sub"),
          "E08": ("script", "calibrate", "run_history", "prepare_step", "accept", "target"),
          "E09": ("composite_row", "per_metric", "icc_row", "num", "failed", "discover"),
          "E11": ("pools", "tau", "non_dominated", "census_pool", "objectives_of", "required", "cand_id", "rank_cell",
                  "pool_pass"),
          "E10": ("request", "campaign", "pass_rate", "events", "shares", "contrast", "raw_table", "run_arm",
                  "failed")}


# ------------------------------------------------------------------------------------------------------------ tools
def tool(dev_bin, *args):
    r = subprocess.run([str(Path(dev_bin) / ("mg_evidence.exe" if os.name == "nt" else "mg_evidence")), *map(str, args), "--json"], capture_output=True,
                       timeout=900)
    return r.returncode, (json.loads(r.stdout) if r.stdout.strip() else None)


def source_problems(text, eid):
    lines = text.count("\n")
    out = [] if 50 <= lines <= 120 else [f"{lines} lines"]
    out += [f"def {b}" for b in BANNED[eid] if f"def {b}(" in text]
    out += [f"import {m}" for m in ("stats", "random", "statistics", "hashlib", "re", "math", "subprocess")
            if f"\nimport {m}\n" in text]
    return out


def module(text, name, path):
    mod = types.ModuleType(name)
    mod.__file__ = str(path)
    exec(compile(text, str(path), "exec"), mod.__dict__)
    return mod


def bound(c, text, pairs, label):
    for old, new in pairs:
        c.expect(text.count(old) == 1, f"{label}: the oracle has the line to bound: {old[:70]}")
        text = text.replace(old, new)
    return text


def env_ok(result=None, **top):
    return dict({"ok": True, "result": result if result is not None else {}}, **top)


def env_err(code):
    return {"ok": False, "error": {"code": code, "message": "planted"}}


def help_env(catalog=HELP_ALL):
    return env_ok({"commands": [{"id": c} for c in catalog]})


def synthetic_plan(seed):
    """A synthetic plan from the pop development template: tempo, key and section energies from a non-registered
    seed (S)."""
    rng = random.Random(seed)
    out = []
    for ln in (EP.REPO / "tests/fixtures/mgl/genres/pop.mgl").read_text(encoding="utf-8").splitlines():
        if ln.startswith("TEMPO "):
            ln = f"TEMPO {rng.randint(84, 140)}"
        elif ln.startswith("KEY "):
            ln = "KEY " + rng.choice(["C_MAJOR", "G_MAJOR", "A_MINOR", "D_MINOR"])
        elif ln.startswith("SECTION") and "ENERGY " in ln:
            head, rest = ln.split("ENERGY ", 1)
            ln = head + f"ENERGY {rng.randint(2, 9) / 10:g}" + rest[rest.index(";"):]
        out.append(ln.replace("HARMONY verse", "HARMONY main"))  # E05 bad_chord edits `HARMONY main { ...`
    return "\n".join(out) + "\n"


GENRES = ("pop", "rock", "rnb", "lofi_hiphop", "trap")


def dev_songs(n=24, only=None):
    """main-01..main-NN: the development genre fixtures, then synthetic plans (never the R6-004 songs)."""
    out = {}
    for i in range(1, n + 1):
        if only:
            text = (EP.REPO / f"tests/fixtures/mgl/genres/{only}.mgl").read_text(encoding="utf-8")
        elif i <= len(GENRES) * 2:
            text = (EP.REPO / f"tests/fixtures/mgl/genres/{GENRES[(i - 1) % len(GENRES)]}.mgl").read_text(encoding="utf-8")
        else:
            text = synthetic_plan(9000 + i)
        out[f"main-{i:02d}"] = text
    return out


def sidecar(name, genre, tempo=100, key="C major", metre="4/4"):
    return {"schema": "midigenesis.r6.brief_targets.v1", "brief_id": name, "tempo_bpm": {"value": tempo,
            "stated_in_text": True}, "metre": {"value": metre, "stated_in_text": True},
            "key": {"value": key, "stated_in_text": True}, "length_bars": {"value": 32, "stated_in_text": False},
            "sections": {"value": [{"name": "verse", "bars": 8}, {"name": "chorus", "bars": 8}],
                         "stated_in_text": True}, "hints": {"genre": genre}}


def make_root(work, eid, songs, sidecars=None, overrides=None):
    root = work / "root"
    shutil.rmtree(root, ignore_errors=True)
    for name, text in songs.items():
        p = root / SONG_DIR / f"{name}.mgl"
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes(text.encode("utf-8"))
    for name, doc in (sidecars or {}).items():
        p = root / SIDECAR_DIR / f"{name}.targets.json"
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(json.dumps(doc, indent=1), encoding="utf-8")
    if overrides is not None:
        p = root / "scripts/experiments" / f"e{eid[1:]}" / "test-overrides.json"
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(json.dumps(overrides), encoding="utf-8")
    return root


# ------------------------------------------------------------------------------------------------- the two sides
class Hook:
    """Stands in for the runner module's `subprocess`: mg_evidence and (reply None) every call run for real; else a
    studio, workspace-import or legacy call goes to reply(kind, args, timeout) -> (exit or "timeout", envelope dict,
    bytes or text)."""

    def __init__(self, reply):
        self.reply = reply

    def __getattr__(self, name):
        return getattr(subprocess, name)

    def run(self, cmd, input=None, capture_output=True, timeout=None, env=None, cwd=None, **kw):
        name = Path(cmd[0]).stem
        if name == "mg_evidence" or self.reply is None:
            return subprocess.run(cmd, input=input, capture_output=capture_output, timeout=timeout, env=env, cwd=cwd)
        cmd = [str(a) for a in cmd]
        if name == "midigenesis_ws" and cmd[1] == "studio":
            kind, args = "studio", [a for a in cmd[2:] if a != "--json"]
        elif name == "midigenesis_ws":
            kind, args = "import", [a for a in cmd[1:] if a != "--json"]
        else:
            kind, args = "legacy", cmd[1:]
        code, out = self.reply(kind, args, timeout)
        if code == "timeout":
            raise subprocess.TimeoutExpired(cmd, timeout)
        if isinstance(out, str):
            out = out.encode("utf-8")
        elif out is not None and not isinstance(out, bytes):
            out = json.dumps(out).encode("utf-8")
        return subprocess.CompletedProcess(cmd, code, out or b"", b"")


class Entry:
    def __init__(self, eid):
        self.id, self.number = eid, eid[1:]


class Side:
    def __init__(self, res, err, folder):
        self.res, self.err, self.folder = res, err, folder
        self.out, self.songs = folder / "out", folder / "r1" / "songs"

    def attempts(self, kind):
        lines = [json.loads(x) for x in (self.out / "attempts.jsonl").read_text(encoding="utf-8").splitlines() if x]
        return [{k: v for k, v in x.items() if k != "seq"} for x in lines if x["kind"] == kind]


def run_side(dev_bin, eid, mod, root, work, label, reply, ctx_cls=None, clock=None):
    run = work / "run"
    shutil.rmtree(run, ignore_errors=True)
    out = run / "out"
    out.mkdir(parents=True)
    ctx = (ctx_cls or RX.Context)(root, Entry(eid), "dry", False, [7], out, {"release": Path(dev_bin)}, None,
                                  run / "r1" / "songs")
    if clock is not None:
        mod.time = clock
    saved, RX.subprocess = RX.subprocess, Hook(reply)
    try:
        res, err = mod.analyze(ctx), None
    except Exception as e:  # the runner records a raising analysis as a run technical failure (not_run)
        res, err = None, f"{type(e).__name__}: {str(e)[:300]}"
    finally:
        RX.subprocess = saved
    dest = work / label
    shutil.rmtree(dest, ignore_errors=True)
    run.rename(dest)
    return Side(json.loads(json.dumps(res)) if res is not None else None, err, dest)


def sides(c, dev_bin, eid, old_text, oracle_path, root, work, reply, ctx_cls=None, clock=None, figures=None):
    """Old then new on the same root and run folder path."""
    out = {}
    for label in ("old", "new"):
        if figures is not None:
            sys.modules["paper_figures"] = types.SimpleNamespace(FIGURES=figures)
        else:
            sys.modules.pop("paper_figures", None)
        if label == "old":
            mod = module(old_text, f"m6_old_{eid}", oracle_path)
        else:
            rel = f"scripts/experiments/e{eid[1:]}/analysis.py"
            mod = module((EP.REPO / rel).read_text(encoding="utf-8"), f"m6_new_{eid}", EP.REPO / rel)
        out[label] = run_side(dev_bin, eid, mod, root, work, label, reply() if callable(reply) else reply, ctx_cls,
                              clock() if callable(clock) else clock)
    sys.modules.pop("paper_figures", None)
    return out["old"], out["new"]


def compare(c, dev_bin, label, old, new, files=(), songs=False, recorded_bytes=True):
    """Old and new: same result (or both raise), same written files, exclusions, technical failures, call log."""
    if old.err or new.err:
        c.expect(bool(old.err) and bool(new.err), f"{label}: both sides raise (a run technical failure): old "
                                                  f"{old.err} new {new.err}")
        return
    ro, rn = old.res, dict(new.res)
    c.expect("overrides" in rn and "overrides" not in ro, f"{label}: overrides in the new result only")
    rn.pop("overrides", None)
    if PLANT["on"]:
        PLANT["on"] = False
        rn = dict(rn, outcome="planted_difference")
        same = json.dumps(ro, sort_keys=True) == json.dumps(rn, sort_keys=True)
        c.expect(same, f"{label}: result identical (planted failing verdict): {first_difference(ro, rn)}")
        raise SystemExit(c.done())
    same = json.dumps(ro, sort_keys=True) == json.dumps(rn, sort_keys=True)
    print(f"{label}: outcome {ro.get('outcome')}")
    c.expect(same, f"{label}: result identical ({ro.get('outcome')} / {rn.get('outcome')}): "
                   f"{first_difference(ro, rn)}")
    for side, res in (("old", ro), ("new", rn)):
        (side_dir := old.folder.parent / f"cmp-{side}").mkdir(parents=True, exist_ok=True)
        (side_dir / "result.json").write_text(json.dumps(res, sort_keys=True), encoding="utf-8")
        src = (old if side == "old" else new).out / "raw.json"
        if src.is_file():
            shutil.copyfile(src, side_dir / "raw.json")
    code, env = tool(dev_bin, "equiv", "compare", old.folder.parent / "cmp-old", old.folder.parent / "cmp-new",
                     "--class", "S", "--exclude", "overrides")
    res = (env or {}).get("result") or {}
    c.expect(code == 0 and res.get("verdict") == "identical", f"{label}: equiv compare identical: exit {code} "
                                                              f"{json.dumps(res)[:600]}")
    names = sorted({p.relative_to(old.out).as_posix() for pat in files for p in old.out.glob(pat) if p.is_file()} |
                   {p.relative_to(new.out).as_posix() for pat in files for p in new.out.glob(pat) if p.is_file()})
    bad = [n for n in names if not ((old.out / n).is_file() and (new.out / n).is_file() and
                                    (old.out / n).read_bytes() == (new.out / n).read_bytes())]
    c.expect(not bad, f"{label}: {len(names)} written files byte-identical {bad[:4]}")
    for kind in ("exclusion", "technical_failure"):
        a, b = old.attempts(kind), new.attempts(kind)
        c.expect(a == b, f"{label}: same {kind} records ({len(a)}): {[x for x in a if x not in b][:2]} "
                         f"{[x for x in b if x not in a][:2]}")
    lo, ln = RX.read_listing(old.out / RX.RECORDED_INDEX), RX.read_listing(new.out / RX.RECORDED_INDEX)
    c.expect(RX.call_log_difference(lo, ln) is None and [x["exit"] for x in lo] == [x["exit"] for x in ln],
             f"{label}: call log identical ({len(lo)} calls): {RX.call_log_difference(lo, ln)}")
    if recorded_bytes:
        c.expect(all((old.out / x["path"]).read_bytes() == (new.out / x["path"]).read_bytes() for x in lo),
                 f"{label}: recorded replies identical")
    if songs:
        idx = [sorted((s.songs / "index.csv").read_text(encoding="utf-8").splitlines()) if (s.songs / "index.csv")
               .is_file() else [] for s in (old, new)]
        c.expect(idx[0] == idx[1], f"{label}: songs/index.csv identical ({len(idx[0])} lines)")


def first_difference(a, b, path="result"):
    if type(a) is not type(b) and not (isinstance(a, (int, float)) and isinstance(b, (int, float))):
        return f"{path}: {str(a)[:120]} != {str(b)[:120]}"
    if isinstance(a, dict):
        for k in sorted(set(a) | set(b)):
            if k not in a or k not in b:
                return f"{path}.{k}: only in {'new' if k in b else 'old'}"
            d = first_difference(a[k], b[k], f"{path}.{k}")
            if d:
                return d
        return None
    if isinstance(a, list):
        if len(a) != len(b):
            return f"{path}: length {len(a)} != {len(b)}"
        for i, (x, y) in enumerate(zip(a, b)):
            d = first_difference(x, y, f"{path}[{i}]")
            if d:
                return d
        return None
    return None if a == b and repr(a) == repr(b) else f"{path}: {a!r} != {b!r}"


# --------------------------------------------------------------------------------- planted recorded runs (refusals)
def analyze_run(dev_bin, d, eid, overrides=None, mode="dry"):
    args = ["entry", "analyze", "--entry", eid, "--run", d, "--mode", mode]
    if overrides is not None:
        (d / "ovr.json").write_text(json.dumps(overrides), encoding="utf-8")
        args += ["--test-overrides", d / "ovr.json"]
    return tool(dev_bin, *args)


def copy_run(side, name):
    d = side.folder.parent / name / "out"  # same depth as the run folder: steps.json `root` stays valid
    shutil.rmtree(d.parent, ignore_errors=True)
    shutil.copytree(side.out, d)
    return d


def unlist(d, call):
    p = d / RX.RECORDED_INDEX
    rows = [ln for ln in p.read_text(encoding="utf-8").splitlines() if json.loads(ln)["call"] != call]
    p.write_text("".join(ln + "\n" for ln in rows), encoding="utf-8")


def common_p(c, dev_bin, eid, side, overrides, call):
    """The MG-909 refusals of a unit's recorded call (a technical-failure record or the whole analysis refused,
    exit 7), no_manifest, other_run, overrides in registered mode and the registered-result check."""
    rel = f"recorded/call-{call:04d}.json"
    for reason, mutate in (("recorded.hash_mismatch", lambda d: (d / rel).write_bytes(b"{}")),
                           ("recorded.missing", lambda d: (d / rel).unlink()),
                           ("recorded.unlisted", lambda d: unlist(d, call))):
        d = copy_run(side, reason.replace(".", "-"))
        mutate(d)
        code, e = analyze_run(dev_bin, d, eid, overrides)
        tf = ((e or {}).get("result") or {}).get("technical_failures") or []
        ok = (code == 0 and any(t["reason"] == reason and t["source"] == "recorded_input" for t in tf)) or (
            code == 7 and e["error"]["code"] == f"entry.refused.{reason}")
        c.expect(ok, f"P {eid}: {reason} of call {call} -> technical failure record or refusal: {code} {str(e)[:400]}")
    d = copy_run(side, "no-manifest")
    (d / RX.RECORDED_INDEX).unlink()
    code, e = analyze_run(dev_bin, d, eid, overrides)
    c.expect(code == 7 and e["error"]["code"] == "entry.refused.recorded.no_manifest", f"P {eid}: no_manifest {e}")
    d = copy_run(side, "other-run")
    steps = json.loads((d / "steps.json").read_text(encoding="utf-8"))
    (d / "steps.json").write_text(json.dumps(dict(steps, run_id="r2")), encoding="utf-8")
    code, e = analyze_run(dev_bin, d, eid, overrides)
    c.expect(code == 7 and e["error"]["code"] == "entry.refused.recorded.other_run", f"P {eid}: other_run {e}")
    code, e = analyze_run(dev_bin, copy_run(side, "registered"), eid, overrides, mode="registered")
    c.expect(code == 7 and e["error"]["code"] == "entry.refused.overrides_registered",
             f"P {eid}: overrides refused in registered mode {e}")
    w = side.folder.parent
    (w / "res.json").write_text(json.dumps({"outcome": "null", "mode": "registered", "overrides": {}}), encoding="utf-8")
    code, e = tool(dev_bin, "entry", "check-result", w / "res.json")
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.overrides_registered",
             f"P {eid}: the result check rejects a registered result with overrides {e}")
    base = [{"program": "p", "config": "release", "argv": [a]} for a in "abc"]
    c.expect(RX.call_log_difference(base, base + [base[0]])["kind"] == "extra" and
             RX.call_log_difference(base, [base[1], base[0], base[2]])["kind"] == "reordered",
             f"P {eid}: planted extra and reordered calls give their record")


def missing_key(c, dev_bin, eid, side, call, drop, overrides):
    """Condition 10: a required studio key missing from a recorded reply -> exit 5 naming the key and the file."""
    d = copy_run(side, "missing-key")
    rel = f"recorded/call-{call:04d}.json"
    doc = json.loads((d / rel).read_bytes())
    v = doc
    for k in drop[:-1]:
        v = v[k]
    del v[drop[-1]]
    data = json.dumps(doc).encode("utf-8")
    (d / rel).write_bytes(data)
    p = d / RX.RECORDED_INDEX
    rows = [json.loads(x) for x in p.read_text(encoding="utf-8").splitlines()]
    for x in rows:
        if x["call"] == call:
            x["sha256"] = RX.sha256(data)
    p.write_text("".join(json.dumps(x) + "\n" for x in rows), encoding="utf-8")
    code, e = analyze_run(dev_bin, d, eid, overrides)
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.missing_key" and drop[-1] in e["error"]["message"]
             and rel in e["error"]["message"], f"P {eid}: missing {'.'.join(map(str, drop))} -> exit 5 {e}")


def census(c, dev_bin, eid, oracle, names, extra=None, overridable=()):
    code, e = tool(dev_bin, "entry", "describe", "--entry", eid)
    k = {n: v["value"] for n, v in e["result"]["constants"].items()}
    for name in names:
        c.expect(k.get(name) == json.loads(json.dumps(getattr(oracle, name))), f"describe {eid}: {name} equals the old "
                                                                               "constant")
    for name, value in (extra or {}).items():
        c.expect(k.get(name) == json.loads(json.dumps(value)), f"describe {eid}: {name} equals the old value")
    over = {n for n, v in e["result"]["constants"].items() if v["overridable"]}
    c.expect(over == set(overridable), f"describe {eid}: overridable {sorted(over)}")
    c.expect(e["result"]["deviations"] == list(getattr(oracle, "DEVIATIONS", ())), f"describe {eid}: deviation notes")
    return k


# ------------------------------------------------------------------------------------------------------------- E05
def e05_sim(valid, catalog=("plan lint", "plan apply"), passes=(), internal=(), crash=(), invisible=(),
            apply_crash=()):
    def reply(kind, args, timeout):
        if args == ["--help"]:
            return 0, help_env(catalog)
        item = Path(args[args.index("--mgl") + 1]).stem
        if args[:2] == ["plan", "apply"]:
            if item in apply_crash:
                return 3221225477, None
            return (0, env_ok()) if item in invisible else (4, env_err("studio.validation.mgl"))
        if item in crash:
            return "timeout" if item.endswith("-01") else 3221225477, None
        if item in internal:
            return 1, env_err("studio.internal")
        if (item.rsplit("-", 1)[0] in valid) != (item in passes):
            return 0, env_ok({"errors": 0})
        return 4, env_err("studio.validation.mgl")
    return reply


def e05(c, dev_bin, oracle, oracle_text, oracle_path, work):
    census(c, dev_bin, "E05", oracle, ("SONGS", "BRIEFS", "PER_CLASS", "P0", "RAW_TABLE_NOT_REPRESENTABLE"),
           {"CLASSES": [[n, label] for n, label, _ in oracle.CLASSES], "SEED_BASE": 20261203, "SEED_STRIDE": 1000,
            "SEED_SHIFT": 0}, overridable=("PER_CLASS", "SEED_SHIFT"))
    step = (EP.REPO / "scripts/experiments/e05/analysis.py").read_text(encoding="utf-8")
    c.expect(module(step, "m6_e05_attr", EP.REPO / "x.py").RAW_TABLE_NOT_REPRESENTABLE ==
             oracle.RAW_TABLE_NOT_REPRESENTABLE, "E05: the step list keeps RAW_TABLE_NOT_REPRESENTABLE verbatim")
    valid = {f.__name__ for f in oracle.VALID}
    songs = dev_songs()
    # generator identity (input construction only: no studio call, no estimate) at the registered formula and shifted
    for shift, per in ((0, 50), (10000000, 6)):
        w = work / f"gen-{shift}"
        root = make_root(w, "E05", songs)
        old = module(bound(c, oracle_text, [("PER_CLASS = 50", f"PER_CLASS = {per}"),
                                            ("random.Random(seed))", f"random.Random(seed + {shift}))")], "E05 gen"),
                     "m6_e05_gen", oracle_path)
        items = old.make_items(root, w / "old-items")
        out = w / "new" / "out"
        out.mkdir(parents=True)
        (out / "steps.json").write_text(json.dumps({"schema": "mg.entry.steps/1", "run_id": "r1", "entry": "E05",
                                                    "root": os.path.relpath(root, out).replace(os.sep, "/")}))
        (w / "ovr.json").write_text(json.dumps({"PER_CLASS": per, "SEED_SHIFT": shift}))
        code, e = tool(dev_bin, "entry", "step", "--entry", "E05", "--step", "items", "--run", out, "--mode", "dry",
                       "--test-overrides", w / "ovr.json")
        got = ((e or {}).get("result") or {}).get("result", {}).get("items", [])
        want = [{"id": x["id"], "class": x["class"], "label": x["label"], "song": x["song"], "seed": x["seed"],
                 "sha256": x["sha256"]} for x in items]
        c.expect(code == 0 and [{k: x[k] for k in want[0]} for x in got] == want and
                 all((out / x["file"]).read_bytes() == (w / "old-items" / f"{x['id']}.mgl").read_bytes() for x in got),
                 f"E05 generator: {len(want)} items of 18 classes identical to the oracle's make_items (shift {shift}, "
                 f"{per} per class): exit {code} {str(e)[:300] if code else ''}")
        c.expect(len({x["class"] for x in got}) == 18, f"E05 generator: 18 of 18 classes (shift {shift})")
    ovr = {"PER_CLASS": 6, "SEED_SHIFT": 10000000}
    old_text = bound(c, oracle_text, [("PER_CLASS = 50", "PER_CLASS = 6"),
                                      ("random.Random(seed))", "random.Random(seed + 10000000))")], "E05")
    files = ("items.json", "per-class.json", "items/*.mgl")
    scenarios = [
        ("all-correct", {}),
        ("false-passes", {"passes": [f"{n}-{i:02d}" for n in ("bad_note", "bad_key", "bad_chord") for i in range(6)]}),
        ("mixed", {"passes": ["title-01", "bad_note-00"], "invisible": ["bad_key-01"], "internal": ["bad_meter-00"],
                   "crash": ["tempo_range-02", "tempo_range-01"], "apply_crash": ["bad_note-03"]}),
        ("no-lint", {"catalog": ("plan apply",)}),
        ("no-invalid-observed", {"crash": [f"{n.__name__}-{i:02d}" for n in oracle.INVALID for i in range(6)]}),
    ]
    first = None
    for name, kw in scenarios:
        w = work / name
        root = make_root(w, "E05", songs, overrides=ovr)
        old, new = sides(c, dev_bin, "E05", old_text, oracle_path, root, w, lambda: e05_sim(valid, **kw))
        compare(c, dev_bin, f"P E05 {name}", old, new, files)
        first = first or new
    w = work / "raise"
    root = make_root(w, "E05", dev_songs(only="trap"), overrides=ovr)
    old, new = sides(c, dev_bin, "E05", old_text, oracle_path, root, w, lambda: e05_sim(valid))
    compare(c, dev_bin, "P E05 class applies to no song", old, new)
    c.expect(new.err is not None and "class_not_applicable" in new.err, f"E05: exit 5 class_not_applicable {new.err}")
    common_p(c, dev_bin, "E05", first, ovr, call=3)
    missing_key(c, dev_bin, "E05", first, 1, ("result", "commands"), ovr)
    w = work / "s-real"
    root = make_root(w, "E05", songs, overrides={"PER_CLASS": 2, "SEED_SHIFT": 10000000})
    old_s = bound(c, oracle_text, [("PER_CLASS = 50", "PER_CLASS = 2"),
                                   ("random.Random(seed))", "random.Random(seed + 10000000))")], "E05 S")
    old, new = sides(c, dev_bin, "E05", old_s, oracle_path, root, w, None)
    compare(c, dev_bin, "S E05 real plan lint / plan apply (2 per class)", old, new, files, recorded_bytes=False)
    lst = RX.read_listing(new.out / RX.RECORDED_INDEX)
    c.expect(len([x for x in lst if x["argv"][2:4] == ["plan", "lint"]]) == 36, "S E05: one lint per item (36)")


# ------------------------------------------------------------------------------------------------------------- E08
class FakeTime:
    """perf_counter from a fixed stream of increments (or a recorded list); sleep does nothing."""

    def __init__(self, seed=8, readings=None):
        self.rng, self.t, self.readings, self.log = random.Random(seed), 1000.0, readings, []

    def perf_counter(self):
        if self.readings is not None:
            v = self.readings[len(self.log)]
        else:
            self.t += self.rng.uniform(0.05, 0.6)
            v = self.t
        self.log.append(v)
        return v

    def sleep(self, s):
        pass


class RealTime(FakeTime):
    def perf_counter(self):
        v = time.perf_counter()
        self.log.append(v)
        return v


class E08Store:
    """The old test's simulated workspace store: a call with a timeout below 100 s is stopped (no reply) unless its
    history is in `miss`; `lose` loses the first accepted revision, `half` leaves a head off the pre-stop head,
    `refuse` never reopens, `reopen_crash` crashes on reopen, `crash` crashes a step, `bad_import` fails the import,
    `refuse_merge` refuses every merge (exit 7)."""

    def __init__(self, catalog=HELP_ALL, lose=(), half=(), refuse=(), miss=(), reopen_crash=(), crash=(),
                 bad_import=(), refuse_merge=False):
        self.catalog, self.lose, self.half, self.refuse, self.miss = catalog, set(lose), set(half), set(refuse), set(miss)
        self.reopen_crash, self.crash, self.bad_import, self.refuse_merge = set(reopen_crash), set(crash), \
            set(bad_import), refuse_merge
        self.store, self.n = {}, 0

    def new(self, ws, branch, parents):
        self.n += 1
        rid = f"rev{self.n}"
        ws["revs"][rid] = (f"c{self.n}", f"s{self.n}", parents)
        ws["heads"][branch] = rid
        return rid

    def __call__(self, kind, args, timeout):
        if kind == "import":
            into = Path(args[args.index("--into") + 1]).name
            if into in self.bad_import:
                return 1, env_err("ws.import.failed")
            self.n += 1
            root = f"rev{self.n}"
            self.store[into] = {"heads": {"main": root}, "revs": {root: ("c0", "s0", [])}, "broken": False,
                                "stopped": False}
            return 0, env_ok(revision=root)
        if args == ["--help"]:
            return 0, help_env(self.catalog)
        opt = {args[i]: args[i + 1] for i in range(len(args) - 1) if args[i].startswith("--")}
        hid = Path(opt["--project"]).name
        ws = self.store[hid]
        if ws["broken"]:
            return 7, env_err("ws.store.locked")
        if args[0] == "info":
            if ws["stopped"] and hid in self.reopen_crash:
                return 3221225477, None
            return 0, env_ok(revision=ws["heads"]["main"])
        if args[:2] == ["revision", "show"]:
            rid = opt.get("--revision") or ws["heads"].get(opt.get("--branch", "main"))
            if rid not in ws["revs"]:
                return 2, env_err("ws.cli.not_found")
            cc, s, parents = ws["revs"][rid]
            return 0, env_ok({"revision": rid, "content_hash": cc, "score_hash": s, "parents": parents})
        if args[:2] == ["branch", "create"]:
            ws["heads"]["d1"] = ws["heads"]["main"]
            return 0, env_ok(revision=ws["heads"]["main"])
        branch = opt.get("--branch", "main")
        if timeout < 100 and hid not in self.miss:
            ws["stopped"] = True
            if hid in self.lose:  # the first accepted revision after the import (the import's own when none)
                revs = sorted(ws["revs"], key=lambda r: int(r[3:]))
                del ws["revs"][revs[1] if len(revs) > 1 else revs[0]]
            if hid in self.half:
                self.new(ws, branch, ["elsewhere"])
            if hid in self.refuse:
                ws["broken"] = True
            return "timeout", None
        if hid in self.crash:
            return 3221225477, None
        if args[:2] == ["branch", "merge"] and self.refuse_merge:
            return 7, env_err("ws.merge.conflicts")
        return 0, env_ok(revision=self.new(ws, branch, [ws["heads"][branch]]))


class NoImport(RX.Context):
    """A runner Context without workspace_import (an older runner)."""

    @property
    def workspace_import(self):
        raise AttributeError("workspace_import")


class ImportRaises(RX.Context):
    """A runner whose workspace_import raises (no binaries for the configuration): a run technical failure."""

    def workspace_import(self, config, source, into, seed):
        raise RuntimeError(f"no binaries for configuration {config}")


def e08(c, dev_bin, oracle, oracle_text, oracle_path, work):
    census(c, dev_bin, "E08", oracle, ("SONGS", "ALL_SONGS", "OPS", "N_HISTORIES", "N_CALIBRATION", "STEPS", "P0",
                                       "SEED", "CAL_SEED", "RETRIES", "RETRY_WAIT", "CALL_TIMEOUT", "NEEDED",
                                       "RAW_TABLE_NOT_REPRESENTABLE"),
           {"NOT_SCRIPTED": ["autosave (GUI timer)", "promote (needs an assistant candidate)"]},
           overridable=("N_HISTORIES", "N_CALIBRATION", "SEED", "CAL_SEED", "RETRY_WAIT"))
    code, e = tool(dev_bin, "entry", "step", "--entry", "E08", "--step", "history-scripts", "--run", work / "none",
                   "--mode", "dry")
    c.expect(code != 0, "E08: history-scripts needs a steps.json (no run folder -> refused)")

    def setup(n_cal, n_hist, seed, cal_seed):
        ovr = {"N_HISTORIES": n_hist, "N_CALIBRATION": n_cal, "SEED": seed, "CAL_SEED": cal_seed, "RETRY_WAIT": 0.0}
        text = bound(c, oracle_text, [
            ("N_HISTORIES, N_CALIBRATION, STEPS, P0 = 1000, 20, 4, 0.01",
             f"N_HISTORIES, N_CALIBRATION, STEPS, P0 = {n_hist}, {n_cal}, 4, 0.01"),
            ("SEED, CAL_SEED = 20261203, 20262203", f"SEED, CAL_SEED = {seed}, {cal_seed}"),
            ("RETRIES, RETRY_WAIT, CALL_TIMEOUT = 3, 1.0, 120", "RETRIES, RETRY_WAIT, CALL_TIMEOUT = 3, 0.0, 120")],
            "E08")
        return ovr, text

    ovr, old_text = setup(4, 30, 31100000, 31200000)
    old_mod = module(old_text, "m6_e08_scripts", oracle_path)
    songs = dev_songs()
    files = ("histories.json",)
    scenarios = [
        ("no-loss", {}),
        ("losses", {"lose": ("h0003", "h0010")}),
        ("partial", {"half": ("h0002",), "refuse": ("h0004",), "miss": ("h0005", "h0006")}),
        ("failures", {"crash": ("h0007",), "bad_import": ("h0008",), "reopen_crash": ("h0009",)}),
        ("missing-command", {"catalog": ("info", "plan apply")}),
        ("calibration-incomplete", {"refuse_merge": True}),
    ]
    first = None
    for name, kw in scenarios:
        w = work / name
        root = make_root(w, "E08", songs, overrides=ovr)
        old, new = sides(c, dev_bin, "E08", old_text, oracle_path, root, w, lambda: E08Store(**kw), clock=FakeTime)
        compare(c, dev_bin, f"P E08 {name}", old, new, files)
        first = first or new
        if name == "no-loss":
            steps = json.loads((new.out / "steps.json").read_text(encoding="utf-8"))
            want = [old_mod.script(31100000 + h, h) for h in range(30)]
            got = [(r["song"], [tuple(s) for s in r["steps"]], r["stop_at"]) for r in steps["histories"]]
            c.expect(got == [(s, st, at) for s, st, at, _ in want], "E08: history scripts (song, steps, stopped step) "
                                                                    "equal the oracle's script()")
            after_stop = []
            for r in steps["histories"]:
                calls = r["calls"]
                i = next(j for j, cl in enumerate(calls) if cl["role"] == "stop")
                after_stop += [cl["role"] for cl in calls[i + 1:]]
            c.expect(after_stop and set(after_stop) <= {"reopen", "readback", "head"},
                     f"E08 no-resend: after each stop only info and revision show ({sorted(set(after_stop))})")
    w = work / "no-import"
    root = make_root(w, "E08", songs, overrides=ovr)
    old, new = sides(c, dev_bin, "E08", old_text, oracle_path, root, w, lambda: E08Store(), ctx_cls=NoImport,
                     clock=FakeTime)
    compare(c, dev_bin, "P E08 runner without workspace_import", old, new, files)
    w = work / "import-raises"
    root = make_root(w, "E08", songs, overrides=ovr)
    old, new = sides(c, dev_bin, "E08", old_text, oracle_path, root, w, lambda: E08Store(), ctx_cls=ImportRaises,
                     clock=FakeTime)
    compare(c, dev_bin, "P E08 workspace import raising", old, new, files)
    c.expect(bool(old.err) and bool(new.err), f"E08: a raising workspace import fails both runs ({old.err}, {new.err})")
    common_p(c, dev_bin, "E08", first, ovr, call=4)
    lst = RX.read_listing(first.out / RX.RECORDED_INDEX)
    show = next(x["call"] for x in lst if x["argv"][2:5] == ["revision", "show", "--revision"])
    missing_key(c, dev_bin, "E08", first, show, ("result", "content_hash"), ovr)
    # FR-024: the exact binomial (p_less, Wilson, MDE, rule of three) at n = 1000 with k = 0, 1 and 10 and at n = 6,
    # old (stats.py) against new (mg::xstats) through the whole analysis
    for n_hist, lose in ((1000, ()), (1000, ("h0011",)), (1000, tuple(f"h{h:04d}" for h in range(100, 1000, 90))),
                         (6, ())):
        o, t = setup(2, n_hist, 31100000, 31200000)
        w = work / f"binomial-{n_hist}-{len(lose)}"
        root = make_root(w, "E08", songs, overrides=o)
        old, new = sides(c, dev_bin, "E08", t, oracle_path, root, w, lambda: E08Store(lose=lose), clock=FakeTime)
        compare(c, dev_bin, f"P E08 exact binomial n {n_hist} k {len(lose)}", old, new, files, recorded_bytes=False)
        pr = (new.res or {}).get("primary") or {}
        c.expect(pr.get("n") == n_hist and pr.get("k") == len(lose), f"E08 binomial: n {pr.get('n')} k {pr.get('k')}")
    # S: a bounded real run (development songs, 3 calibration histories, 6 histories) replayed through the old module
    ovr_s, old_s = setup(3, 6, 31100000, 31200000)
    w = work / "s-real"
    root = make_root(w, "E08", songs, overrides=ovr_s)
    calls, clock = [], RealTime()

    class Rec(Hook):
        def run(self, cmd, input=None, capture_output=True, timeout=None, env=None, cwd=None, **kw):
            name = Path(cmd[0]).stem
            if name == "mg_evidence":
                return subprocess.run(cmd, input=input, capture_output=capture_output, timeout=timeout, env=env,
                                      cwd=cwd)
            try:
                r = subprocess.run(cmd, input=input, capture_output=capture_output, timeout=timeout, env=env, cwd=cwd)
                calls.append(([str(a) for a in cmd[1:]], timeout, r.returncode, r.stdout))
                return r
            except subprocess.TimeoutExpired:
                calls.append(([str(a) for a in cmd[1:]], timeout, "timeout", b""))
                raise

    class Replay(Hook):
        def __init__(self):
            self.i, self.bad = 0, None

        def run(self, cmd, input=None, capture_output=True, timeout=None, env=None, cwd=None, **kw):
            if Path(cmd[0]).stem == "mg_evidence":
                return subprocess.run(cmd, input=input, capture_output=capture_output, timeout=timeout, env=env,
                                      cwd=cwd)
            args, want_t, code, out = calls[self.i] if self.i < len(calls) else (None, None, None, None)
            self.i += 1
            if args != [str(a) for a in cmd[1:]] or want_t != timeout:
                self.bad = self.bad or (self.i, args, [str(a) for a in cmd[1:]], want_t, timeout)
            if code == "timeout":
                raise subprocess.TimeoutExpired(cmd, timeout)
            return subprocess.CompletedProcess(cmd, code, out, b"")

    rel = "scripts/experiments/e08/analysis.py"
    new_mod = module((EP.REPO / rel).read_text(encoding="utf-8"), "m6_new_E08_real", EP.REPO / rel)
    new_mod.time = clock
    run = w / "run"
    (run / "out").mkdir(parents=True)
    ctx = RX.Context(root, Entry("E08"), "dry", False, [7], run / "out", {"release": Path(dev_bin)}, None,
                     run / "r1" / "songs")
    saved, RX.subprocess = RX.subprocess, Rec(None)
    try:
        res_new, err_new = new_mod.analyze(ctx), None
    except Exception as ex:
        res_new, err_new = None, repr(ex)
    finally:
        RX.subprocess = saved
    run.rename(w / "new")
    new = Side(json.loads(json.dumps(res_new)) if res_new is not None else None, err_new, w / "new")
    c.expect(err_new is None and len(calls) > 20, f"S E08: real run made {len(calls)} calls ({err_new})")
    replay = Replay()
    old_mod2 = module(old_s, "m6_old_E08_replay", oracle_path)
    old_mod2.time = FakeTime(readings=clock.log)
    (run / "out").mkdir(parents=True)
    ctx = RX.Context(root, Entry("E08"), "dry", False, [7], run / "out", {"release": Path(dev_bin)}, None,
                     run / "r1" / "songs")
    saved, RX.subprocess = RX.subprocess, replay
    try:
        res_old, err_old = old_mod2.analyze(ctx), None
    except Exception as ex:
        res_old, err_old = None, repr(ex)
    finally:
        RX.subprocess = saved
    run.rename(w / "old")
    old = Side(json.loads(json.dumps(res_old)) if res_old is not None else None, err_old, w / "old")
    c.expect(replay.bad is None and replay.i == len(calls) and len(old_mod2.time.log) == len(clock.log),
             f"S E08 replay: the old module made the same calls (argv, timeout, order, count: {replay.i} of "
             f"{len(calls)}) and clock readings ({len(old_mod2.time.log)} of {len(clock.log)}): {replay.bad}")
    compare(c, dev_bin, "S E08 real histories replayed through the old module", old, new, files)


# ------------------------------------------------------------------------------------------------------------- E09
def e09_sim(catalog=("lab rank", "metrics"), spread=1.0, noise=0.05, flat=(), crash_rank=(), crash_metrics=(),
            no_score=(), equal=False):
    def reply(kind, args, timeout):
        if args == ["--help"]:
            return 0, help_env(catalog)
        if args[:2] == ["lab", "rank"]:
            seed = int(args[args.index("--compile-seed") + 1])
            if seed in crash_rank:
                return 3221225477, None
            pool = Path(args[args.index("--pool") + 1])
            order = []
            for p in sorted(pool.glob("*.mgl")):
                b = p.stem
                if (b, seed) in no_score:
                    continue
                n = int(b[5:])
                score = 0.5 if equal else round(0.3 + spread * 0.02 * n + (0 if b in flat else noise * (
                    (seed * 7 + n * 13) % 11 - 5) / 5), 9)
                order.append({"id": f"{b}.mgl", "score": score})
            return 0, env_ok({"objectives": [{"metric": "m.a", "sense": "more", "weight": 1.0}],
                              "ranking": {"order": order}})
        song = Path(args[args.index("--input") + 1]).stem
        seed = int(args[args.index("--seeds") + 1])
        if (song, seed) in crash_metrics:
            return 3221225477, None
        n = int(song[5:])
        return 0, env_ok({"values": {"m.a": round(n * 0.1 + (seed % 5) * 0.01, 6), "m.b": n * 1.0, "m.c": None,
                                     "m.d": 2.0, "m.e": (seed % 3) * 0.5 if n % 2 else None}})
    return reply


def e09(c, dev_bin, oracle, oracle_text, oracle_path, work):
    census(c, dev_bin, "E09", oracle, ("BRIEFS", "SEEDS", "SONGS", "RELATED_DROP", "THRESHOLD"),
           overridable=("BRIEFS", "SEEDS"))
    briefs, seeds = ["main-01", "main-02", "main-03", "main-13", "main-15", "main-20"], [11, 12, 13, 14]
    ovr = {"BRIEFS": briefs, "SEEDS": seeds}
    old_text = bound(c, oracle_text, [('BRIEFS = [f"main-{n:02d}" for n in range(1, 25)]', f"BRIEFS = {briefs!r}"),
                                      ("SEEDS = [20261203 + k for k in range(20)]", f"SEEDS = {seeds!r}")], "E09")
    songs = {k: v for k, v in dev_songs().items() if k in briefs}
    files = ("per-metric.json", "pool/*.mgl")
    scenarios = [("support", {"flat": ("main-20",)}), ("contrary", {"spread": 0.05, "noise": 0.4}),
                 ("failures", {"crash_rank": (12,), "crash_metrics": (("main-02", 13),)}),
                 ("no-score", {"no_score": (("main-13", 11),)}), ("icc-undefined", {"equal": True}),
                 ("no-metrics", {"catalog": ("lab rank",)})]
    first = None
    for name, kw in scenarios:
        w = work / name
        root = make_root(w, "E09", songs, overrides=ovr)
        old, new = sides(c, dev_bin, "E09", old_text, oracle_path, root, w, lambda: e09_sim(**kw))
        compare(c, dev_bin, f"P E09 {name}", old, new, files)
        first = first or new
    lst = RX.read_listing(first.out / RX.RECORDED_INDEX)
    want = [["--help"]] + [a for s in seeds for a in [["lab", "rank", str(s)]] + [["metrics", b, str(s)] for b in briefs]]
    got = [["--help"] if x["argv"][2:] == ["--help"] else
           ["lab", "rank", x["argv"][-1]] if x["argv"][2:4] == ["lab", "rank"] else
           ["metrics", Path(x["argv"][x["argv"].index("--input") + 1]).stem, x["argv"][-1]] for x in lst]
    c.expect(got == want, "E09 seed list: one composite rank call per seed in SEEDS order, then one metrics call per "
                          "brief with that seed")
    common_p(c, dev_bin, "E09", first, ovr, call=3)
    missing_key(c, dev_bin, "E09", first, 2, ("result", "ranking", "order", 0, "score"), ovr)
    missing_key(c, dev_bin, "E09", first, 3, ("result", "values"), ovr)
    w = work / "unreadable-song"
    root = make_root(w, "E09", {k: v for k, v in songs.items() if k != "main-13"}, overrides=ovr)
    old, new = sides(c, dev_bin, "E09", old_text, oracle_path, root, w, lambda: e09_sim())
    compare(c, dev_bin, "P E09 unreadable source song", old, new, files)
    c.expect(bool(old.err) and bool(new.err), f"E09: an unreadable song fails both runs ({old.err}, {new.err})")
    w = work / "s-real"
    s_briefs = ["main-01", "main-02", "main-03"]
    root = make_root(w, "E09", {k: v for k, v in dev_songs().items() if k in s_briefs},
                     overrides={"BRIEFS": s_briefs, "SEEDS": [11, 12]})
    old_s = bound(c, oracle_text, [('BRIEFS = [f"main-{n:02d}" for n in range(1, 25)]', f"BRIEFS = {s_briefs!r}"),
                                   ("SEEDS = [20261203 + k for k in range(20)]", "SEEDS = [11, 12]")], "E09 S")
    old, new = sides(c, dev_bin, "E09", old_s, oracle_path, root, w, None)
    compare(c, dev_bin, "S E09 real lab rank / metrics (3 development plans, 2 seeds)", old, new, files,
            recorded_bytes=False)


# ------------------------------------------------------------------------------------------------------------- E11
def e11_sim(catalog=("lab rank", "adherence"), crash=(), empty=(), adh_crash=(), drop=None, sense="less",
            fail_songs=("main-02",)):
    def reply(kind, args, timeout):
        if args == ["--help"]:
            return 0, help_env(catalog)
        if args[0] == "adherence":
            song = Path(args[args.index("--plan") + 1]).stem
            if song in adh_crash:
                return 3221225477, None
            return (4 if song in fail_songs else 0), env_ok({"outcome": "fail" if song in fail_songs else "pass"})
        pool = Path(args[args.index("--pool") + 1])
        ranker = args[args.index("--ranker") + 1]
        if (pool.name, ranker) in crash:
            return 3221225477, None
        seeds = json.loads((pool / "pool.json").read_text(encoding="utf-8"))["seeds"]
        cands = []
        for s in seeds:
            v = [round(((s * 3 + k * 5) % 7) / 7, 6) for k in range(3)]
            if s % 5 == 0:
                v[1] = None
            cands.append({"id": f"seed-{s}", "seed": s, "values": v})
        key = {"pareto": 0, "composite": 1, "chebyshev": 2, "sweep": 0}[ranker]
        cands.sort(key=lambda x: (-(x["values"][key] or 0), x["seed"]))
        res = {"objectives": [{"metric": "m.a", "sense": "more", "weight": 1.0},
                              {"metric": "m.b", "sense": sense, "weight": 1.0},
                              {"metric": "m.c", "sense": "target", "weight": 1.0}],
               "missing_objectives": ["m.x"] if ranker == "sweep" else [],
               "ranking": {"order": [] if (pool.name, ranker) in empty else cands}}
        if drop and ranker == drop[0]:
            del res[drop[1]]
        return 0, env_ok(res)
    return reply


def e11(c, dev_bin, oracle, oracle_text, oracle_path, work):
    census(c, dev_bin, "E11", oracle, ("RANKERS", "SONGS", "BLOCKS", "POOL_SIZE", "SEED_BASE", "SENSE_DIRECTION"),
           {"BLOCK_ORDER": list(oracle.BLOCKS), "SONG_DIR": SONG_DIR, "SIDECAR_DIR": SIDECAR_DIR},
           overridable=("SONGS", "POOL_SIZE", "SEED_BASE"))
    songs_ids = ["main-01", "main-02"]
    ovr = {"SONGS": songs_ids, "POOL_SIZE": 6, "SEED_BASE": 11000000}
    old_text = bound(c, oracle_text, [('SONGS = [f"main-{n:02d}" for n in range(1, 25)]', f"SONGS = {songs_ids!r}"),
                                      ("POOL_SIZE = 32", "POOL_SIZE = 6"),
                                      ("SEED_BASE = 20261203", "SEED_BASE = 11000000")], "E11")
    songs = {k: v for k, v in dev_songs().items() if k in songs_ids}
    side = {k: sidecar(k, "pop") for k in songs_ids}
    files = ("pools/*/pool.json",)
    scenarios = [("census", {}, None), ("paper-differs", {}, {"discordant_pools": 0, "top_pass": {"pareto": 1.0}}),
                 ("paper-agrees", {}, {"discordant_pools": 0}),
                 ("crash-cell", {"crash": (("main-01-b", "chebyshev"),)}, None),
                 ("empty-order", {"empty": (("main-02-a", "pareto"),)}, None),
                 ("adherence-crash", {"adh_crash": ("main-01",)}, None),
                 ("no-objectives", {"drop": ("composite", "objectives")}, None),
                 ("no-missing-objectives", {"drop": ("pareto", "missing_objectives")}, None),
                 ("unknown-sense", {"sense": "between"}, None),
                 ("no-rank", {"catalog": ("adherence",)}, None)]
    first = None
    for name, kw, figures in scenarios:
        w = work / name
        root = make_root(w, "E11", songs, side, overrides=ovr)
        old, new = sides(c, dev_bin, "E11", old_text, oracle_path, root, w, lambda: e11_sim(**kw), figures=figures)
        compare(c, dev_bin, f"P E11 {name}", old, new, files)
        first = first or new
    lst = RX.read_listing(first.out / RX.RECORDED_INDEX)
    per_pool = [[x["argv"][x["argv"].index("--ranker") + 1] for x in lst[2 + 5 * i:6 + 5 * i]] for i in range(4)]
    c.expect([x["argv"][2] for x in lst[1::5]] == ["adherence"] * 4 and
             per_pool == [list(oracle.RANKERS)] * 4, f"E11: per pool one adherence call, then exactly four rank calls "
                                                     f"in RANKERS order {per_pool}")
    step_text = (EP.REPO / "scripts/experiments/e11/analysis.py").read_text(encoding="utf-8")
    c.expect("prompt_attributes" not in step_text and not any("prompt_attributes" in " ".join(x["argv"]) for x in lst)
             and "prompt_attributes" not in (first.out / "steps.json").read_text(encoding="utf-8"),
             "E11: the step list, steps.json and the call argv never name prompt_attributes")
    common_p(c, dev_bin, "E11", first, ovr, call=3)
    missing_key(c, dev_bin, "E11", first, 3, ("result", "ranking"), ovr)
    missing_key(c, dev_bin, "E11", first, 4, ("result", "ranking", "order", 0, "values"), ovr)
    w = work / "s-real"
    root = make_root(w, "E11", songs, side, overrides={"SONGS": songs_ids, "POOL_SIZE": 3, "SEED_BASE": 11000000})
    old_s = bound(c, oracle_text, [('SONGS = [f"main-{n:02d}" for n in range(1, 25)]', f"SONGS = {songs_ids!r}"),
                                   ("POOL_SIZE = 32", "POOL_SIZE = 3"),
                                   ("SEED_BASE = 20261203", "SEED_BASE = 11000000")], "E11 S")
    old, new = sides(c, dev_bin, "E11", old_s, oracle_path, root, w, None)
    compare(c, dev_bin, "S E11 real adherence / lab rank (2 development songs, 4 pools of 3)", old, new, files,
            recorded_bytes=False)


# ------------------------------------------------------------------------------------------------------------- E10
def e10_sim(catalog=("adherence",), help_text="usage: midigenesis campaign FILE --dir DIR --guard on|off\n",
            pattern="unguarded", drop=(), adh_crash=(), no_score=(), gens_off=(), legacy_crash=()):
    comp = {"start": 0.5, "random": 0.6, "unguarded": 0.7, "guarded": 0.65}
    rate = {"support": {"start": 4, "random": 4, "unguarded": 2, "guarded": 3},
            "unguarded": {"start": 4, "random": 4, "unguarded": 2, "guarded": 4},
            "none": {"start": 4, "random": 5, "unguarded": 5, "guarded": 5},
            "random": {"start": 4, "random": 2, "unguarded": 5, "guarded": 5}}[pattern]

    def reply(kind, args, timeout):
        if kind == "legacy":
            if args == ["--help"]:
                return 0, help_text
            cfg = json.loads(Path(args[1]).read_text(encoding="utf-8"))
            arm, run_dir = cfg["name"][4:], Path(args[args.index("--dir") + 1])
            if arm in legacy_crash:
                return 3221225477, ""
            for job in cfg["jobs"]:
                if (arm, job["id"]) in drop:
                    continue
                d = run_dir / "jobs" / job["id"]
                d.mkdir(parents=True, exist_ok=True)
                seed, n = job["evolutionSeed"], int(job["id"][5:7])
                gens = {"start": 0, "random": 0}.get(arm, 4) + (1 if (arm, job["id"]) in gens_off else 0)
                score = None if (arm, job["id"]) in no_score else round(comp[arm] + 0.01 * ((seed + n) % 3), 6)
                (d / "result.json").write_text(json.dumps({"bestScore": score, "generationsRun": gens,
                                                           "flagged": (n + seed) % 2 if arm == "guarded" else 0}),
                                               encoding="utf-8")
                (d / "best.mid").write_bytes(b"MThd" + job["id"].encode() + arm.encode())
            return 0, "campaign done\n"
        if args == ["--help"]:
            return 0, help_env(catalog)
        score = Path(args[args.index("--score") + 1])
        arm, job = score.parts[-4], score.parts[-2]
        if (arm, job) in adh_crash:
            return 3221225477, None
        n, seed = int(job[5:7]), int(job.split("-s")[1])
        k = rate[arm] - (1 if arm == "unguarded" and (n + seed) % 4 == 0 else 0)
        fields = {f"f{i}": {"pass": i < k} for i in range(5)}
        fields["chords"] = {"pass": None}
        return 0, env_ok({"score_vs_plan": fields, "outcome": "pass"})
    return reply


def e10(c, dev_bin, oracle, oracle_text, oracle_path, work):
    k = census(c, dev_bin, "E10", oracle, ("SONG_IDS", "SEEDS", "SONGS", "SIDECARS", "GENRE_PRESET", "TONIC",
                                           "CAMPAIGN", "SEARCH_ARMS", "MDE_D", "MDE_N", "DEVIATIONS"),
               {"ARM_ORDER": list(oracle.ARMS)}, overridable=("SONG_IDS", "SEEDS"))
    c.expect(all(k["ARMS"][a]["evolution"] == v[0] and k["ARMS"][a]["guard"] == v[1] and
                 k["ARMS"][a]["generations"] == v[2] for a, v in oracle.ARMS.items()), "describe E10: ARMS equal the "
                                                                                       "old arm table")
    ids, seeds = ["main-01", "main-02", "main-03", "main-04", "main-05"], [11, 12]
    ovr = {"SONG_IDS": ids, "SEEDS": seeds}
    old_text = bound(c, oracle_text, [('SONG_IDS = [f"main-{n:02d}" for n in range(1, 25)]', f"SONG_IDS = {ids!r}"),
                                      ("SEEDS = [20261203, 20261204, 20261205]", f"SEEDS = {seeds!r}")], "E10")
    songs = {x: v for x, v in dev_songs().items() if x in ids}
    genres = ("pop", "rock", "folk", "hiphop", "chamber")
    side = {x: sidecar(x, genres[i], tempo=90 + 5 * i, key=["C major", "F# minor", "Bb major", "D dorian",
                                                             "A minor"][i], metre=["4/4", "3/4", "6/8", "4/4", "4/4"][i])
            for i, x in enumerate(ids)}
    files = ("cells.json", "raw.json", "campaigns/*.json")
    scenarios = [("support", {"pattern": "support"}), ("unguarded", {}), ("null", {"pattern": "none"}),
                 ("contrary", {"pattern": "random"}),
                 ("failures", {"drop": (("random", "main-02-s11"),), "adh_crash": (("guarded", "main-03-s12"),),
                               "no_score": (("unguarded", "main-04-s11"),), "gens_off": (("guarded", "main-01-s11"),)}),
                 ("too-few", {"legacy_crash": ("start",)}),
                 ("no-adherence", {"catalog": ("metrics",)}),
                 ("no-guard", {"help_text": "usage: midigenesis campaign FILE --dir DIR\n"})]
    first = None
    for name, kw in scenarios:
        w = work / name
        root = make_root(w, "E10", songs, side, overrides=ovr)
        old, new = sides(c, dev_bin, "E10", old_text, oracle_path, root, w, lambda: e10_sim(**kw))
        compare(c, dev_bin, f"P E10 {name}", old, new, files, songs=True)
        first = first or new
    common_p(c, dev_bin, "E10", first, ovr, call=3)
    missing_key(c, dev_bin, "E10", first, 2, ("result", "score_vs_plan"), ovr)
    budgets = {}
    for arm in oracle.ARMS:
        ev = json.loads((first.out / "campaigns" / f"{arm}.json").read_text(encoding="utf-8"))["evolution"]
        budgets[arm] = (ev["population"] + ev["generations"] * (ev["population"] - ev["survivors"]),
                        k["ARMS"][arm]["evaluations"])
    c.expect(budgets == {"start": (1, 1), "random": (24, 24), "unguarded": (24, 24), "guarded": (24, 24)},
             f"E10: evaluations = population + generations x (population - survivors) from each written configuration "
             f"and from describe: {budgets}")
    d = copy_run(first, "no-best-score")
    jobs = sorted((d / "runs").rglob("result.json"))
    job = jobs[0] if jobs else None
    doc = json.loads(jobs[0].read_text(encoding="utf-8"))
    del doc["bestScore"]
    jobs[0].write_text(json.dumps(doc), encoding="utf-8")
    code, e = analyze_run(dev_bin, d, "E10", ovr)
    c.expect(job is not None and code == 5 and e["error"]["code"] == "entry.validation.missing_key" and
             "bestScore" in e["error"]["message"], f"P E10: a job result.json without bestScore -> exit 5 {e}")
    w = work / "sidecar-no-key"
    bad = dict(side, **{"main-02": {x: v for x, v in side["main-02"].items() if x != "key"}})
    root = make_root(w, "E10", songs, bad, overrides=ovr)
    old, new = sides(c, dev_bin, "E10", old_text, oracle_path, root, w, lambda: e10_sim())
    compare(c, dev_bin, "P E10 sidecar without key", old, new, files)
    c.expect(bool(old.err) and bool(new.err), f"E10: a sidecar without key fails both runs ({old.err}, {new.err})")
    w = work / "s-real"
    s_ids = ["main-01", "main-02"]
    root = make_root(w, "E10", {x: songs[x] for x in s_ids}, {x: side[x] for x in s_ids},
                     overrides={"SONG_IDS": s_ids, "SEEDS": [11]})
    old_s = bound(c, oracle_text, [('SONG_IDS = [f"main-{n:02d}" for n in range(1, 25)]', f"SONG_IDS = {s_ids!r}"),
                                   ("SEEDS = [20261203, 20261204, 20261205]", "SEEDS = [11]")], "E10 S")
    old, new = sides(c, dev_bin, "E10", old_s, oracle_path, root, w, None)
    compare(c, dev_bin, "S E10 real legacy campaigns and adherence (2 development songs, 1 seed)", old, new, files,
            songs=True, recorded_bytes=False)


# ------------------------------------------------------------------------------------------------------------- main
RUNS = {"E05": e05, "E08": e08, "E09": e09, "E11": e11, "E10": e10}
RUNNER_OVERRIDES = {"E05": {"PER_CLASS": 6, "SEED_SHIFT": 10000000},  # at least 60 invalid items: a numeric MDE
                    "E08": {"N_HISTORIES": 1, "N_CALIBRATION": 1, "SEED": 31100000, "CAL_SEED": 31200000,
                            "RETRY_WAIT": 0.0},
                    "E09": {"BRIEFS": ["main-01", "main-02"], "SEEDS": [11]},
                    "E11": {"SONGS": ["main-01"], "POOL_SIZE": 2, "SEED_BASE": 11000000},
                    "E10": {"SONG_IDS": ["main-01", "main-02"], "SEEDS": [11]}}


def runner_paths(c, dev_bin, eid, work):
    """The repository's runner on a planted root holding the real entry (dry run, slot binaries): without the
    analysis it ends not_run (analysis_missing, the runner's missing-predecessor path, unchanged); with the step list
    and test overrides it runs the entry end to end, reading constants, deviations and the raw-table reason from
    `entry describe`, and writes the overrides into result.json and manifest.json."""
    nn = eid[1:]
    files = {"scripts/experiments/validated_methods.json": None}
    for name, text in dev_songs().items():
        files[f"{SONG_DIR}/{name}.mgl"] = text
        files[f"{SIDECAR_DIR}/{name}.targets.json"] = json.dumps(sidecar(name, "pop"))
    with EP.EntryRoot(eid, files, analysis=False, recorded=True) as p:
        r, res = p.run(dev_bin=dev_bin, timeout=600)
        c.expect(res is not None and res.get("outcome") == "not_run" and "analysis_missing" in str(res.get("reason")),
                 f"runner {eid}: no analysis -> not_run analysis_missing: {res} {r.stderr[-300:]}")
    files[f"scripts/experiments/e{nn}/test-overrides.json"] = json.dumps(RUNNER_OVERRIDES[eid])
    with EP.EntryRoot(eid, files, recorded=True) as p:
        r, res = p.run(dev_bin=dev_bin, timeout=1500)
        mp = p.out / "manifest.json"
        man = json.loads(mp.read_text(encoding="utf-8")) if mp.is_file() else {}
        ran = res is not None and res.get("outcome") in RX.OUTCOMES and res.get("outcome") != "not_run" and             res.get("overrides") == RUNNER_OVERRIDES[eid]
        # E08 is confirmatory with P0 0.01: a numeric binomial MDE needs more than 100 real killed histories, so at
        # one history the MDE is null in old and new alike (the P cases compare it exactly) and the unchanged runner
        # refuses the result after the step list and the analysis have run; it then writes no overrides.
        tiny = eid == "E08" and res is not None and             str(res.get("reason", "")).startswith("invalid_result: primary.mde missing or not a number")
        c.expect((ran and man.get("overrides") == RUNNER_OVERRIDES[eid]) or tiny,
                 f"runner {eid}: the step list runs end to end in dry mode with the overrides recorded: "
                 f"{str(res)[:300]} manifest overrides {man.get('overrides')} {r.stdout[-300:]} {r.stderr[-800:]}")


def main(argv=None) -> int:
    import argparse
    ap = argparse.ArgumentParser()
    ap.add_argument("--entry", required=True)
    ap.add_argument("--planted-failure", action="store_true")
    a, rest = ap.parse_known_args(argv)
    b = EP.args(rest)
    eid, nn = a.entry.upper(), a.entry[1:].zfill(2)
    PLANT["on"] = a.planted_failure
    c = EP.Checks(f"r7_equiv_e{nn}")
    rel = f"scripts/experiments/e{nn}/analysis.py"
    oracle_path = Path(os.environ["MG_R7_ORACLE"]) / rel
    oracle_text = oracle_path.read_text(encoding="utf-8")
    sys.path.insert(0, str(oracle_path.parent.parent))
    oracle = module(oracle_text, f"m6_oracle_{eid}", oracle_path)
    step_list = (EP.REPO / rel).read_text(encoding="utf-8")
    c.expect(source_problems(step_list, eid) == [], f"source: step list checks {source_problems(step_list, eid)}")
    planted = source_problems(step_list + f"\ndef {BANNED[eid][0]}(x):\n    return 0\n", eid)
    c.expect(f"def {BANNED[eid][0]}" in planted, f"source: a planted analysis function is found {planted}")
    manifest = json.loads((REAL / "manifest.json").read_text(encoding="utf-8"))
    c.expect(all(RX.sha256((REAL / n).read_bytes()) == h for n, h in manifest["files"].items()), "real: capture manifest")
    for name, paths in KEYS[eid].items():
        doc = json.loads((REAL / f"{name}.json").read_bytes())
        for path in paths:
            v = doc
            for k in path:
                v = v[k] if isinstance(v, (dict, list)) and (isinstance(k, int) and len(v) > k or k in v) else KeyError
            c.expect(v is not KeyError, f"condition 9: {'.'.join(map(str, path))} in the real {name} capture")
    if eid == "E10":
        c.expect("campaign" in (REAL / "legacy_help.txt").read_text(encoding="utf-8") and
                 "--guard" in (REAL / "legacy_help.txt").read_text(encoding="utf-8"),
                 "condition 9: the real legacy help names campaign and --guard")
    if not b.dev_bin:
        print("no binaries: source and capture checks only")
        return c.done()
    with tempfile.TemporaryDirectory(prefix=f"r7-e{nn}-") as tmp:
        RUNS[eid](c, b.dev_bin, oracle, oracle_text, oracle_path, Path(tmp))
        runner_paths(c, b.dev_bin, eid, Path(tmp))
    c.expect(not PLANT["on"], "the planted failing verdict was used")  # planted mode exits at its first comparison
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
