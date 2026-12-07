"""research.r7_equiv_e59 (MG-934): the E59 step list plus `mg_evidence entry analyze --entry E59` against the old
analysis (the oracle export of scripts/experiments/e59 at the pre-migration revision, MG_R7_ORACLE).

S: three development songs (tests/fixtures/mgl/genres) planted as main-01..03 with development seeds 11 and 12, run
through the repository's runner in dry mode on two planted roots (old: oracle text with SONGS/SEEDS edited as the old
test bounds it; new: the step list with scripts/experiments/e59/test-overrides.json), compared with `mg_evidence equiv
compare --class S` (excluded: `overrides`, the code-identity `scripts_r6_sha256`), controls.json, per-metric.json and
every control byte for byte, and the call log (old calls plus the declared `lab control` calls). I: the 24 R6-004 songs
realised and their 216 controls from `lab control` byte-identical to the oracle's write_smf(make_control(...)) (no
statistic). P: planted recorded runs for the failure paths, the five MG-909 refusals, extra/reordered calls, D7, MG-895
parity, describe, overrides refusals and the source check. Never registered, never the holdout.
"""
import importlib.util
import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
import entry_plant as EP  # noqa: E402
import freeze  # noqa: E402
import run_experiment as RX  # noqa: E402

E59 = "scripts/experiments/e59/analysis.py"
DEV = {"main-01": "pop", "main-02": "rock", "main-03": "trap"}
SEEDS = [11, 12]


def load_oracle(path):
    spec = importlib.util.spec_from_file_location("e59_oracle", path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def tool(dev_bin, *args):
    r = subprocess.run([str(RX.exe(Path(dev_bin), "mg_evidence")), *map(str, args), "--json"], capture_output=True,
                       timeout=600)
    return r.returncode, (json.loads(r.stdout) if r.stdout.strip() else None)


def studio(dev_bin, *args):
    r = subprocess.run([str(RX.exe(Path(dev_bin), "midigenesis_ws")), "studio", *map(str, args), "--json"],
                       capture_output=True, timeout=300, env=RX.qt_path_env(Path(dev_bin)))
    return r.returncode, (json.loads(r.stdout) if r.stdout.strip() else None)


def planted_files(analysis_text=None, overrides=None):
    frozen = {"schema": freeze.SCHEMA, "runner_version": freeze.RUNNER_VERSION,
              "entries": {"E59": json.loads((EP.REPO / "scripts/experiments/frozen.json").read_text(
                  encoding="utf-8"))["entries"]["E59"]}, "claim_table_rules": {"path": freeze.RULES, "sha256": None}}
    files = {"scripts/experiments/validated_methods.json": None, "scripts/experiments/frozen.json": json.dumps(frozen)}
    for song, genre in DEV.items():
        files[f"tests/fixtures/r6/main/songs/{song}.mgl"] = (EP.REPO / f"tests/fixtures/mgl/genres/{genre}.mgl").read_bytes()
    if analysis_text is not None:
        files[E59] = analysis_text
    if overrides is not None:
        files["scripts/experiments/e59/test-overrides.json"] = json.dumps(overrides)
    return files


def listing(out):
    return RX.read_listing(out / RX.RECORDED_INDEX)


def source_problems(text):
    """T011: the step list is 50-120 lines and holds no analysis function (SMF, generator, shape, AUC, table, outcome)."""
    lines = text.count("\n")
    banned = ("write_smf", "make_control", "shape", "triad", "rank_auc", "finite", "separation", "table",
              "composite_of", "directions", "failed", "outcome", "_vlq")
    out = [] if 50 <= lines <= 120 else [f"{lines} lines"]
    out += [f"def {b}" for b in banned if f"def {b}(" in text]
    out += ["subprocess"] if "import subprocess" in text else []
    return out


a_legacy = [None]


def s_equivalence(c, dev_bin, oracle_text, oracle, work):
    old = oracle_text.replace('SONGS = [f"main-{n:02d}" for n in range(1, 25)]', f"SONGS = {list(DEV)}")
    old = old.replace("SEEDS = (20261203, 20261204, 20261205)", f"SEEDS = {tuple(SEEDS)}")
    # research ruling 2026-12-07 (D9): the runner passes --composite; the oracle copy gets the same argv
    argv = '["analyze", "--all", "--input", str(path)]'
    c.expect(old.count(argv) == 1, "S: the oracle has the analyze argv to extend")
    old = old.replace(argv, '["analyze", "--all", "--composite", "--input", str(path)]')
    c.expect(old.count(f"SONGS = {list(DEV)}") == 1 and old.count(f"SEEDS = {tuple(SEEDS)}") == 1, "S: oracle bounded")
    runs = {}
    for side, files in (("old", planted_files(old)), ("new", planted_files(overrides={"SONGS": list(DEV), "SEEDS": SEEDS}))):
        with EP.EntryRoot("E59", files) as p:
            r, res = p.run(dev_bin=dev_bin)
            c.expect(res is not None, f"S {side}: result written {r.stdout[-300:]} {r.stderr[-800:]}")
            dest = work / side
            import shutil
            shutil.copytree(p.out, dest)
            shutil.copytree(p.root / "out" / "experiments", work / f"{side}-songs")
            runs[side] = (res or {}, dest)
    (ro, old_dir), (rn, new_dir) = runs["old"], runs["new"]
    c.expect(ro.get("outcome") == rn.get("outcome"), "S: same outcome category (values withheld, condition 4)")
    code, env = tool(dev_bin, "equiv", "compare", old_dir, new_dir, "--class", "S", "--exclude", "overrides",
                     "--exclude", "scripts_r6_sha256", "--out", work / "comparison.json")
    res = (env or {}).get("result") or {}
    c.expect(code == 0 and res.get("verdict") == "identical" and res["counts"]["different"] == 0,
             f"S: equiv compare identical, 0 different fields: exit {code} {json.dumps(res)[:1500]}")
    for name in ("controls.json", "per-metric.json"):
        c.expect((old_dir / name).read_bytes() == (new_dir / name).read_bytes(), f"S: {name} byte-identical")
    ctl_old = sorted(p.name for p in (old_dir / "controls").glob("*.mid"))
    c.expect(ctl_old == sorted(p.name for p in (new_dir / "controls").glob("*.mid")) and len(ctl_old) == 18 and
             all((old_dir / "controls" / n).read_bytes() == (new_dir / "controls" / n).read_bytes() for n in ctl_old),
             f"S: 18 controls byte-identical ({len(ctl_old)})")
    want = []
    for x in listing(old_dir):
        want.append(x)
        if x["argv"][2] == "snapshot" and x["argv"][4].endswith(f"{list(DEV)[-1]}.mgl"):
            for song in DEV:
                for gen in ("chord", "arpeggio", "random"):
                    for seed in SEEDS:
                        unit = f"{gen}-{song}-s{seed}"
                        want.append({"program": "midigenesis_ws", "config": "release", "argv": [
                            "midigenesis_ws", "studio", "lab", "control", "--kind",
                            {"chord": "constant"}.get(gen, gen), "--like", f"out/r6-dry/E-59/refs/{song}.mid",
                            "--seed", str(seed), "--out", f"out/r6-dry/E-59/controls/{unit}.mid"]})
    diff = RX.call_log_difference(want, listing(new_dir))
    c.expect(diff is None, f"S: call log = old calls plus the declared lab control calls: {diff}")
    man = json.loads((new_dir / "manifest.json").read_text(encoding="utf-8"))
    c.expect(rn.get("overrides") == {"SONGS": list(DEV), "SEEDS": SEEDS} and man.get("overrides") == rn.get("overrides")
             and "overrides" not in ro, "S: overrides in the new result.json and manifest.json only")
    idx = [sorted(ln for ln in (work / f"{s}-songs").rglob("index.csv").__next__().read_text(
        encoding="utf-8").splitlines()[1:]) for s in ("old", "new")]
    c.expect(idx[0] == idx[1] and len(idx[0]) == 3 * 2 + 18,
             f"S: songs/index.csv identical lines (3 references and their .mgl sources, 18 controls): {len(idx[0])} "
             f"{sorted(set(idx[0]) ^ set(idx[1]))[:4]}")
    legacy_parity(c, a_legacy[0], dev_bin, sorted((new_dir / "refs").glob("*.mid")))
    for p in (new_dir / "controls").glob("*.mid"):  # T018 pin on every S shape
        gen, song, seed = p.stem.split("-")[0], "-".join(p.stem.split("-")[1:3]), int(p.stem.rsplit("-s", 1)[1])
        ref = oracle.shape(new_dir / "refs" / f"{song}.mid")
        oracle.write_smf(work / "pin.mid", ref["tempo_usec"], ref["metre"], oracle.make_control(gen, ref, seed))
        c.expect((work / "pin.mid").read_bytes() == p.read_bytes(), f"pin: lab control {p.name} = oracle write_smf")
    return new_dir


def legacy_parity(c, legacy, dev_bin, refs):
    """D9 (a): the studio composite equals the legacy MG-086 composite (`midigenesis analyze`) on the SMF inputs E59
    scores (MG-895 cli.r6_studio_analyze_composite proves it on projects)."""
    for ref in refs:
        r = subprocess.run([str(Path(legacy).resolve()), "analyze", str(ref)], capture_output=True, timeout=300, env=RX.qt_path_env(Path(dev_bin)))
        leg = json.loads(r.stdout)["composite"] if r.returncode == 0 else None
        code, e = studio(dev_bin, "analyze", "--all", "--composite", "--input", ref)
        new = e["result"]["composite"] if code == 0 else None
        c.expect(leg is not None and new is not None and
                 all(leg[k] == new[k] for k in ("profile", "score", "coverage", "basis", "source")),
                 f"D9: studio composite = legacy composite on {ref.name}: {leg and leg.get('score')} {new and new.get('score')}")


def i_controls(c, dev_bin, oracle, work):
    """Class I: R6-004 references realised and their controls, byte for byte (no statistic)."""
    same = total = 0
    for song in oracle.SONGS:
        ref = work / "i" / f"{song}.mid"
        ref.parent.mkdir(parents=True, exist_ok=True)
        code, _ = studio(dev_bin, "snapshot", "--input", EP.REPO / oracle.SONG_DIR / f"{song}.mgl", "--seed",
                         oracle.BOOT_SEED, "--out", ref, "--overwrite")
        shp = oracle.shape(ref) if code == 0 else None
        for gen in oracle.GENERATORS:
            for seed in oracle.SEEDS:
                total += 1
                out = work / "i" / f"{gen}-{song}-s{seed}.mid"
                code2, _ = studio(dev_bin, "lab", "control", "--kind", {"chord": "constant"}.get(gen, gen), "--like",
                                  ref, "--seed", seed, "--out", out)
                if shp is None or code2 != 0:
                    continue
                oracle.write_smf(work / "i" / "pin.mid", shp["tempo_usec"], shp["metre"], oracle.make_control(gen, shp, seed))
                same += (work / "i" / "pin.mid").read_bytes() == out.read_bytes()
    c.expect(same == total == 216, f"I: {same} of {total} R6-004 controls byte-identical to the oracle (216)")


# ------------------------------------------------------------------------------------------------- planted runs (P)
def planted_run(work, name, calls, steps_extra, run_id="r1", files=()):
    """A run folder: recorded calls [(argv, exit, stdout bytes)], steps.json and the files a step list wrote."""
    d = work / name
    (d / "recorded").mkdir(parents=True)
    lines = []
    for n, (argv, code, data) in enumerate(calls, 1):
        rel = f"recorded/call-{n:04d}.json"
        (d / rel).write_bytes(data)
        lines.append({"run_id": run_id, "call": n, "seq": n, "path": rel, "sha256": RX.sha256(data),
                      "program": "midigenesis_ws", "config": "release", "argv": ["midigenesis_ws", "studio", *argv],
                      "exit": code})
    (d / RX.RECORDED_INDEX).write_text("".join(json.dumps(x) + "\n" for x in lines), encoding="utf-8")
    for f in files:
        (d / f).parent.mkdir(parents=True, exist_ok=True)
        (d / f).write_bytes(b"MThd")
    steps = dict({"schema": "mg.entry.steps/1", "run_id": "r1", "entry": "E59", "context": {}, "cards_call": None,
                  "items": [], "controls": [], "recorded": {"absent_reason": "planted", "entries": []}}, **steps_extra)
    (d / "steps.json").write_text(json.dumps(steps), encoding="utf-8")
    return d


def env(result):
    return json.dumps({"ok": True, "result": result}).encode("utf-8")


def report(composite, values):
    r = {"report": {"metrics": [{"id": k, "value": v} for k, v in values.items()]}}
    if composite is not None:
        r["composite"] = {"score": composite}
    return env(r)


def control_env(path):
    return env({"shape": {"tempo_usec": 500000, "metre": [4, 4], "quarters": 4.0, "bars": 1.0}, "sha256": "ab" * 32,
                "out": path})


def minimal(work, name, song_comp=0.9, ctrl_comp=0.1, snap_exit=0, snap_data=b"{}", ctrl_values=None, song_env=None):
    """One song and one control per generator (seed 11); calls: snapshot, 3 lab control, cards, 4 analyze."""
    calls = [(["snapshot"], snap_exit, snap_data)]
    controls = []
    for k, gen in enumerate(("chord", "arpeggio", "random")):
        path = f"controls/{gen}-main-01-s11.mid"
        calls.append((["lab", "control"], 0, control_env(path)))
        controls.append({"set": gen, "unit": f"{gen}-main-01-s11", "song": "main-01", "seed": 11, "path": path,
                         "calls": {"control": 2 + k, "analyze": 7 + k}})
    calls.append((["metrics", "card"], 0, env({"cards": [{"id": "harmony.chord_tone_ratio", "kind": "conformance"}]})))
    calls.append((["analyze"], 0, song_env or report(song_comp, {"harmony.chord_tone_ratio": 0.8})))
    for _ in range(3):
        calls.append((["analyze"], 0, report(ctrl_comp, ctrl_values or {"harmony.chord_tone_ratio": 0.2})))
    items = [{"unit": "main-01", "path": "refs/main-01.mid", "calls": {"snapshot": 1, "analyze": 6}}]
    return planted_run(work, name, calls, {"items": items, "controls": controls, "cards_call": 5},
                       files=["refs/main-01.mid"] + [x["path"] for x in controls])


def p_cases(c, dev_bin, work, real):
    code, e = tool(dev_bin, "entry", "analyze", "--entry", "E59", "--run", minimal(work, "ok"), "--mode", "dry")
    r = (e or {}).get("result", {})
    c.expect(code == 0 and r["result"]["outcome"] in ("null", "support") and r["cluster_bootstraps"] == [] and
             r["written"].keys() == {"controls.json", "per-metric.json"}, f"P: planted run analysed: {code} {str(e)[:600]}")
    for name, kw, status, excl in (("timeout", {"snap_exit": "timeout", "snap_data": b""}, "excluded:timeout", "timeout"),
                                   ("crash", {"snap_exit": 3, "snap_data": b""}, "excluded:exit 3", "crash exit 3"),
                                   ("refused", {"snap_exit": 4}, "refused:exit 4", None)):
        code, e = tool(dev_bin, "entry", "analyze", "--entry", "E59", "--run", minimal(work, name, **kw), "--mode", "dry")
        r = (e or {}).get("result", {})
        res = r.get("result", {})
        c.expect(code == 0 and res.get("outcome") == "not_estimable" and res["coverage"][0]["status"] == status and
                 res["reason"].startswith("1 of 4 songs and controls not observed") and
                 r["exclusions"] == ([{"unit": "main-01", "reason": excl}] if excl else []),
                 f"P: {name} snapshot -> {status}, not_estimable: {str(e)[:800]}")
    code, e = tool(dev_bin, "entry", "analyze", "--entry", "E59", "--run", minimal(work, "nocomp", song_comp=None),
                   "--mode", "dry")
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.missing_key" and
             "result.composite" in e["error"]["message"] and "recorded/call-0006.json" in e["error"]["message"],
             f"P/D9 (b): a missing composite key fails the analysis (exit 5), never not_estimable: {code} {e}")
    code, e = tool(dev_bin, "entry", "analyze", "--entry", "E59", "--run",
                   minimal(work, "novalue", song_env=env({"report": {"metrics": [{"id": "x"}]}, "composite": {"score": 1}})),
                   "--mode", "dry")
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.missing_key" and
             "result.report.metrics[x].value" in e["error"]["message"], f"P: missing metric value key fails: {code} {e}")
    code, e = tool(dev_bin, "entry", "analyze", "--entry", "E59", "--run",
                   minimal(work, "nullcomp", song_env=env({"report": {"metrics": []}, "composite": {"score": None}})),
                   "--mode", "dry")
    res = ((e or {}).get("result") or {}).get("result", {})
    c.expect(code == 0 and res.get("outcome") == "not_estimable" and
             "no composite in the studio analysis of 1 of 4 items" in res["reason"] and "deviation D2" in res["reason"]
             and "secondaries" in res, f"P/D7: an emitted null composite is kept -> D2 not_estimable {res.get('reason')}")
    comp = json.loads(real["analyze_composite"].read_bytes())["result"]["composite"]["score"]
    code, e = tool(dev_bin, "entry", "analyze", "--entry", "E59", "--run",
                   minimal(work, "mg895", ctrl_comp=comp, song_env=real["analyze_composite"].read_bytes()), "--mode", "dry")
    res = ((e or {}).get("result") or {}).get("result", {})
    c.expect(code == 0 and all(v["auc"] == 0.5 for v in res["primary"]["by_generator"].values()),
             f"P: MG-895 composite read from the captured --composite envelope equals composite.score ({comp})")
    for reason, mutate in (("recorded.hash_mismatch", lambda d: (d / "recorded/call-0006.json").write_bytes(b"{}")),
                           ("recorded.missing", lambda d: (d / "recorded/call-0006.json").unlink()),
                           ("recorded.unlisted", lambda d: drop_line(d, 6))):
        d = minimal(work, reason)
        mutate(d)
        code, e = tool(dev_bin, "entry", "analyze", "--entry", "E59", "--run", d, "--mode", "dry")
        r = (e or {}).get("result", {})
        tf = r.get("technical_failures") or []
        c.expect(code == 0 and tf and tf[0]["reason"] == reason and tf[0]["kind"] == "technical_failure" and
                 tf[0]["source"] == "recorded_input", f"P: {reason} -> technical failure: {str(e)[:500]}")
    d = minimal(work, "no_manifest")
    (d / RX.RECORDED_INDEX).unlink()
    code, e = tool(dev_bin, "entry", "analyze", "--entry", "E59", "--run", d, "--mode", "dry")
    c.expect(code == 7 and e["error"]["code"] == "entry.refused.recorded.no_manifest",
             f"P: recorded.no_manifest refuses the analysis (the required metrics card read): {e}")
    d = minimal(work, "control_crash")
    set_call(d, 2, 3, b"")
    code, e = tool(dev_bin, "entry", "analyze", "--entry", "E59", "--run", d, "--mode", "dry")
    r = (e or {}).get("result", {})
    c.expect(code == 0 and r["result"]["coverage"][1]["status"] == "excluded:exit 3" and
             r["exclusions"] == [{"unit": "chord-main-01-s11", "reason": "crash exit 3"}] and
             r["result"]["outcome"] == "not_estimable", f"P: lab control crash -> excluded control: {str(e)[:600]}")
    d = minimal(work, "other_run")
    (d / "steps.json").write_text((d / "steps.json").read_text(encoding="utf-8").replace('"r1"', '"r2"'), encoding="utf-8")
    code, e = tool(dev_bin, "entry", "analyze", "--entry", "E59", "--run", d, "--mode", "dry")
    c.expect(code == 7 and e["error"]["code"] == "entry.refused.recorded.other_run", f"P: recorded.other_run refused {e}")
    base = [{"program": "p", "config": "release", "argv": [a]} for a in "abc"]
    c.expect(RX.call_log_difference(base, base + [base[0]])["kind"] == "extra" and
             RX.call_log_difference(base, [base[1], base[0], base[2]])["kind"] == "reordered",
             "P: planted extra and reordered calls give their record")


def set_call(d, call, code, data):
    (d / f"recorded/call-{call:04d}.json").write_bytes(data)
    p = d / RX.RECORDED_INDEX
    rows = [json.loads(ln) for ln in p.read_text(encoding="utf-8").splitlines()]
    for x in rows:
        if x["call"] == call:
            x["exit"], x["sha256"] = code, RX.sha256(data)
    p.write_text("".join(json.dumps(x) + "\n" for x in rows), encoding="utf-8")


class OldCtx:
    """A scripted studio for the oracle's analyze (one song, seed 11): snapshot writes a real SMF, metrics card one card,
    the song's analyze answers `song`, every control's analyze a full envelope."""

    def __init__(self, tmp, oracle, song):
        self.root, self.out_dir, self.oracle, self.song = tmp, tmp / "out", oracle, song
        self.out_dir.mkdir(parents=True)
        self.excluded, self.calls = [], 0

    def studio(self, config, program, args):
        self.calls += 1
        if args[0] == "snapshot":
            self.oracle.write_smf(args[args.index("--out") + 1], 500000, (4, 4), [(0, 60, 480, 80)])
            return 0, {"ok": True, "result": {}}
        if args[0] == "metrics":
            return 0, {"ok": True, "result": {"cards": [{"id": "harmony.chord_tone_ratio", "kind": "conformance"}]}}
        if "refs" in args[-1]:
            return self.song
        return 0, {"ok": True, "result": {"report": {"metrics": [{"id": "harmony.chord_tone_ratio", "value": 0.2}]},
                                          "composite": {"score": 0.1}}}

    def exclude(self, unit, reason):
        self.excluded.append({"unit": unit, "reason": reason})

    def check(self, *a):
        pass


def same_class(c, dev_bin, oracle, work):
    """Condition 5: where the old script raised, the new analysis fails (exit 5, a technical-failure record, the runner's
    not_run); where the old script excluded a unit, the new one excludes the same unit. Old = the oracle's analyze on a
    scripted studio; new = a planted run with the same song envelope."""
    saved = oracle.SONGS, oracle.SEEDS, oracle.RESAMPLES
    oracle.SONGS, oracle.SEEDS, oracle.RESAMPLES = ["main-01"], (11,), 50
    for name, song in (("crash", (3, None)), ("raise", (0, {"ok": True, "result": {"report": "bad", "composite": {"score": 1}}}))):
        ctx = OldCtx(work / f"old-{name}", oracle, song)
        try:
            res = oracle.analyze(ctx)
            old = ("excluded", res["coverage"][0]["status"], ctx.excluded)
        except Exception as e:  # the runner records an analysis raise as not_run
            old = ("not_run", type(e).__name__, ctx.excluded)
        run = crash_run(work) if song[0] else minimal(work, f"new-{name}", song_env=json.dumps(song[1]).encode())
        code, e = tool(dev_bin, "entry", "analyze", "--entry", "E59", "--run", run, "--mode", "dry")
        if code == 0:
            new = ("excluded", e["result"]["result"]["coverage"][0]["status"], e["result"]["exclusions"])
        else:
            new = ("not_run", e["error"]["code"], [])
        c.expect(old[0] == new[0] and (old[0] == "not_run" or old[1:] == new[1:]),
                 f"condition 5 ({name}): old {old} and new {new} give the same unit class")
    oracle.SONGS, oracle.SEEDS, oracle.RESAMPLES = saved


def crash_run(work):
    d = minimal(work, "new-crash")
    set_call(d, 6, 3, b"")
    return d


def not_run_case(c, dev_bin):
    """The runner's not_run record: the step list's `entry describe` fails (a fixed constant in the overrides)."""
    with EP.EntryRoot("E59", planted_files(overrides={"PPQ": 1})) as p:
        r, res = p.run(dev_bin=dev_bin)
        c.expect(res is not None and res["outcome"] == "not_run" and res["reason"] == "analysis_error: RuntimeError",
                 f"P: not_run when mg_evidence refuses: {res and res.get('reason')} {r.stderr[-400:]}")


def drop_line(d, call):
    p = d / RX.RECORDED_INDEX
    p.write_text("".join(ln + "\n" for ln in p.read_text(encoding="utf-8").splitlines()
                         if json.loads(ln)["call"] != call), encoding="utf-8")


def describe_cases(c, dev_bin, oracle, oracle_text, work):
    code, e = tool(dev_bin, "entry", "describe", "--entry", "E59")
    k = {n: v["value"] for n, v in e["result"]["constants"].items()}
    for name in ("SONGS", "SONG_DIR", "SEEDS", "GENERATORS", "RESAMPLES", "BOOT_SEED", "NULL_AUC", "MDE_AUC", "PPQ", "SCALE",
                 "DIRECTED", "HEADLINE", "PLANNED_PROMPTS", "RAW_TABLE_NOT_REPRESENTABLE"):
        v = getattr(oracle, name)
        c.expect(k[name] == (list(v) if isinstance(v, tuple) else v), f"describe: {name} equals the old constant")
    dev = e["result"]["deviations"]
    c.expect(dev[:8] == oracle.DEVIATIONS and len(dev) == 9 and dev[8].startswith("E59 D9: research ruling 2026-12-07"),
             "describe: deviations D1-D8 equal the old text and order, then D9 (--composite ruling)")
    c.expect(f'"headline_source": "{k["HEADLINE_SOURCE"]}"' in oracle_text, "describe: headline source equals the old text")
    over = {n for n, v in e["result"]["constants"].items() if v["overridable"]}
    c.expect(over == {"SONGS", "SEEDS"}, f"describe: only SONGS and SEEDS overridable {over}")
    (work / "bad.json").write_text('{"RESAMPLES": 5}', encoding="utf-8")
    code, e = tool(dev_bin, "entry", "describe", "--entry", "E59", "--test-overrides", work / "bad.json")
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.override_fixed", "overrides: a fixed constant refused")
    (work / "ok.json").write_text('{"SONGS": ["main-01"]}', encoding="utf-8")
    code, e = tool(dev_bin, "entry", "analyze", "--entry", "E59", "--run", work, "--mode", "registered",
                   "--test-overrides", work / "ok.json")
    c.expect(code == 7 and e["error"]["code"] == "entry.refused.overrides_registered", "overrides: registered mode refused")
    (work / "res.json").write_text(json.dumps({"outcome": "null", "mode": "registered", "overrides": {}}), encoding="utf-8")
    code, e = tool(dev_bin, "entry", "check-result", work / "res.json")
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.overrides_registered",
             "result check: a registered result with overrides rejected")
    code, e = tool(dev_bin, "entry", "describe", "--entry", "E99")
    c.expect(code == 2, "describe: unknown entry exit 2")


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r7_equiv_e59")
    oracle_path = Path(os.environ["MG_R7_ORACLE"]) / E59
    oracle_text = oracle_path.read_text(encoding="utf-8")
    oracle = load_oracle(oracle_path)
    step_list = (EP.REPO / E59).read_text(encoding="utf-8")
    c.expect(source_problems(step_list) == [], f"source: step list checks {source_problems(step_list)}")
    c.expect(source_problems(step_list + "\ndef rank_auc(a, b):\n    return 0\n") == ["def rank_auc"],
             "source: a planted rank_auc is found")
    real_dir = EP.REPO / "tests" / "evidence" / "entries" / "e59" / "real"
    real = {p.stem: p for p in real_dir.glob("*.json") if p.name != "manifest.json"}
    manifest = json.loads((real_dir / "manifest.json").read_text(encoding="utf-8"))
    c.expect(all(RX.sha256(real[n].read_bytes()) == h for n, h in manifest["files"].items()), "real: capture manifest")
    keys = {"lab_control": [("result", "sha256"), ("result", "shape", "tempo_usec"), ("result", "shape", "metre"),
                            ("result", "shape", "quarters")],
            "analyze_composite": [("result", "report", "metrics"), ("result", "composite", "score")],
            "metrics_card": [("result", "cards")]}
    for name, paths in keys.items():
        doc = json.loads(real[name].read_bytes())
        for path in paths:
            v = doc
            for k in path:
                v = v.get(k) if isinstance(v, dict) else None
            c.expect(v is not None, f"condition 9: {'.'.join(path)} in the real {name} capture")
    m0 = json.loads(real["analyze_composite"].read_bytes())["result"]["report"]["metrics"][0]
    card = json.loads(real["metrics_card"].read_bytes())["result"]["cards"][0]
    c.expect("id" in m0 and "value" in m0 and "id" in card and "kind" in card, "condition 9: metrics[].id|value, cards[].id|kind")
    if not a.dev_bin:
        print("no binaries: planted and source checks only")
        return c.done()
    with tempfile.TemporaryDirectory(prefix="r7-e59-") as tmp:
        work = Path(tmp)
        (work / "d").mkdir()
        describe_cases(c, a.dev_bin, oracle, oracle_text, work / "d")
        p_cases(c, a.dev_bin, work / "p", real)
        not_run_case(c, a.dev_bin)
        same_class(c, a.dev_bin, oracle, work / "c5")
        a_legacy[0] = a.midigenesis
        s_equivalence(c, a.dev_bin, oracle_text, oracle, work / "s")
        i_controls(c, a.dev_bin, oracle, work)
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
