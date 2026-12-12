"""research.r7_equiv_e17 (MG-932): the E17 step list plus `mg_evidence entry step|analyze --entry E17` against the old
analysis (the oracle export of scripts/experiments/e17 at the pre-migration revision, MG_R7_ORACLE).

P: scenarios of tests/r6/e17/test_e17.py on its simulated studio CLI (no product binary for the seam values, research
binding condition 2026-12-06): the base case, a crashed snapshot, no transition_counts, an empty transition_counts,
the route refusal, other seeds, the exploratory set (planted folder and hash, an engine fallback) and a tampered plan.
The old analysis runs on the simulator directly; the step list runs on the same simulator through a recording context
(MG-909 listing, one recorded file per call, the kept SMF) and `entry step` / `entry analyze`; the results, raw.json,
the exclusions, the checks and the call sequence must be equal. Condition 10: a missing required key fails (exit 5,
key and file named); condition 5: the old raise (no sep key) and the new failure both end the run; a kept SMF that
differs from its snapshot hash is a technical failure. Describe, overrides and the source check. Never registered,
never the holdout.
"""
import importlib.util
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
import entry_plant as EP  # noqa: E402
import freeze  # noqa: E402
import run_experiment as RX  # noqa: E402

E17 = "scripts/experiments/e17/analysis.py"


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
    """T010: the step list is 50-120 lines and holds no seam analysis, statistics, plan scan or SMF reading."""
    lines = text.count("\n")
    banned = ("boundary_rows", "density", "seed_values", "song_table", "primary_block", "grade", "defined_only",
              "bounds", "secondaries", "strata_block", "raw_table", "overlap_block", "plan_scan", "plan_engines",
              "transition_engines", "variant_set", "exploratory", "manipulation_check", "studio_route")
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
    """The runner's context for the step list over the old test's simulator: every studio call is recorded as MG-909
    does; `entry step` and `entry analyze` run the slot's mg_evidence in dry mode with the test overrides."""

    def __init__(self, sim, run_dir, dev_bin, overrides):
        self.sim, self.out_dir, self.dev_bin, self.overrides = sim, run_dir, dev_bin, overrides
        self.root, self.bin_dirs, self.seeds, self.fallback_active = sim.root, sim.bin_dirs, sim.seeds, False
        self.calls = 0
        (run_dir / "recorded").mkdir(parents=True)

    def studio(self, config, program, args, keep=True):
        code, env = self.sim.studio(config, program, args)
        if args[:1] == ["snapshot"] and code == 0 and "sha256" not in env["result"].get("output", {}):
            # the real snapshot emitter always writes output.sha256 of the kept file (src/cli/studio/studio_core.cpp:330);
            # the old scripted studio predates that key, so the recorder adds it as studio would
            out = Path(args[args.index("--out") + 1])
            env["result"].setdefault("output", {})["sha256"] = RX.sha256(out.read_bytes())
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

    def exclude(self, unit, reason):
        self.sim.exclude(unit, reason)

    def check(self, *a):
        self.sim.check(*a)

    def log(self, note):
        pass

    def _over(self):
        p = self.out_dir.parent / f"{self.out_dir.name}-overrides.json"
        p.write_text(json.dumps(self.overrides), encoding="utf-8")
        return p

    def _steps(self, entry, steps):
        doc = dict(steps, schema="mg.entry.steps/1", run_id="r1", entry=entry,
                   context={"seeds": self.seeds, "fallback_active": False, "dry_run": True})
        (self.out_dir / "steps.json").write_text(json.dumps(doc, indent=1, sort_keys=True), encoding="utf-8")

    def entry_constants(self, entry):
        code, env = tool(self.dev_bin, "entry", "describe", "--entry", entry, "--test-overrides", self._over())
        return {n: c["value"] for n, c in env["result"]["constants"].items()}

    def entry_step(self, entry, step, steps):
        self._steps(entry, steps)
        code, env = tool(self.dev_bin, "entry", "step", "--entry", entry, "--step", step, "--run", self.out_dir,
                         "--mode", "dry", "--test-overrides", self._over())
        if code != 0:
            raise RuntimeError(f"mg_evidence entry step --entry {entry} --step {step}: exit {code} {env}")
        return env["result"]["result"]

    def entry_analyze(self, entry, steps):
        self._steps(entry, steps)
        code, env = tool(self.dev_bin, "entry", "analyze", "--entry", entry, "--run", self.out_dir, "--mode", "dry",
                         "--test-overrides", self._over())
        if code != 0:
            raise RuntimeError(f"mg_evidence entry analyze --entry {entry}: exit {code} {env}")
        self.envelope = env["result"]
        for x in env["result"]["exclusions"]:
            self.sim.exclude(x["unit"], x["reason"])
        return env["result"]["result"]


def norm(calls):
    """Calls with the temporary folders reduced to the path below the run or simulator root."""
    out = []
    for c in calls:
        row = []
        for a in map(str, c):
            p = a.replace("\\", "/")
            for marker in ("/out/", "/run/", "/tests/fixtures/", "/docs/lab/"):
                if marker in p:
                    p = marker.strip("/") + "/" + p.split(marker, 1)[1]
                    break
            row.append(p.replace("out/", "", 1).replace("run/", "", 1))
        out.append(row)
    return out


def pair(T, oldmod, newmod, dev_bin, work, name, variants=None, over=None, **kw):
    out = {}
    for side, mod in (("old", oldmod), ("new", newmod)):
        tmp = work / name / side
        sim = T.Sim(tmp, **kw)
        expect = variants(tmp) if variants else None
        saved = oldmod.VARIANT_SET_SHA256
        overrides = dict(over or {})
        if expect:
            oldmod.VARIANT_SET_SHA256 = expect
            overrides["VARIANT_SET_SHA256"] = expect
        try:
            if side == "old":
                res, run_dir = mod.analyze(sim), sim.out_dir
            else:
                rec = Rec(sim, tmp / "run", dev_bin, overrides)
                res, run_dir = mod.analyze(rec), rec.out_dir
        except Exception as e:  # noqa: BLE001 - condition 5 compares the failure class
            res, run_dir = e, None
        finally:
            oldmod.VARIANT_SET_SHA256 = saved
        out[side] = (res, sim, run_dir)
    return out


def p_equivalence(c, T, oldmod, newmod, dev_bin, work):
    def fallback(song, seed, mode, kind, env, variant):
        if variant and song == "main-10":
            env["warnings"] = ["input: mgl.compile.engine_fallback: TRANSITION in CHORUS fell back"]
    cases = [("base", {}), ("crash", {"crash": {("main-02", T.SEEDS[0], "default", "snapshot")}}),
             ("no_counts", {"no_counts": True}),
             ("empty_counts", {"plant": lambda s, sd, m, k, env, v: env["result"].update(transition_counts={})}),
             ("route", {"cat": T.catalog(drop=("analyze", "engine_mode"))}), ("seeds", {"seeds": [1, 2, 3, 4, 5]}),
             ("exploratory", {"plant": fallback, "variants": T.plant_variants}),
             ("explo_counts", {"no_counts": True, "variants": T.plant_variants}),
             ("tampered", {"variants": lambda t: T.plant_variants(t, tamper="plan")})]
    # T018 pinned violations (the planted cases of tests/r6/e17/test_e17.py), each old = new
    S = T.SEEDS

    def at(match, edit):
        return lambda s, sd, m, k, env, v: edit(env) if match(s, sd, m, k) else None
    cases += [
        ("m4a", {"plant": at(lambda s, sd, m, k: (s, sd, k) == ("main-07", S[2], "unhumanised"),
                             lambda env: env["result"]["realisation"].update(humanize=True))}),
        ("other_seed", {"plant_route": at(lambda s, sd, m, k: (s, sd, k) == ("main-04", S[1], "snapshot"),
                                          lambda env: env["result"]["realisation"].update(seed=1))}),
        ("notes_mismatch", {"plant_route": at(
            lambda s, sd, m, k: (s, sd, m, k) == ("main-05", S[3], "boundary-aware", "snapshot"),
            lambda env: env["result"]["realisation"].update(notes_sha256="m" * 64))}),
        ("void", {"plant": at(lambda s, sd, m, k: s == "main-09" and k == "default" and m == "default",
                              lambda env: env["result"]["seams"]["scored_notes"]["tracks"][0].update(
                                  identity_sha256="other"))}),
        ("sep1_missing", {"plant": at(lambda s, sd, m, k: s == "main-14" and k == "unhumanised",
                                      lambda env: env["result"]["seams"].update(cadence_scope="diagnostic_polyphonic"))}),
        ("sep1_scope", {"plant": at(lambda s, sd, m, k: s == "main-14" and k == "unhumanised",
                                    lambda env: env["result"]["seams"].update(cadence_scope="diagnostic_polyphonic",
                                                                              voice_separation="sep/1"))})]
    keep = None
    for name, kw in cases:
        o = pair(T, oldmod, newmod, dev_bin, work, name, **kw)
        (ro, so, do), (rn, sn, dn) = o["old"], o["new"]
        if isinstance(rn, Exception) or isinstance(ro, Exception):
            c.expect(False, f"P {name}: both analyses finish: old {ro!r:.300} new {rn!r:.600}")
            continue
        rn.pop("overrides", None)
        c.expect(json.loads(json.dumps(ro)) == rn, f"P {name}: result identical ({ro.get('outcome')}): "
                 f"{first_diff(json.loads(json.dumps(ro)), rn)}")
        raw = [(d / "raw.json").read_bytes() if d and (d / "raw.json").is_file() else None for d in (do, dn)]
        c.expect(raw[0] == raw[1], f"P {name}: raw.json byte-identical (or absent in both)")
        c.expect(so.excluded == sn.excluded, f"P {name}: exclusions identical {so.excluded[:3]} {sn.excluded[:3]}")
        c.expect(so.checks == sn.checks, f"P {name}: checks identical {so.checks[:2]} {sn.checks[:2]}")
        c.expect(norm(so.calls) == norm(sn.calls), f"P {name}: call sequence identical ({len(so.calls)} "
                 f"{len(sn.calls)}) {next(((a, b) for a, b in zip(norm(so.calls), norm(sn.calls)) if a != b), None)}")
        if name == "base":
            keep = work / "keep"
            shutil.copytree(dn, keep)
            (work / "keep-root").write_text(str(sn.root), encoding="utf-8")
    return keep


def conditions(c, T, oldmod, newmod, dev_bin, work, keep):
    def poly(song, seed, mode, kind, env, variant):
        if song == "main-03" and kind == "unhumanised":
            env["result"]["seams"]["cadence_scope_flags"] = ["polyphonic_track"]

    def no_sep(song, seed, mode, kind, env, variant):
        poly(song, seed, mode, kind, env, variant)
        if song == "main-03" and kind == "unhumanised":
            del env["result"]["seams"]["cadence_voice_separation"]
    o = pair(T, oldmod, newmod, dev_bin, work, "c5", plant=no_sep)
    c.expect(isinstance(o["old"][0], KeyError) and isinstance(o["new"][0], RuntimeError) and
             "entry.validation.missing_key" in str(o["new"][0]),
             f"condition 5: the old raise (KeyError) and the new exit 5 both end the run: {o['old'][0]!r:.200} "
             f"{o['new'][0]!r:.300}")
    if not keep:
        c.expect(False, "condition 10: the base recorded run is available")
        return
    listing = RX.read_listing(keep / RX.RECORDED_INDEX)
    an = next(x for x in listing if x["argv"][2:3] == ["analyze"])
    snap = next(x for x in listing if x["argv"][2:3] == ["snapshot"])
    for name, line, mutate, key in (
            ("no_seams", an, lambda r: r.pop("seams"), "result.seams"),
            ("no_flags", an, lambda r: r["seams"].pop("cadence_scope_flags"), "cadence_scope_flags"),
            ("no_realisation", snap, lambda r: r.pop("realisation"), "result.realisation")):
        d = work / f"c10-{name}"
        shutil.copytree(keep, d)
        p = d / line["path"]
        env = json.loads(p.read_bytes())
        mutate(env["result"])
        data = json.dumps(env).encode("utf-8")
        p.write_bytes(data)
        idx = d / RX.RECORDED_INDEX
        idx.write_text("".join(json.dumps(dict(x, sha256=RX.sha256(data)) if x["path"] == line["path"] else x,
                                          sort_keys=True) + "\n" for x in RX.read_listing(idx)), encoding="utf-8")
        code, e = tool(dev_bin, "entry", "analyze", "--entry", "E17", "--run", d, "--mode", "dry")
        c.expect(code == 5 and e["error"]["code"] in ("entry.validation.missing_key", "entry.validation.key_type")
                 and key in e["error"]["message"] and line["path"] in e["error"]["message"],
                 f"condition 10: missing {key} fails (exit 5, key and file named): {code} {e and e.get('error')}")
    d = work / "c-smf"
    shutil.copytree(keep, d)
    steps = json.loads((d / "steps.json").read_text(encoding="utf-8"))
    smf = d / steps["records"][0]["smf"]
    smf.write_bytes(smf.read_bytes() + b"\x00")
    code, e = tool(dev_bin, "entry", "analyze", "--entry", "E17", "--run", d, "--mode", "dry")
    tf = ((e or {}).get("result") or {}).get("technical_failures") or []
    c.expect(code == 0 and any(t.get("reason") == "kept_smf.hash_mismatch" for t in tf),
             f"R1: a kept SMF that differs from its snapshot hash is a technical failure: {code} {str(e)[:400]}")
    refusals(c, dev_bin, keep, "E17", None, work, an["path"])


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
    code, e = tool(dev_bin, "entry", "describe", "--entry", "E17")
    k = {n: v["value"] for n, v in e["result"]["constants"].items()}
    for name in ("SEEDS", "MODES", "HITS", "PAIRS", "VARIANT_DIR", "VARIANT_SET_SHA256", "ALPHA", "MARGIN",
                 "DEFINABILITY_SHIFT", "MDE", "GLOBAL_OPTIONS", "SNAPSHOT_PARAMS", "ANALYZE_PARAMS", "SECONDARIES",
                 "CATALOG", "NO_MG766_CHECK", "BY_CONSTRUCTION"):
        if not hasattr(oracle, name):
            c.expect(False, f"describe: the old module has {name}")
            continue
        v = json.loads(json.dumps(getattr(oracle, name), default=sorted))
        c.expect(k.get(name) == v, f"describe: {name} equals the old constant {str(k.get(name))[:120]} {str(v)[:120]}")
    over = {n for n, v in e["result"]["constants"].items() if v["overridable"]}
    c.expect(over == {"SEEDS", "VARIANT_SET_SHA256"}, f"describe: only SEEDS and VARIANT_SET_SHA256 overridable {over}")
    (work / "bad.json").write_text('{"MDE": 1}', encoding="utf-8")
    code, e = tool(dev_bin, "entry", "describe", "--entry", "E17", "--test-overrides", work / "bad.json")
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.override_fixed", "overrides: a fixed constant refused")
    (work / "ok.json").write_text('{"SEEDS": [1]}', encoding="utf-8")
    code, e = tool(dev_bin, "entry", "analyze", "--entry", "E17", "--run", work, "--mode", "registered",
                   "--test-overrides", work / "ok.json")
    c.expect(code == 7 and e["error"]["code"] == "entry.refused.overrides_registered", "overrides: registered mode refused")
    (work / "res.json").write_text(json.dumps({"outcome": "null", "mode": "registered", "overrides": {}}),
                                   encoding="utf-8")
    code, e = tool(dev_bin, "entry", "check-result", work / "res.json")
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.overrides_registered",
             "result check: a registered result with overrides rejected")
    code, e = tool(dev_bin, "entry", "step", "--entry", "E17", "--step", "nope", "--run", work, "--mode", "dry")
    c.expect(code != 0, "entry step: an unknown step or a folder without steps.json is refused")


# five development songs (n >= 5 keeps the exact Hodges-Lehmann interval finite; names outside PAIRS so no unit merges)
DEV = {"main-04": "pop", "main-05": "rock", "main-06": "trap", "main-07": "rnb", "main-08": "lofi_hiphop"}
DEV_SEEDS = [9201, 9202]


def planted_files(analysis_text=None, overrides=None):
    frozen = {"schema": freeze.SCHEMA, "runner_version": freeze.RUNNER_VERSION,
              "entries": {"E17": json.loads((EP.REPO / "scripts/experiments/frozen.json").read_text(
                  encoding="utf-8"))["entries"]["E17"]}, "claim_table_rules": {"path": freeze.RULES, "sha256": None}}
    files = {"scripts/experiments/validated_methods.json": None, "scripts/experiments/frozen.json": json.dumps(frozen),
             "scripts/experiments/stats.py": None, "docs/lab/reference/catalog/strategies.md":
             (EP.REPO / "tests/resources/generated/reference/catalog/strategies.md").read_bytes()}
    for song, genre in DEV.items():
        files[f"tests/fixtures/r6/main/songs/{song}.mgl"] = (EP.REPO / f"tests/fixtures/mgl/genres/{genre}.mgl").read_bytes()
    if analysis_text is not None:
        files[E17] = analysis_text
    if overrides is not None:
        files["scripts/experiments/e17/test-overrides.json"] = json.dumps(overrides)
    return files


def s_equivalence(c, dev_bin, oracle_text, work):
    """S: five development songs and development seeds 9201, 9202 (old: the SEEDS line of the oracle copy, as the old
    test sets it; new: the test override) through the runner in dry mode on real studio binaries."""
    line = "SEEDS = [20261203, 20261204, 20261205, 20261206, 20261207]"
    bounded = oracle_text.replace(line, f"SEEDS = {DEV_SEEDS}")
    c.expect(bounded != oracle_text, "S: the oracle has the SEEDS line to bound")
    runs = {}
    for side, files in (("old", planted_files(bounded)), ("new", planted_files(overrides={"SEEDS": DEV_SEEDS}))):
        with EP.EntryRoot("E17", files, recorded=True) as p:
            r, res = p.run("--seeds", ",".join(map(str, DEV_SEEDS)), dev_bin=dev_bin, timeout=1700)
            dest = work / side
            shutil.copytree(p.out, dest)
            runs[side] = (res, dest, r)
    (ro, old_dir, r_old), (rn, new_dir, _) = runs["old"], runs["new"]
    # condition 9 (T011): the keys the analysis requires, present in the real studio output of the S run
    real = {"snapshot": [], "analyze": []}
    for x in RX.read_listing(new_dir / RX.RECORDED_INDEX):
        if x["argv"][2] in real and x["exit"] == 0:
            real[x["argv"][2]].append(json.loads((new_dir / x["path"]).read_bytes())["result"])
    seams = [r["seams"] for r in real["analyze"]]
    c.expect(real["snapshot"] and real["analyze"] and
             all("realisation" in r and "sha256" in r["output"] for r in real["snapshot"]) and
             all("realisation" in r and "seams" in r for r in real["analyze"]) and
             all("cadence_scope_flags" in m and ("cadence_voice_separation" in m or "voice_separation" in m) and
                 all({"index", "tick", "section_after", "cadence_subtype", "values"} <= set(b) for b in m["boundaries"])
                 for m in seams),
             f"condition 9: the real snapshot and analyze --all outputs carry every required key "
             f"({len(real['snapshot'])}, {len(real['analyze'])})")
    c.expect(rn is not None, "S new: result written")
    rn = rn or {}
    if ro is None:
        # The development songs give all-zero paired differences, so an exact Hodges-Lehmann interval is infinite: the
        # old runner raised ValueError writing -inf (no result.json); the new analysis stops on the same non-finite
        # value (mg_evidence exit 1) and the runner records not_run. Same unit class: the run (condition 5).
        att = [json.loads(ln) for ln in (new_dir / "attempts.jsonl").read_text(encoding="utf-8").splitlines()]
        last = [a for a in att if a.get("kind") == "analysis"][-1]
        # The old side's wording depends on the oracle runner revision: Python's json error ("Out of range float values")
        # before the runner's non-finite guard, "a non-finite number in the analysis result" after it (pin ddee2c681).
        old_nonfinite = ("Out of range float values" in r_old.stderr or
                         "a non-finite number in the analysis result" in r_old.stderr)
        c.expect(old_nonfinite and rn.get("outcome") == "not_run" and
                 last["args"][:2] == ["entry", "analyze"] and last["exit"] == 1,
                 f"S: the old non-finite raise and the new stop on the same value both end the run: {rn.get('reason')} "
                 f"(new outcome {rn.get('outcome')}, last analysis attempt {last.get('args', [])[:2]} exit {last.get('exit')}, "
                 f"old stderr names the non-finite value: {old_nonfinite}; old stderr tail "
                 f"{r_old.stderr[-300:]!r})")
        names = ["raw.json"]
    else:
        c.expect(ro.get("outcome") == rn.get("outcome") and ro.get("reason") == rn.get("reason"),
                 f"S: same outcome category and reason (values withheld, condition 4): {ro.get('reason')} "
                 f"{rn.get('reason')}")
        code, env = tool(dev_bin, "equiv", "compare", old_dir, new_dir, "--class", "S", "--exclude", "scripts_r6_sha256",
                         "--exclude", "overrides", "--out", work / "comparison.json")
        res = (env or {}).get("result") or {}
        c.expect(code == 0 and res.get("verdict") == "identical" and res["counts"]["different"] == 0,
                 f"S: equiv compare identical, 0 different fields: exit {code} {json.dumps(res)[:1500]}")
        names = []
    names += sorted({q.relative_to(d).as_posix() for d in (old_dir, new_dir) for q in d.rglob("*")
                     if q.is_file() and q.suffix in (".json", ".mid") and not q.relative_to(d).as_posix().startswith(
                         ("recorded/", "manifest", "result", "steps", "raw"))})
    c.expect(len(names) > 1 and all((old_dir / n).is_file() and (new_dir / n).is_file() and
                                    (old_dir / n).read_bytes() == (new_dir / n).read_bytes() for n in names),
             f"S: raw.json and every realised file byte-identical ({len(names)}): "
             f"{[n for n in names if not ((old_dir / n).is_file() and (new_dir / n).is_file())][:5]}")
    diff = RX.call_log_difference(RX.read_listing(old_dir / RX.RECORDED_INDEX),
                                  RX.read_listing(new_dir / RX.RECORDED_INDEX))
    c.expect(diff is None, f"S: call log identical: {diff}")
    seam_table_cross_check(c, dev_bin, new_dir, work)


# T015 (F1): the fields `studio lab seam-table` and the E17 record both have. seam-table realises in memory, so
# overlap_rewrites (a property of the kept file) and smf_sha256 are compared too: both write the same V3 SMF.
CROSS_FIELDS = ("smf_sha256", "assert_ok", "smf_notes_match", "identity_same", "identity_check", "overlap_rewrites",
                "scope", "default_scope", "sep1", "metrics", "track_notes", "transition_fallback", "density_problems",
                "mg766_differs", "mg766_reason", "summary")
ROW_FIELDS = ("index", "section_after", "subtype", "hit", "defined", "pitch_jump_semitones", "harmonic_continuity",
              "density_step_signed", "density_step_abs")


def seam_table_cross_check(c, dev_bin, run_dir, work):
    """T015: every original record of the S run (step `records`, the code analyze uses) equals the record of `studio
    lab seam-table` for the same development plan, seed and engine mode on the fields both have."""
    code, env = tool(dev_bin, "entry", "step", "--entry", "E17", "--step", "records", "--run", run_dir, "--mode", "dry")
    recs = ((env or {}).get("result") or {}).get("result", {}).get("records", [])
    orig = [r for r in recs if r["set"] == "original" and r["record"] is not None]
    c.expect(code == 0 and len(orig) == len(DEV) * len(DEV_SEEDS) * 2,
             f"T015: step records lists every original realisation ({len(orig)}): exit {code} {str(env)[:300]}")
    core = Path(dev_bin) / ("midigenesis_studio_core.exe" if os.name == "nt" else "midigenesis_studio_core")
    bad, compared = [], 0
    for r in orig:
        plan = EP.REPO / f"tests/fixtures/mgl/genres/{DEV[r['song']]}.mgl"
        p = subprocess.run([str(core), "studio", "lab", "seam-table", "--input", str(plan), "--seeds", str(r["seed"]),
                            "--mode", r["engine_mode"], "--json"], capture_output=True, timeout=300)
        st = json.loads(p.stdout) if p.stdout.strip() else {}
        want = ((st.get("result") or {}).get("records") or [None])[0]
        if p.returncode != 0 or want is None:
            bad.append(f"{r['song']} s{r['seed']} {r['engine_mode']}: seam-table exit {p.returncode}")
            continue
        got = r["record"]
        for k in CROSS_FIELDS:
            if first_diff(json.loads(json.dumps(got[k])), want[k]) is not None:
                bad.append(f"{r['song']} s{r['seed']} {r['engine_mode']} {k}: {first_diff(got[k], want[k])}")
        rows = [{k: b[k] for k in ROW_FIELDS} for b in want["boundaries"]]
        if first_diff(got["boundaries"], rows) is not None:
            bad.append(f"{r['song']} s{r['seed']} {r['engine_mode']} boundaries: {first_diff(got['boundaries'], rows)}")
        compared += 1
    c.expect(compared == len(orig) and not bad,
             f"T015: {compared} records equal `studio lab seam-table` on {len(CROSS_FIELDS) + 1} fields: {bad[:4]}")
    # planted: a record whose boundary subtype differs is found by the same comparison
    if orig:
        r = json.loads(json.dumps(orig[0]["record"]))
        r["boundaries"] = [dict(b, hit=1 - b["hit"]) for b in r["boundaries"]] or [{"hit": 1}]
        c.expect(first_diff(r["boundaries"], orig[0]["record"]["boundaries"]) is not None,
                 "T015: a planted differing boundary row is found")


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r7_equiv_e17")
    oracle_root = Path(os.environ["MG_R7_ORACLE"])
    step_list = (EP.REPO / E17).read_text(encoding="utf-8")
    c.expect(source_problems(step_list) == [], f"source: step list checks {source_problems(step_list)}")
    c.expect("def plan_scan" in source_problems(step_list + "\ndef plan_scan(v):\n    return 0\n"),
             "source: a planted plan-scan function is found")
    if not a.dev_bin:
        print("no binaries: source checks only")
        return c.done()
    T = load(EP.REPO / "tests" / "r6" / "e17" / "test_e17.py", "e17_old_test")
    oldmod = load(oracle_root / E17, "e17_oracle")
    newmod = load(EP.REPO / E17, "e17_steps")
    with tempfile.TemporaryDirectory(prefix="r7-e17-") as tmp:
        work = Path(tmp)
        (work / "d").mkdir()
        describe_cases(c, a.dev_bin, oldmod, work / "d")
        keep = p_equivalence(c, T, oldmod, newmod, a.dev_bin, work / "p")
        conditions(c, T, oldmod, newmod, a.dev_bin, work / "p", keep)
        (work / "s").mkdir()
        s_equivalence(c, a.dev_bin, (oracle_root / E17).read_text(encoding="utf-8"), work / "s")
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
