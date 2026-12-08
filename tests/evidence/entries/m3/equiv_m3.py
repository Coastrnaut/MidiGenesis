"""research.r7_equiv_e03 / research.r7_equiv_e64 (MG-938, Round 7 M3): an entry's step list plus `mg_evidence entry
analyze` against the old analysis (the oracle export of scripts/experiments/eNN at the pre-migration revision,
MG_R7_ORACLE).

Per entry: the source check of the step list; the describe census against the oracle's constants; condition 9 (every key
the C++ reads appears in a real capture, tests/evidence/entries/m3/real, sha256 manifest); planted recorded runs for the
failure paths, the MG-909 refusals, missing required keys (exit 5), overrides and other_run; then the old and the new
side through the repository's runner in dry mode on planted roots (old: the oracle text bounded by line replacement;
new: the step list with test-overrides.json), compared with `mg_evidence equiv compare --class S` (excluded: `overrides`
and the code-identity `scripts_r6_sha256`), the run files byte for byte, the kept songs (plans and written SMFs, through
songs/index.csv) and the call log (old calls plus the declared new calls). Inputs: development songs
(tests/fixtures/mgl/genres) and synthetic plans from non-registered seeds, planted under main-NN names. Never
registered, never the holdout.
"""
import importlib.util
import json
import os
import random
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[2] / "r6" / "runner"))
import entry_plant as EP  # noqa: E402
import freeze  # noqa: E402
import run_experiment as RX  # noqa: E402

REAL = HERE / "real"
KEYS = {  # condition 9: studio keys the entry readers take, per real capture
    "help": [("result", "commands", 0, "id")],
    "plan_set": [("result", "probe_track"), ("result", "sha256")],
    "plan_set_cross": [("result", "probe_track")],
    "smf_dump": [("result", "ppq"), ("result", "tracks", 0, "name"), ("result", "notes"), ("result", "input", "sha256")],
    "export_mid": [("result", "files", 0, "name")],
    "export_mgproj": [("result", "files", 0, "name")],
    "analyze_all": [("result", "report", "metrics", 0, "id"), ("result", "report", "metrics", 0, "value"),
                    ("result", "report", "metrics", 0, "unknown")],
    "metrics_card": [("result", "cards", 0, "id"), ("result", "cards", 0, "definition", "formula"),
                     ("result", "cards", 0, "definition", "scope"), ("result", "cards", 0, "definition", "unknown_when")],
    "lab_perturb": [("result", "status"), ("result", "moved")],
    "smf_write": [("result", "sha256")],
    "snapshot": [("result", "output", "sha256")],
    "reproduce": [("result", "build", "compiler"), ("result", "build", "fpMode"), ("result", "build", "buildType"),
                  ("result", "build", "engineVersion")],
    "smf_diff_events": [("result", "identical"), ("result", "first_difference", "track_name")],
    "smf_diff_events_same": [("result", "first_difference")],
    "metrics": [("result", "values")],
    "smf_diff_notes": [("result", k) for k in ("notes_a", "notes_b", "exact", "lost", "added", "diffs", "f1",
                                               "tempo_identical", "metre_identical", "reported", "unreported",
                                               "drop_items")],
    "validity_matrix": [("result", "columns"), ("result", "pieces", 0, "piece_sha256"), ("result", "pieces", 0, "values"),
                        ("result", "skipped"), ("result", "manifest", "metric_registry_size")],
}
for _f in ("declared", "primary", "alternate", "contrast"):  # chore C19 captures (tests/r6/e44/fixtures)
    KEYS[f"validity_matrix_{_f}"] = KEYS["validity_matrix"] + [
        ("result", "engine_family", k) for k in ("engine_cells", "substituted", "kept_declared", "fallback",
                                                 "authored_cells", "own_engine", "fallbacks", "notes_sha256")]
BANNED = {"E03": ("edit_plan", "set_section_item", "first_item", "measure", "tension_index", "realise", "mde_at",
                  "median_row", "run_grid", "unit_row", "decide", "discover"),
          "E64": ("discover", "card_inputs", "analyze_file", "moved", "rebuild", "perturb", "change", "song_cells",
                  "graded"),
          "E01": ("compare", "sha", "rate", "write_table", "build_label", "catalog_missing", "pair_rate", "units"),
          "E07": ("compare", "named_notes", "covered", "rt_c08_2", "path_counts", "decompile_path", "crashed"),
          "E44": ("realise", "table_of", "fast_ratio", "control_column", "block", "rand_index", "shuffle_null",
                  "recorded_plans", "family_report", "dup_keys", "census", "dedup_sensitivity")}


def load_oracle(path):
    spec = importlib.util.spec_from_file_location("m3_oracle", path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def tool(dev_bin, *args):
    r = subprocess.run([str(Path(dev_bin) / "mg_evidence.exe"), *map(str, args), "--json"], capture_output=True,
                       timeout=900)
    return r.returncode, (json.loads(r.stdout) if r.stdout.strip() else None)


def source_problems(text, eid):
    lines = text.count("\n")
    out = [] if 50 <= lines <= 120 else [f"{lines} lines"]
    out += [f"def {b}" for b in BANNED[eid] if f"def {b}(" in text]
    out += [f"import {m}" for m in ("stats", "smf", "subprocess", "hashlib", "re") if f"\nimport {m}\n" in text]
    return out


def synthetic_plan(seed):
    """A synthetic plan from the pop template (S): tempo, key and section energies drawn with a non-registered seed."""
    rng = random.Random(seed)
    text = (EP.REPO / "tests/fixtures/mgl/genres/pop.mgl").read_text(encoding="utf-8")
    out = []
    for ln in text.splitlines():
        if ln.startswith("TEMPO "):
            ln = f"TEMPO {rng.randint(84, 140)}"
        elif ln.startswith("KEY "):
            ln = "KEY " + rng.choice(["C_MAJOR", "G_MAJOR", "A_MINOR", "D_MINOR"])
        elif ln.startswith("SECTION") and "ENERGY " in ln:
            head, rest = ln.split("ENERGY ", 1)
            ln = head + f"ENERGY {rng.randint(2, 9) / 10:g}" + rest[rest.index(";"):]
        out.append(ln)
    return "\n".join(out) + "\n"


def planted_files(eid, songs, analysis_text=None, overrides=None):
    frozen = {"schema": freeze.SCHEMA, "runner_version": freeze.RUNNER_VERSION,
              "entries": {eid: json.loads((EP.REPO / "scripts/experiments/frozen.json").read_text(
                  encoding="utf-8"))["entries"][eid]}, "claim_table_rules": {"path": freeze.RULES, "sha256": None}}
    nn = eid[1:].zfill(2)
    files = {"scripts/experiments/validated_methods.json": None, "scripts/experiments/frozen.json": json.dumps(frozen)}
    for song, text in songs.items():
        files[f"tests/fixtures/r6/main/songs/{song}.mgl"] = text
    if analysis_text is not None:
        files[f"scripts/experiments/e{nn}/analysis.py"] = analysis_text
    if overrides is not None:
        files[f"scripts/experiments/e{nn}/test-overrides.json"] = json.dumps(overrides)
    return files


def bound(c, text, pairs, label):
    for old, new in pairs:
        c.expect(text.count(old) == 1, f"{label}: the oracle has the line to bound: {old[:60]}")
        text = text.replace(old, new)
    return text


def run_sides(c, dev_bin, eid, songs, old_text, overrides, work, extra_files=None, run_args=()):
    runs = {}
    for side, files in (("old", planted_files(eid, songs, old_text)), ("new", planted_files(eid, songs, None, overrides))):
        files.update(extra_files or {})
        with EP.EntryRoot(eid, files) as p:
            r, res = p.run(*run_args, dev_bin=dev_bin, timeout=1500)
            c.expect(res is not None, f"{side}: result written {r.stdout[-300:]} {r.stderr[-1500:]}")
            shutil.copytree(p.out, work / side)
            if (p.root / "out" / "experiments").is_dir():  # E44 keeps no songs
                shutil.copytree(p.root / "out" / "experiments", work / f"{side}-songs")
            runs[side] = res or {}
    return runs


def compare(c, dev_bin, eid, runs, work, run_files, new_calls, songs=True):
    ro, rn = runs["old"], runs["new"]
    old_dir, new_dir = work / "old", work / "new"
    c.expect(ro.get("outcome") == rn.get("outcome"), f"{eid}: same outcome category (values withheld, condition 4)")
    code, env = tool(dev_bin, "equiv", "compare", old_dir, new_dir, "--class", "S", "--exclude", "overrides",
                     "--exclude", "scripts_r6_sha256", "--out", work / "comparison.json")
    res = (env or {}).get("result") or {}
    c.expect(code == 0 and res.get("verdict") == "identical" and res.get("counts", {}).get("different") == 0,
             f"{eid}: equiv compare identical, 0 different fields: exit {code} {json.dumps(res)[:2500]}")
    for name in run_files:
        c.expect((old_dir / name).is_file() and (old_dir / name).read_bytes() == (new_dir / name).read_bytes(),
                 f"{eid}: {name} byte-identical")
    if songs:
        idx = [sorted((next((work / f"{s}-songs").rglob("index.csv"))).read_text(encoding="utf-8").splitlines()[1:])
               for s in ("old", "new")]
        c.expect(idx[0] == idx[1] and idx[0], f"{eid}: songs/index.csv identical ({len(idx[0])} kept files with sha256: "
                                              f"plans and written SMFs) {sorted(set(idx[0]) ^ set(idx[1]))[:4]}")
    old_calls, new_listing = RX.read_listing(old_dir / RX.RECORDED_INDEX), RX.read_listing(new_dir / RX.RECORDED_INDEX)
    kept = [x for x in new_listing if x["argv"][2:4] not in new_calls]
    diff = RX.call_log_difference(old_calls, kept)
    c.expect(diff is None, f"{eid}: call log = old calls (argv, order, count) plus the declared calls: {diff}")
    man = json.loads((new_dir / "manifest.json").read_text(encoding="utf-8"))
    c.expect(rn.get("overrides") is not None and man.get("overrides") == rn.get("overrides") and "overrides" not in ro,
             f"{eid}: overrides in the new result.json and manifest.json only")
    return old_dir, new_dir, new_listing


# ------------------------------------------------------------------------------------------------- planted runs (P)
def planted_run(work, name, eid, calls, steps, run_id="r1"):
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
    doc = dict({"schema": "mg.entry.steps/1", "run_id": "r1", "entry": eid, "context": {}}, **steps)
    (d / "steps.json").write_text(json.dumps(doc), encoding="utf-8")
    return d


def real(name):
    return (REAL / f"{name}.json").read_bytes()


def env(result):
    return json.dumps({"ok": True, "result": result}).encode("utf-8")


def drop_key(data, *path):
    doc = json.loads(data)
    v = doc
    for k in path[:-1]:
        v = v[k]
    del v[path[-1]]
    return json.dumps(doc).encode("utf-8")


def set_call(d, call, code, data):
    (d / f"recorded/call-{call:04d}.json").write_bytes(data)
    p = d / RX.RECORDED_INDEX
    rows = [json.loads(ln) for ln in p.read_text(encoding="utf-8").splitlines()]
    for x in rows:
        if x["call"] == call:
            x["exit"], x["sha256"] = code, RX.sha256(data)
    p.write_text("".join(json.dumps(x) + "\n" for x in rows), encoding="utf-8")


def unlist(d, call):
    """The call's file stays, its listing row goes (MG-909 recorded.unlisted)."""
    p = d / RX.RECORDED_INDEX
    rows = [ln for ln in p.read_text(encoding="utf-8").splitlines() if json.loads(ln)["call"] != call]
    p.write_text("".join(ln + "\n" for ln in rows), encoding="utf-8")


def analyze_run(dev_bin, d, eid, overrides=None, mode="dry"):
    args = ["entry", "analyze", "--entry", eid, "--run", d, "--mode", mode]
    if overrides is not None:
        (d / "ovr.json").write_text(json.dumps(overrides), encoding="utf-8")
        args += ["--test-overrides", d / "ovr.json"]
    return tool(dev_bin, *args)


def common_p(c, dev_bin, eid, work, make, overrides, call=3):
    """Refusals (MG-909) of a unit's call, other_run, overrides in registered mode and the result check, shared by all
    entries (a refused catalog or build-label read refuses the whole analysis instead)."""
    rel = f"recorded/call-{call:04d}.json"
    for reason, mutate in (("recorded.hash_mismatch", lambda d: (d / rel).write_bytes(b"{}")),
                           ("recorded.missing", lambda d: (d / rel).unlink()),
                           ("recorded.unlisted", lambda d: unlist(d, call))):
        d = make(work, reason)
        mutate(d)
        code, e = analyze_run(dev_bin, d, eid, overrides)
        tf = ((e or {}).get("result") or {}).get("technical_failures") or []
        c.expect(code == 0 and tf and tf[0]["reason"] == reason and tf[0]["source"] == "recorded_input",
                 f"P {eid}: {reason} -> technical failure record: {code} {str(e)[:500]}")
    d = make(work, "no_manifest")
    (d / RX.RECORDED_INDEX).unlink()
    code, e = analyze_run(dev_bin, d, eid, overrides)
    c.expect(code == 7 and e["error"]["code"] == "entry.refused.recorded.no_manifest", f"P {eid}: no_manifest refused {e}")
    d = make(work, "other_run")
    (d / "steps.json").write_text((d / "steps.json").read_text(encoding="utf-8").replace('"r1"', '"r2"'), encoding="utf-8")
    code, e = analyze_run(dev_bin, d, eid, overrides)
    c.expect(code == 7 and e["error"]["code"] == "entry.refused.recorded.other_run", f"P {eid}: other_run refused {e}")
    code, e = analyze_run(dev_bin, make(work, "registered"), eid, overrides, mode="registered")
    c.expect(code == 7 and e["error"]["code"] == "entry.refused.overrides_registered", f"P {eid}: overrides refused "
                                                                                      f"in registered mode {e}")
    (work / "res.json").write_text(json.dumps({"outcome": "null", "mode": "registered", "overrides": {}}), encoding="utf-8")
    code, e = tool(dev_bin, "entry", "check-result", work / "res.json")
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.overrides_registered", f"P {eid}: result check rejects "
                                                                                         "a registered result with overrides")
    base = [{"program": "p", "config": "release", "argv": [a]} for a in "abc"]
    c.expect(RX.call_log_difference(base, base + [base[0]])["kind"] == "extra" and
             RX.call_log_difference(base, [base[1], base[0], base[2]])["kind"] == "reordered",
             f"P {eid}: planted extra and reordered calls give their record")


# ------------------------------------------------------------------------------------------------------------- E03
E03_OVR = {"SONGS": ["main-01"], "SEEDS": [11], "PARAMS": {"density": [0.0, 1.0]}, "CROSS": [0.0, 1.0]}


def e03_minimal(work, name, export_code=0, export_data=None, dump=None, help_data=None, param="density"):
    """One song, density at two levels and four cross cells, seed 11; calls: help, then (plan set, export, dump) x 6."""
    calls = [(["--help"], 0, help_data or real("help"))]
    grid, cross = [], []
    for k in range(6):
        n = len(calls) + 1
        first = k == 0
        calls += [(["plan", "set"], 0, real("plan_set")),
                  (["export"], export_code if first else 0, export_data if first and export_data is not None else real("export_mid")),
                  (["smf", "dump"], 0, dump or real("smf_dump"))]
        cell = {"seed": 11, "export": n + 1, "file": True, "dump": n + 2}
        if k < 2:
            grid.append({"param": param, "level": [0.0, 1.0][k], "plan_call": n, "cells": [cell]})
        else:
            t, e = divmod(k - 2, 2)
            cross.append({"t": [0.0, 1.0][t], "e": [0.0, 1.0][e], "plan_call": n, "cells": [cell]})
    return planted_run(work, name, "E03", calls, {"catalog_call": 1, "songs": [{"song": "main-01", "grid": grid,
                                                                                "cross": cross}]})


def e03_p(c, dev_bin, work):
    code, e = analyze_run(dev_bin, e03_minimal(work, "ok"), "E03", E03_OVR)
    r = ((e or {}).get("result") or {})
    res = r.get("result") or {}
    c.expect(code == 0 and res.get("outcome") in ("null", "support", "contrary") and r["written"].keys() == {"per-song.json"}
             and res["primary"]["by_param"]["density"]["dead_zones"] == 1, f"P E03: planted run analysed {str(e)[:800]}")
    for name, kw, status, excl in (("crash", {"export_code": 3, "export_data": b""}, "excluded:exit 3", "crash exit 3"),
                                   ("timeout", {"export_code": "timeout", "export_data": b""}, "excluded:timeout", "timeout"),
                                   ("refused", {"export_code": 5, "export_data": env({})}, "refused:exit 5", None)):
        code, e = analyze_run(dev_bin, e03_minimal(work, name, **kw), "E03", E03_OVR)
        r = (e or {}).get("result") or {}
        res = r.get("result") or {}
        c.expect(code == 0 and res.get("outcome") == "not_estimable" and res["coverage"] == [
            {"param": "density", "song": "main-01", "level": 0.0, "seed": 11, "status": status}] and
                 r["exclusions"] == ([{"unit": "density|main-01-0|11", "reason": excl}] if excl else []),
                 f"P E03: {name} export -> {status}, not_estimable with coverage: {str(e)[:800]}")
    nodrum = json.loads(real("smf_dump"))
    nodrum["result"]["notes"] = []
    code, e = analyze_run(dev_bin, e03_minimal(work, "no_measure", dump=json.dumps(nodrum).encode(), param="energy"), "E03",
                          dict(E03_OVR, PARAMS={"energy": [0.0, 1.0]}))
    res = (((e or {}).get("result") or {}).get("result")) or {}
    c.expect(code == 0 and res.get("coverage", [{}])[0].get("status") == "no_measure", f"P E03: no notes -> no_measure {res}")
    code, e = analyze_run(dev_bin, e03_minimal(work, "nokey", dump=drop_key(real("smf_dump"), "result", "ppq")), "E03",
                          E03_OVR)
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.missing_key" and "result.ppq" in e["error"]["message"]
             and "recorded/call-0004.json" in e["error"]["message"], f"P E03: missing required key -> exit 5 {e}")
    d = e03_minimal(work, "noprobekey")
    set_call(d, 2, 0, drop_key(real("plan_set"), "result", "probe_track"))
    code, e = analyze_run(dev_bin, d, "E03", E03_OVR)
    c.expect(code == 5 and "result.probe_track" in e["error"]["message"], f"P E03: missing probe_track -> exit 5 {e}")
    help_noexport = env({"commands": [{"id": "info"}]})
    d = planted_run(work, "noexport", "E03", [(["--help"], 0, help_noexport)], {"catalog_call": 1, "songs": []})
    code, e = analyze_run(dev_bin, d, "E03")
    res = (((e or {}).get("result") or {}).get("result")) or {}
    c.expect(code == 0 and res.get("outcome") == "not_estimable" and [x["param"] for x in res["coverage"]] ==
             ["density", "energy", "swing", "velocity", "tension", "cross"] and
             all(x == {"param": x["param"], "cells": "all", "status": "no_export_command"} for x in res["coverage"]),
             f"P E03: no export command -> not_estimable, every parameter and the cross arm: {res}")
    common_p(c, dev_bin, "E03", work / "common", e03_minimal, E03_OVR)


def e03_census(c, dev_bin, oracle):
    code, e = tool(dev_bin, "entry", "describe", "--entry", "E03")
    k = {n: v["value"] for n, v in e["result"]["constants"].items()}
    for name in ("SONGS", "SEEDS", "SONG_DIR", "GRID", "PARAMS", "CROSS", "THRESHOLD", "ALPHA", "DEAD_ZONE_UPHELD",
                 "SWING_PROBE", "DRUM_PROBE", "DRUM_CHANNEL", "RAW_TABLE_NOT_REPRESENTABLE"):
        v = getattr(oracle, name)
        c.expect(k[name] == json.loads(json.dumps(v)), f"describe E03: {name} equals the old constant")
    c.expect(k["PARAM_ORDER"] == list(oracle.PARAMS), "describe E03: PARAM_ORDER is the old PARAMS dict order")
    over = {n for n, v in e["result"]["constants"].items() if v["overridable"]}
    c.expect(over == {"SONGS", "SEEDS", "PARAMS", "CROSS"}, f"describe E03: overridable {over}")
    c.expect(e["result"]["deviations"] == list(getattr(oracle, "DEVIATIONS", ())), "describe E03: no deviation notes")


def e03_equivalence(c, dev_bin, oracle_text, work):
    songs = {"main-01": (EP.REPO / "tests/fixtures/mgl/genres/rock.mgl").read_text(encoding="utf-8"),
             "main-02": synthetic_plan(7)}
    params = {"density": [0.0, 0.5, 1.0], "energy": [0.0, 0.5, 1.0], "swing": [0.0, 0.5, 1.0],
              "velocity": [0.25, 0.75, 1.5], "tension": [0.0, 0.5, 1.0]}
    old = bound(c, oracle_text, [
        ('SONGS = [f"main-{n:02d}" for n in range(1, 25)]', f"SONGS = {list(songs)}"),
        ("SEEDS = [20261203, 20261204, 20261205]", "SEEDS = [11, 12]"),
        ('PARAMS = {"density": GRID, "energy": GRID, "swing": GRID, "velocity": [0.25 + 0.125 * i for i in range(11)],\n'
         '          "tension": GRID}', f"PARAMS = {params!r}"),
        ("CROSS = (0.0, 0.5, 1.0)", "CROSS = (0.0, 1.0)")], "E03")
    ovr = {"SONGS": list(songs), "SEEDS": [11, 12], "PARAMS": params, "CROSS": [0.0, 1.0]}
    runs = run_sides(c, dev_bin, "E03", songs, old, ovr, work)
    _, new_dir, listing = compare(c, dev_bin, "E03", runs, work, ["per-song.json"], (["plan", "set"], ["smf", "dump"]))
    sets = [x for x in listing if x["argv"][2:4] == ["plan", "set"]]
    exports = [x for x in listing if x["argv"][2] == "export"]
    c.expect(len(sets) == 2 * (15 + 4) and len(exports) == 2 * len(sets),
             f"E03: one plan set per (param, level) and cross cell, 2 seeds each: {len(sets)} {len(exports)}")
    order_ok = all(listing[listing.index(s) + 1]["argv"][2] == "export" for s in sets)
    dumps_ok = all(listing[i + 1]["argv"][2:4] == ["smf", "dump"] for i, x in enumerate(listing)
                   if x["argv"][2] == "export" and x["exit"] == 0 and i + 1 < len(listing))
    c.expect(order_ok and dumps_ok, "E03: each plan set right before its first export, each smf dump right after its export")
    plans = [ln for ln in next((work / "new-songs").rglob("index.csv")).read_text(encoding="utf-8").splitlines()
             if ln.split(",")[0].endswith(".mgl")]
    c.expect(len(plans) == len(exports) - sum(1 for x in exports if x["exit"] != 0),
             f"E03: every realised song kept with its plan.mgl (compared byte for byte through the index): {len(plans)}")


# ------------------------------------------------------------------------------------------------------------- E64
def e64_overrides(oracle):
    return {"SONGS": ["main-01"], "KINDS": {"transpose": json.loads(json.dumps(oracle.KINDS["transpose"]))}}


def e64_minimal(work, name, identity=None, analyze=None, cards=None):
    """One song: help, cards, the chain (analyze, 3 exports, 3 analyses), dump, write, identity analyze, 3 transpose cells."""
    a = analyze or real("analyze_all")
    calls = [(["--help"], 0, real("help")), (["metrics", "card"], 0, cards or real("metrics_card")),
             (["analyze"], 0, a), (["export"], 0, real("export_mgproj")), (["export"], 0, real("export_mid")),
             (["export"], 0, real("export_mid")), (["analyze"], 0, a), (["analyze"], 0, a), (["analyze"], 0, a),
             (["smf", "dump"], 0, real("smf_dump")), (["smf", "write"], 0, real("smf_write")),
             (["analyze"], 0, identity or a)]
    cells = []
    for lv in (1, 2, 3):
        calls += [(["lab", "perturb"], 0, real("lab_perturb")), (["analyze"], 0, a)]
        cells.append({"kind": "transpose", "level": lv, "perturb": len(calls) - 1, "analyze": len(calls)})
    names = ["analyze_plan", "export_project", "export_smf1", "export_smf2", "analyze_project", "analyze_smf1",
             "analyze_smf2", "dump", "write_identity", "analyze_identity"]
    d = planted_run(work, name, "E64", calls, {"catalog_call": 1, "cards_call": 2, "songs": [
        {"song": "main-01", "calls": {n: 3 + i for i, n in enumerate(names)}, "cells": cells}]})
    return d


def e64_prepare(dev_bin, d, ovr):
    (d / "ovr.json").write_text(json.dumps(ovr), encoding="utf-8")
    return tool(dev_bin, "entry", "step", "--entry", "E64", "--step", "perturbations", "--run", d, "--run-id", "r1",
                "--call", 2, "--test-overrides", d / "ovr.json")


def e64_p(c, dev_bin, oracle, work):
    ovr = e64_overrides(oracle)

    def make(w, name, **kw):
        d = e64_minimal(w, name, **kw)
        e64_prepare(dev_bin, d, ovr)
        return d

    d = make(work, "ok")
    code, e = analyze_run(dev_bin, d, "E64", ovr)
    res = (((e or {}).get("result") or {}).get("result")) or {}
    c.expect(code == 0 and res.get("outcome") == "support" and len(res["coverage"]) == 4 and
             all(x["status"] == "observed" for x in res["coverage"]), f"P E64: planted run analysed {str(e)[:800]}")
    pj = json.loads((d / "perturbations.json").read_text(encoding="utf-8"))
    c.expect(set(pj) == {"seed_base", "rng", "kinds", "format_loss_rule"} and pj["format_loss_rule"]["card_inputs"] and
             pj["format_loss_rule"]["card_input_pattern"] == oracle.CARD_INPUT.pattern,
             f"P E64: perturbations step writes the card-named inputs before any arm: {pj['format_loss_rule']}")
    code, w = tool(dev_bin, "entry", "step", "--entry", "E64", "--step", "writer", "--run", d, "--run-id", "r1",
                   "--call", 8, "--call", 12)
    c.expect(code == 0 and w["result"]["writer"] == "observed", f"P E64: writer step observed {w}")
    moved = json.loads(real("analyze_all"))
    moved["result"]["report"]["metrics"][0]["value"] = 12345.0
    moved["result"]["report"]["metrics"][0]["unknown"] = False
    d = make(work, "writer_moved", identity=json.dumps(moved).encode())
    code, w = tool(dev_bin, "entry", "step", "--entry", "E64", "--step", "writer", "--run", d, "--run-id", "r1",
                   "--call", 8, "--call", 12)
    c.expect(code == 0 and w["result"]["writer"] == "writer_moved", f"P E64: a planted writer move -> writer_moved {w}")
    p = d / "steps.json"
    doc = json.loads(p.read_text(encoding="utf-8"))
    doc["songs"][0]["cells"] = []
    p.write_text(json.dumps(doc), encoding="utf-8")
    code, e = analyze_run(dev_bin, d, "E64", ovr)
    res = (((e or {}).get("result") or {}).get("result")) or {}
    c.expect(code == 0 and res.get("outcome") == "not_estimable" and
             [x["status"] for x in res["coverage"]] == ["observed"] + ["writer_moved"] * 3 and
             res["secondary"]["writer_moved"] == ["main-01"], f"P E64: writer move -> cells not run, named: {str(res)[:600]}")
    d = make(work, "crash")
    set_call(d, 3, 3, b"")
    code, e = analyze_run(dev_bin, d, "E64", ovr)
    r = (e or {}).get("result") or {}
    c.expect(code == 0 and r["result"]["coverage"][0]["status"] == "excluded:exit 3" and
             r["exclusions"] == [{"unit": "main-01", "reason": "crash exit 3"}] and
             [x["status"] for x in r["result"]["coverage"][1:]] == ["not_reached"] * 3,
             f"P E64: crash of the plan analysis -> excluded, cells not reached: {str(e)[:600]}")
    na = json.loads(real("lab_perturb"))
    na["result"]["status"] = "not_applicable"
    d = make(work, "not_applicable")
    for call in (13, 15, 17):
        set_call(d, call, 0, json.dumps(na).encode())
    code, e = analyze_run(dev_bin, d, "E64", ovr)
    res = (((e or {}).get("result") or {}).get("result")) or {}
    c.expect(code == 0 and [x["status"] for x in res["coverage"][1:]] == ["not_applicable"] * 3,
             f"P E64: lab perturb not_applicable (no pitched voice) -> cell not_applicable {str(res)[:400]}")
    nokey = json.loads(real("analyze_all"))
    del nokey["result"]["report"]["metrics"][0]["unknown"]
    d = make(work, "nokey", analyze=json.dumps(nokey).encode())
    code, e = analyze_run(dev_bin, d, "E64", ovr)
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.missing_key" and ".unknown" in e["error"]["message"],
             f"P E64: missing required key unknown -> exit 5 {e}")
    d = make(work, "stale_perturbations")
    (d / "perturbations.json").write_text("{}", encoding="utf-8")
    code, e = analyze_run(dev_bin, d, "E64", ovr)
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.perturbations", f"P E64: perturbations.json "
                                                                                   f"must match the recorded cards {e}")
    d = planted_run(work, "nocommand", "E64", [(["--help"], 0, env({"commands": [{"id": "export"}]}))],
                    {"catalog_call": 1, "cards_call": None, "songs": []})
    code, e = analyze_run(dev_bin, d, "E64", ovr)
    res = (((e or {}).get("result") or {}).get("result")) or {}
    c.expect(code == 0 and res.get("outcome") == "not_estimable" and
             [x["arm"] for x in res["coverage"]] == ["null", "transpose-1", "transpose-2", "transpose-3"] and
             all(x["status"] == "no_command" for x in res["coverage"]), f"P E64: no analyze -> not_estimable {res}")
    common_p(c, dev_bin, "E64", work / "common", make, ovr)


def e64_census(c, dev_bin, oracle):
    code, e = tool(dev_bin, "entry", "describe", "--entry", "E64")
    k = {n: v["value"] for n, v in e["result"]["constants"].items()}
    for name in ("SONGS", "SEED", "SONG_DIR", "DRUM_CHANNEL", "KINDS"):
        c.expect(k[name] == json.loads(json.dumps(getattr(oracle, name))), f"describe E64: {name} equals the old constant")
    c.expect(k["CARD_INPUT"] == oracle.CARD_INPUT.pattern, "describe E64: CARD_INPUT equals the old pattern")
    c.expect(k["KIND_ORDER"] == list(oracle.KINDS), "describe E64: KIND_ORDER is the old KINDS dict order")
    over = {n for n, v in e["result"]["constants"].items() if v["overridable"]}
    c.expect(over == {"SONGS", "KINDS"}, f"describe E64: overridable {over}")


def e64_equivalence(c, dev_bin, oracle_text, work):
    songs = {"main-01": synthetic_plan(7), "main-02": synthetic_plan(11)}
    old = bound(c, oracle_text, [('SONGS = [f"main-{n:02d}" for n in range(1, 25)]', f"SONGS = {list(songs)}")], "E64")
    runs = run_sides(c, dev_bin, "E64", songs, old, {"SONGS": list(songs)}, work)
    old_dir, new_dir, listing = compare(c, dev_bin, "E64", runs, work, ["perturbations.json", "cells.json"],
                                        (["smf", "dump"], ["smf", "write"], ["lab", "perturb"]))
    for song in songs:
        names = sorted(p.name for p in (old_dir / "songs-e64" / song).glob("*.mid"))
        same = all((old_dir / "songs-e64" / song / n).read_bytes() == (new_dir / "songs-e64" / song / n).read_bytes()
                   for n in names)
        c.expect(len(names) == 10 and same, f"E64 {song}: writer identity and nine perturbations byte-identical ({names})")
    c.expect(sum(1 for x in listing if x["argv"][2:4] == ["lab", "perturb"]) == 18, "E64: nine lab perturb calls per song")


# ------------------------------------------------------------------------------------------------------------- E01
def e01_census(c, dev_bin, oracle):
    code, e = tool(dev_bin, "entry", "describe", "--entry", "E01")
    k = {n: v["value"] for n, v in e["result"]["constants"].items()}
    for name in ("ENGINE_DIRS", "SONGS", "SONG_IDS", "N_SEEDS", "COMMANDS", "ARMS", "DECISIVE", "PERTURBATIONS"):
        c.expect(k[name] == json.loads(json.dumps(getattr(oracle, name))), f"describe E01: {name} equals the old constant")
    c.expect(k["PERTURBATION_ORDER"] == list(oracle.PERTURBATIONS), "describe E01: PERTURBATION_ORDER is the old order")
    over = {n for n, v in e["result"]["constants"].items() if v["overridable"]}
    c.expect(over == {"ENGINE_DIRS", "SONG_IDS", "N_SEEDS"}, f"describe E01: overridable {over}")


E01_OVR = {"ENGINE_DIRS": [], "SONG_IDS": ["main-01"], "N_SEEDS": 1}


def e01_minimal(work, name, core=None, have=("core-release", "fp-fast-probe", "release"), snap=None, core_code=0,
                diff_code=0, diff_data=None):
    """One song, seed 11: 3 catalogs, 3 labels, 4 snapshots with 3 diffs, 5 perturbations with diffs, 2 metrics."""
    calls = [(["--help"], 0, real("help"))] * 3 + [(["reproduce"], 0, real("reproduce"))] * 3
    cats = [{"cfg": cfg, "prog": prog, "call": n + 1} for n, (cfg, prog) in enumerate(
        (("release", "midigenesis_ws"), ("release", "midigenesis_ws"), ("core-release", "midigenesis_studio_core")))]
    labels = [{"cfg": cfg, "call": 4 + n} for n, cfg in enumerate(("release", "release", "core-release"))]
    cell = {"seed": 11, "arms": {}, "diffs": {}, "perturbations": [], "metrics": {}}
    for arm in ("release", "release-repeat", "core-release", "fp-fast-probe"):
        data = (core if arm == "core-release" and core is not None else snap if arm == "release" and snap
                else real("snapshot"))
        crashed = arm == "core-release" and core_code != 0
        calls.append((["snapshot"], core_code if crashed else 0, data))
        cell["arms"][arm] = {"call": len(calls), "file": not crashed}
        if crashed:
            cell["diffs"][arm] = None
        elif arm != "release":
            same = data == real("snapshot")
            calls.append((["smf", "diff"], 0 if same else diff_code,
                          real("smf_diff_events_same") if same else diff_data or real("smf_diff_events")))
            cell["diffs"][arm] = len(calls)
    for _ in range(5):
        calls += [(["snapshot"], 0, real("snapshot")), (["smf", "diff"], 0, real("smf_diff_events_same"))]
        cell["perturbations"].append({"call": len(calls) - 1, "file": True, "diff": len(calls)})
    calls += [(["metrics"], 0, real("metrics")), (["metrics"], 0, real("metrics"))]
    cell["metrics"] = {"release": len(calls) - 1, "core-release": len(calls)}
    cats.append({"cfg": "fp-fast-probe", "prog": "midigenesis_ws", "call": 1})
    return planted_run(work, name, "E01", calls, {"have": list(have), "catalogs": cats, "labels": labels, "context": {
        "seeds": [11]}, "units": [{"unit": "main-01", "kind": "r6_song", "seeds": [cell]}]})


def e01_p(c, dev_bin, work):
    code, e = analyze_run(dev_bin, e01_minimal(work, "ok"), "E01", E01_OVR)
    r = (e or {}).get("result") or {}
    res = r.get("result") or {}
    c.expect(code == 0 and res.get("outcome") == "support" and res["primary"]["estimate"] == 1.0 and
             set(r["written"]) == {"hashes-release.tsv", "hashes-core-release.tsv", "hashes-fp-fast-probe.tsv",
                                   "mismatches.json"}, f"P E01: planted identical run -> support {str(e)[:600]}")
    other = json.loads(real("snapshot"))
    other["result"]["output"]["sha256"] = "0" * 64
    code, e = analyze_run(dev_bin, e01_minimal(work, "core_differs", core=json.dumps(other).encode()), "E01", E01_OVR)
    res = (((e or {}).get("result") or {}).get("result")) or {}
    mm = res.get("secondary", {}).get("mismatches", [])
    c.expect(code == 0 and res.get("outcome") == "contrary" and len(mm) == 1 and mm[0]["arms"] == ["release", "core-release"]
             and mm[0]["engine"] == "Gravel Lanes" and res["reason"].startswith("1 mismatch(es): main-01/s11 core-release"),
             f"P E01: planted core-release difference -> contrary with the diff's first difference {str(res)[:600]}")
    code, e = analyze_run(dev_bin, e01_minimal(work, "crash", core=b"", core_code=3), "E01", E01_OVR)
    r = (e or {}).get("result") or {}
    cov = [x for x in (r.get("result") or {}).get("coverage", []) if x.get("arm") == "core-release"]
    c.expect(code == 0 and [x["reason"] for x in r.get("exclusions", [])] == ["crash exit 3"] and
             [x["status"] for x in cov] == ["excluded:exit 3"], f"P E01: crashed core-release snapshot -> excluded "
                                                                f"{str(e)[:700]}")
    d = e01_minimal(work, "nocore", have=("release",))
    code, e = analyze_run(dev_bin, d, "E01", E01_OVR)
    res = (((e or {}).get("result") or {}).get("result")) or {}
    c.expect(code == 0 and res == {"outcome": "not_estimable", "reason": "no binaries for configuration(s) core-release",
                                   "coverage": [{"arm": "core-release", "status": "no_binaries"}],
                                   "overrides": E01_OVR}, f"P E01: no core-release binaries -> not_estimable {res}")
    code, e = analyze_run(dev_bin, e01_minimal(work, "nokey", snap=drop_key(real("snapshot"), "result", "output")), "E01",
                          E01_OVR)
    c.expect(code == 5 and "result.output" in e["error"]["message"], f"P E01: missing output.sha256 -> exit 5 {e}")
    common_p(c, dev_bin, "E01", work / "common", e01_minimal, E01_OVR, call=7)


def e01_equivalence(c, dev_bin, oracle_text, work):
    songs = {"main-01": (EP.REPO / "tests/fixtures/mgl/genres/rock.mgl").read_text(encoding="utf-8"),
             "main-02": synthetic_plan(7)}
    old = bound(c, oracle_text, [
        ('ENGINE_DIRS = ("tests/fixtures/mgl/corpus/songs", "tests/fixtures/mgl/corpus/exercises", '
         '"tests/fixtures/mgl/genres")', 'ENGINE_DIRS = ("tests/fixtures/mgl/genres",)'),
        ('SONG_IDS = [f"main-{n:02d}" for n in range(1, 25)]', f"SONG_IDS = {list(songs)}"), ("N_SEEDS = 3", "N_SEEDS = 1")],
        "E01")
    ovr = {"ENGINE_DIRS": ["tests/fixtures/mgl/genres"], "SONG_IDS": list(songs), "N_SEEDS": 1}
    extra = {"tests/fixtures/mgl/genres/pop.mgl": None, "scripts/experiments/smf.py": None}
    runs = run_sides(c, dev_bin, "E01", songs, old, ovr, work, extra)
    compare(c, dev_bin, "E01", runs, work, ["mismatches.json", "hashes-release.tsv", "hashes-core-release.tsv",
                                            "hashes-fp-fast-probe.tsv"], (["smf", "diff"],))
    c.expect(runs["new"].get("primary", {}).get("n_units") == 3, f"E01: 3 units compared {runs['new'].get('primary')}")


# ------------------------------------------------------------------------------------------------------------- E07
def e07_census(c, dev_bin, oracle):
    code, e = tool(dev_bin, "entry", "describe", "--entry", "E07")
    k = {n: v["value"] for n, v in e["result"]["constants"].items()}
    for name in ("ENGINE_DIRS", "SONGS", "SONG_IDS", "SEED", "COMMANDS", "X8", "DEVIATIONS", "RT_C19_2_REASON"):
        c.expect(k[name] == json.loads(json.dumps(getattr(oracle, name))), f"describe E07: {name} equals the old constant")
    c.expect(e["result"]["deviations"] == oracle.DEVIATIONS, "describe E07: deviations equal the old text and order")
    over = {n for n, v in e["result"]["constants"].items() if v["overridable"]}
    c.expect(over == {"ENGINE_DIRS", "SONG_IDS"}, f"describe E07: overridable {over}")


E07_OVR = {"ENGINE_DIRS": [], "SONG_IDS": ["main-01"]}


def e07_minimal(work, name, diff=None, export_code=0, export_data=None, release=True, diff_code=0):
    calls = [(["--help"], 0, real("help")), (["export"], export_code, real("export_mid") if export_data is None else export_data),
             (["snapshot"], 0, real("snapshot")), (["smf", "diff"], diff_code, diff or real("smf_diff_notes"))]
    unit = {"unit": "main-01", "kind": "r6_song", "seed": 20261203, "label": None, "a_file": True, "b_file": True,
            "calls": {"export": 2, "reimport": 3, "diff": 4}}
    return planted_run(work, name, "E07", calls, {"release": release, "catalog_call": 1, "units": [unit],
                                                  "recorded": {"status": "not_estimable", "missing_sources": ["x"],
                                                               "reason": "planted"}, "recorded_units": []})


def e07_p(c, dev_bin, work):
    code, e = analyze_run(dev_bin, e07_minimal(work, "ok"), "E07", E07_OVR)
    r = (e or {}).get("result") or {}
    res = r.get("result") or {}
    c.expect(code == 0 and res.get("outcome") == "support" and res["primary"]["estimate"] == 1.0 and
             set(r["written"]) == {"units.json", "roundtrip-paths.json"}, f"P E07: planted run -> support {str(e)[:600]}")
    lost = json.loads(real("smf_diff_notes"))
    lost["result"].update(lost=1, exact=lost["result"]["exact"] - 1, diffs=[{"kind": "notes", "track": "Lead", "count": 1}],
                          unreported=[{"kind": "notes", "track": "Lead", "count": 1}])
    code, e = analyze_run(dev_bin, e07_minimal(work, "lost", diff=json.dumps(lost).encode()), "E07", E07_OVR)
    res = (((e or {}).get("result") or {}).get("result")) or {}
    c.expect(code == 0 and res.get("outcome") == "contrary" and res["reason"] == "1 unreported difference(s): main-01 "
             "notes:Lead (1)", f"P E07: a lost note not covered -> contrary {str(res)[:500]}")
    lost["result"].update(reported=lost["result"]["unreported"], unreported=[])
    code, e = analyze_run(dev_bin, e07_minimal(work, "covered", diff=json.dumps(lost).encode()), "E07", E07_OVR)
    res = (((e or {}).get("result") or {}).get("result")) or {}
    c.expect(code == 0 and res.get("outcome") == "support" and res["secondary"]["drop_report"]["reported"] == 1,
             f"P E07: a covered lost note -> reported, support {str(res)[:400]}")
    code, e = analyze_run(dev_bin, e07_minimal(work, "crash", export_code=3, export_data=b""), "E07", E07_OVR)
    r = (e or {}).get("result") or {}
    c.expect(code == 0 and r["result"]["outcome"] == "not_estimable" and r["result"]["coverage"][0]["status"] ==
             "excluded:exit 3" and r["exclusions"] == [{"unit": "r6_song|main-01|20261203|export", "reason": "crash exit 3"}],
             f"P E07: crashed export -> excluded {str(e)[:500]}")
    code, e = analyze_run(dev_bin, e07_minimal(work, "nokey", diff=drop_key(real("smf_diff_notes"), "result", "f1")), "E07",
                          E07_OVR)
    c.expect(code == 5 and "result.f1" in e["error"]["message"], f"P E07: missing f1 -> exit 5 {e}")
    d = planted_run(work, "nocmd", "E07", [(["--help"], 0, env({"commands": [{"id": "export", "summary": "x"}]}))],
                    {"release": True, "catalog_call": 1, "units": [], "recorded": None, "recorded_units": []})
    code, e = analyze_run(dev_bin, d, "E07", E07_OVR)
    res = (((e or {}).get("result") or {}).get("result")) or {}
    c.expect(code == 0 and res.get("reason") == "midigenesis_ws (release) has no studio snapshot", f"P E07: catalog gap {res}")
    common_p(c, dev_bin, "E07", work / "common", e07_minimal, E07_OVR)


def e07_equivalence(c, dev_bin, oracle_text, work):
    songs = {"main-01": (EP.REPO / "tests/fixtures/mgl/genres/rock.mgl").read_text(encoding="utf-8"),
             "main-02": synthetic_plan(7)}
    old = bound(c, oracle_text, [
        ('ENGINE_DIRS = ("tests/fixtures/mgl/corpus/songs", "tests/fixtures/mgl/corpus/exercises", '
         '"tests/fixtures/mgl/genres")', 'ENGINE_DIRS = ("tests/fixtures/mgl/genres",)'),
        ('SONG_IDS = [f"main-{n:02d}" for n in range(1, 25)]', f"SONG_IDS = {list(songs)}")], "E07")
    ovr = {"ENGINE_DIRS": ["tests/fixtures/mgl/genres"], "SONG_IDS": list(songs)}
    extra = {"tests/fixtures/mgl/genres/pop.mgl": None, "scripts/experiments/corpus_sources.json": None,
             "scripts/experiments/corpus.py": None, "scripts/experiments/smf.py": None}
    runs = run_sides(c, dev_bin, "E07", songs, old, ovr, work, extra)
    compare(c, dev_bin, "E07", runs, work, ["units.json", "roundtrip-paths.json"], (["smf", "diff"],))
    c.expect(runs["new"].get("primary", {}).get("n_units") == 3, f"E07: 3 units {runs['new'].get('primary')}")


# ------------------------------------------------------------------------------------------------------------- E44
E44_FAMILIES = ("declared", "primary", "alternate", "contrast")
E44_OVR = {"SEEDS": [20261203], "RESAMPLES": 20, "NULL_SHUFFLES": 5}


def e44_census(c, dev_bin, oracle):
    code, e = tool(dev_bin, "entry", "describe", "--entry", "E44")
    k = {n: v["value"] for n, v in e["result"]["constants"].items()}
    for name in ("SONGS", "SEEDS", "FAMILIES", "FAMILY_COUNTS", "COLLAPSED", "KEPT", "DEDUP_LABEL", "SEED", "RESAMPLES",
                 "NULL_SHUFFLES", "PLAN_SEED", "CONTROL", "TIMEOUT", "DEVIATIONS"):
        c.expect(k[name] == json.loads(json.dumps(getattr(oracle, name))), f"describe E44: {name} equals the old constant")
    c.expect(e["result"]["deviations"] == oracle.DEVIATIONS, "describe E44: deviations equal the old text and order")
    over = {n for n, v in e["result"]["constants"].items() if v["overridable"]}
    c.expect(over == {"SEEDS", "RESAMPLES", "NULL_SHUFFLES"}, f"describe E44: overridable {over}")


def vm(family, tag, drop=None):
    """A real `validity matrix` envelope (the C19 capture of the family, or the plain capture) with values, piece and
    note hashes varied per tag, so a planted run has metrics that vary (D: development song 01_ignition)."""
    doc = json.loads(real(f"validity_matrix_{family}" if family else "validity_matrix"))
    rng = random.Random(f"{family}|{tag}")
    p = doc["result"]["pieces"][0]
    p["values"] = [None if v is None else round(rng.random(), 6) for v in p["values"]]
    p["piece_sha256"] = RX.sha256(f"piece|{family}|{tag}".encode())
    if family:
        doc["result"]["engine_family"]["notes_sha256"] = RX.sha256(f"notes|{family}|{tag}".encode())
        if drop:
            del doc["result"]["engine_family"][drop]
    return json.dumps(doc).encode("utf-8")


def e44_minimal(work, name, songs=3, help_data=None, crash=None, drop=None, plans=0):
    calls = [(["--help"], 0, help_data or real("help"))]
    reals = []
    for n in range(1, songs + 1):
        unit = f"main-{n:02d}"
        for f in E44_FAMILIES:
            if crash == (unit, f):
                calls.append((["validity", "matrix"], 3, b""))
            else:
                calls.append((["validity", "matrix"], 0, vm(f, unit, drop if (unit, f) == ("main-02", "alternate") else None)))
            reals.append({"unit": unit, "seed": 20261203, "family": f, "call": len(calls)})
    rec = {"status": "not_estimable", "missing_sources": ["ev/x"], "reason": "planted"}
    if plans:
        rec = {"plans": []}
        for i in range(plans):
            calls.append((["validity", "matrix"], 0, vm(None, f"plan{i}")))
            rec["plans"].append({"id": f"p{i}", "arm": "local-llm-tools", "provider": "local", "label": None,
                                 "call": len(calls)})
    return planted_run(work, name, "E44", calls, {"release": True, "catalog_call": 1,
                                                 "songs": [f"main-{n:02d}" for n in range(1, songs + 1)],
                                                 "reals": reals, "recorded": rec})


def e44_gate(dev_bin, d):
    (d / "ovr.json").write_text(json.dumps(E44_OVR), encoding="utf-8")
    return tool(dev_bin, "entry", "step", "--entry", "E44", "--step", "gate", "--run", d, "--run-id", "r1",
                "--test-overrides", d / "ovr.json")


def e44_p(c, dev_bin, oracle, work):
    d = e44_minimal(work, "ok", plans=2)
    code, g = e44_gate(dev_bin, d)
    c.expect(code == 0 and g["result"]["continue"] is True, f"P E44: gate goes on for 3 songs {g}")
    code, e = analyze_run(dev_bin, d, "E44", E44_OVR)
    r = (e or {}).get("result") or {}
    res = r.get("result") or {}
    pr, sec = res.get("primary", {}), res.get("secondary", {})
    reg = json.loads(real("validity_matrix_declared"))["result"]["manifest"]["metric_registry_size"]
    c.expect(code == 0 and res.get("outcome") == "support" and pr["n_realisations"] == 12 and pr["n_songs"] == 3 and
             pr["n_registry"] == reg and sec["control"]["holds"] and abs(sec["fast_minus_toolkit"]) <= 1e-9 and
             set(r["written"]) == {"realisations.json", "matrix.json"} and r["cluster_bootstraps"] == [3, 3],
             f"P E44: planted run -> support, control holds, fast ratio equals the toolkit {str(e)[:900]}")
    c.expect(sec.get("recorded_plans", {}).get("status") == "observed" and sec["recorded_plans"]["n_plans"] == 2,
             f"P E44: two recorded plans -> the stratum is observed {str(sec.get('recorded_plans'))[:300]}")
    fam = sec.get("families", {})
    c.expect(fam.get("observed_rows") == 12 and fam["expected_rows"] == 12 and fam["census"]["distinct"] == 12 and
             fam["per_family"]["contrast"]["fallback"] == 3 * json.loads(real("validity_matrix_contrast"))["result"][
                 "engine_family"]["fallback"], f"P E44: family report and C19 census {str(fam)[:500]}")
    code, e = analyze_run(dev_bin, e44_minimal(work, "crash", crash=("main-02", "primary")), "E44", E44_OVR)
    r = (e or {}).get("result") or {}
    cov = {x["arm"]: x["status"] for x in (r.get("result") or {}).get("coverage", [])}
    c.expect(code == 0 and r["exclusions"] == [{"unit": "main-02|20261203|primary", "reason": "crash exit 3"}] and
             cov.get("main-02|20261203|primary") == "excluded" and r["result"]["primary"]["n_realisations"] == 11,
             f"P E44: crash -> excluded, counted, never resent {str(e)[:600]}")
    d = e44_minimal(work, "one_song", songs=1)
    code, g = e44_gate(dev_bin, d)
    c.expect(code == 0 and g["result"]["continue"] is False, f"P E44: gate stops for 1 song {g}")
    code, e = analyze_run(dev_bin, d, "E44", E44_OVR)
    r = (e or {}).get("result") or {}
    c.expect(code == 0 and r["result"]["outcome"] == "not_estimable" and
             r["result"]["reason"].startswith("1 song(s) and ") and set(r["written"]) == {"realisations.json"},
             f"P E44: fewer than 2 songs -> not_estimable, realisations.json only {str(e)[:500]}")
    nohelp = env({"commands": [{"id": "export", "summary": "x"}]})
    code, e = analyze_run(dev_bin, e44_minimal(work, "nocmd", help_data=nohelp), "E44", E44_OVR)
    res = (((e or {}).get("result") or {}).get("result")) or {}
    c.expect(code == 0 and res == {"outcome": "not_estimable", "reason": "midigenesis_ws (release) has no studio validity "
                                   "matrix", "coverage": [{"arm": "catalog", "status": "missing validity matrix"}],
                                   "overrides": E44_OVR}, f"P E44: catalog gap {res}")
    for key in ("notes_sha256", "own_engine", "fallbacks"):  # chore C29: required, a runner failure when missing
        code, e = analyze_run(dev_bin, e44_minimal(work, f"no_{key}", drop=key), "E44", E44_OVR)
        c.expect(code == 5 and key in e["error"]["message"], f"P E44: missing {key} -> exit 5 naming it {e}")
    common_p(c, dev_bin, "E44", work / "common", e44_minimal, E44_OVR, call=2)


def e44_equivalence(c, dev_bin, oracle_text, work):
    songs = {f"main-{n:02d}": (EP.REPO / "tests/fixtures/album" / f"{s}.mgl").read_text(encoding="utf-8")
             for n, s in enumerate(("01_ignition", "02_long_watch", "03_squall_line"), 1)}
    old = bound(c, oracle_text, [
        ("SEEDS = (20261203, 20261204, 20261205, 20261206, 20261207)", "SEEDS = (20261203, 20261204)"),
        ("RESAMPLES = stats.BOOTSTRAP_RESAMPLES", "RESAMPLES = 20"), ("NULL_SHUFFLES = 1000", "NULL_SHUFFLES = 5")], "E44")
    ovr = {"SEEDS": [20261203, 20261204], "RESAMPLES": 20, "NULL_SHUFFLES": 5}
    extra = {"scripts/experiments/corpus.py": None, "scripts/experiments/corpus_sources.json": None}
    runs = run_sides(c, dev_bin, "E44", songs, old, ovr, work, extra)
    compare(c, dev_bin, "E44", runs, work, ["realisations.json", "matrix.json"], (), songs=False)
    pr = runs["new"].get("primary", {})
    c.expect(pr.get("n_realisations") == 24 and pr.get("n_songs") == 3, f"E44: 3 songs x 2 seeds x 4 families {pr}")


# ------------------------------------------------------------------------------- E07 reader and raise parity (FR-020)
def studio_ws(dev_bin, *args):
    env = dict(os.environ, QT_QPA_PLATFORM="offscreen")
    r = subprocess.run([str(Path(dev_bin) / "midigenesis_ws.exe"), "studio", *map(str, args), "--json"],
                       capture_output=True, timeout=300, env=env)
    return r.returncode, (json.loads(r.stdout) if r.stdout.strip() else None)


def tracks_of(data):
    """(offset, length) of every MTrk chunk of an SMF."""
    out, i = [], 8 + int.from_bytes(data[4:8], "big")
    while i + 8 <= len(data):
        size = int.from_bytes(data[i + 4:i + 8], "big")
        out.append((i, size))
        i += 8 + size
    return out


def insert_events(data, track, raw):
    off, size = tracks_of(data)[track]
    return data[:off + 4] + (size + len(raw)).to_bytes(4, "big") + raw + data[off + 8:]


MALFORMED = {  # planted malformed re-imports (T030)
    "truncated track": lambda b: b[:-7],
    "wrong chunk length": lambda b: b[:tracks_of(b)[0][0] + 4] + (tracks_of(b)[0][1] + 16).to_bytes(4, "big") +
                                    b[tracks_of(b)[0][0] + 8:],
    "bad running status": lambda b: insert_events(b, -1, b"\x00\x40\x40"),
    "unmatched note-off": lambda b: insert_events(b, -1, b"\x00\x80\x3c\x40"),
}
COPIED = ("notes_a", "notes_b", "exact", "lost", "added", "diffs", "f1", "tempo_identical", "metre_identical",
          "reported", "unreported", "drop_items")


def roundtrip_files(dev_bin, work, name, text):
    d = work / name
    (d / "pkg").mkdir(parents=True)
    (d / "plan.mgl").write_text(text, encoding="utf-8")
    studio_ws(dev_bin, "export", "--input", d / "plan.mgl", "--seed", 20261203, "--format", "package", "--out", d / "pkg")
    a, report = d / "pkg" / "song" / "full_composition.mid", d / "pkg" / "song" / "export_report.json"
    studio_ws(dev_bin, "snapshot", "--input", a, "--out", d / "reimport.mid", "--overwrite")
    return a, d / "reimport.mid", report


def parity_row(dev_bin, oracle, case, a, b, report):
    items = json.loads(report.read_text(encoding="utf-8")).get("items", []) if report.is_file() else []
    try:
        old, old_err = oracle.compare(a.read_bytes(), b.read_bytes(), items), None
    except Exception as e:  # the old record: the analysis raised (runner not_run)
        old, old_err = None, type(e).__name__
    code, e = studio_ws(dev_bin, "smf", "diff", "--a", a, "--b", b, "--what", "notes",
                        *(["--drop-report", report] if report.is_file() else []))
    new = (e or {}).get("result") if code == 0 else None
    line = (f"| {case} | {'yes' if old is not None else 'no (' + old_err + ')'} | "
            f"{old['lost'] if old is not None else '-'} | {code} | {new['lost'] if new is not None else '-'} |")
    return old, new, line


def e07_reader_parity(c, dev_bin, work):
    oracle = load_oracle(Path(os.environ["MG_R7_ORACLE"]) / "scripts/experiments/e07/analysis.py")
    doc = (EP.REPO / "docs/lab/engineering/rounds/round7/equivalence/e07.md").read_text(encoding="utf-8")
    lines = []
    for name, text in (("rock", (EP.REPO / "tests/fixtures/mgl/genres/rock.mgl").read_text(encoding="utf-8")),
                       ("synthetic-7", synthetic_plan(7))):
        a, b, report = roundtrip_files(dev_bin, work, name, text)
        old, new, line = parity_row(dev_bin, oracle, f"{name} (studio export)", a, b, report)
        c.expect(old is not None and new is not None and all(old[k] == new[k] for k in COPIED),
                 f"T030 {name}: old smf.py compare and `studio smf diff --what notes` give the same fields")
        lines.append(line)
        for case, plant in MALFORMED.items():
            bad = b.parent / f"{case.replace(' ', '_')}.mid"
            bad.write_bytes(plant(b.read_bytes()))
            old, new, line = parity_row(dev_bin, oracle, f"{name}: {case}", a, bad, report)
            same = (old is None) == (new is None) and (old is None or old["lost"] == new["lost"])
            c.expect(same or line in doc, f"T030 {name}: {case}: equal counts, or the difference is listed in "
                                          f"equivalence/e07.md: {line}")
            lines.append(line)
    print("T030 reader parity table:\n" + "\n".join(lines))
    c.expect(all(ln in doc for ln in lines), "T030: equivalence/e07.md holds the reader parity table as measured")
    # T031 raise parity: a malformed drop report (old json.loads raised) and a failing `smf diff` (old smf.read raised)
    a, b, report = roundtrip_files(dev_bin, work, "badreport", synthetic_plan(11))
    report.write_text("{not json", encoding="utf-8")
    try:
        oracle.compare(a.read_bytes(), b.read_bytes(), json.loads(report.read_text(encoding="utf-8")).get("items", []))
        old_raised = None
    except ValueError as e:
        old_raised = type(e).__name__
    code, _ = studio_ws(dev_bin, "smf", "diff", "--a", a, "--b", b, "--what", "notes", "--drop-report", report)
    c.expect(old_raised == "JSONDecodeError" and code != 0, f"T031 E07: malformed drop report: old raised "
                                                            f"{old_raised}, new smf diff exit {code}")
    err = json.dumps({"ok": False, "error": {"code": "studio.io.smf", "message": "planted"}}).encode()
    d = e07_minimal(work / "t031", "diff_fails", diff=err, diff_code=4)
    code, e = analyze_run(dev_bin, d, "E07", E07_OVR)
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.smf_diff", f"T031 E07: a failing smf diff -> exit 5 "
                                                                               f"(old: the analysis raised) {e}")
    d = e01_minimal(work / "t031", "e01_diff_fails", core=json.dumps(dict(json.loads(real("snapshot")), result=dict(
        json.loads(real("snapshot"))["result"], output={"sha256": "0" * 64}))).encode(), diff_code=4, diff_data=err)
    code, e = analyze_run(dev_bin, d, "E01", E01_OVR)
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.smf_diff", f"T031 E01: a failing smf diff -> exit 5 "
                                                                               f"(old: smf.first_difference raised) {e}")
    try:
        sys.path.insert(0, str(EP.REPO / "scripts/experiments"))
        import smf as old_smf
        old_smf.first_difference(a.read_bytes(), MALFORMED["wrong chunk length"](b.read_bytes()))
        first_raised = None
    except Exception as e:
        first_raised = type(e).__name__
    print(f"T031 E01: old smf.first_difference on a wrong chunk length: {first_raised or 'no raise'}")


def main(argv=None) -> int:
    import argparse
    ap = argparse.ArgumentParser()
    ap.add_argument("--entry", required=True)
    a, rest = ap.parse_known_args(argv)
    b = EP.args(rest)
    eid, nn = a.entry.upper(), a.entry[1:].zfill(2)
    c = EP.Checks(f"r7_equiv_e{nn}")
    rel = f"scripts/experiments/e{nn}/analysis.py"
    oracle_text = (Path(os.environ["MG_R7_ORACLE"]) / rel).read_text(encoding="utf-8")
    oracle = load_oracle(Path(os.environ["MG_R7_ORACLE"]) / rel)
    step_list = (EP.REPO / rel).read_text(encoding="utf-8")
    c.expect(source_problems(step_list, eid) == [], f"source: step list checks {source_problems(step_list, eid)}")
    c.expect(source_problems(step_list + f"\ndef {BANNED[eid][0]}(x):\n    return 0\n", eid) == [f"def {BANNED[eid][0]}"],
             "source: a planted analysis function is found")
    manifest = json.loads((REAL / "manifest.json").read_text(encoding="utf-8"))
    c.expect(all(RX.sha256((REAL / n).read_bytes()) == h for n, h in manifest["files"].items()), "real: capture manifest")
    for name, paths in KEYS.items():
        doc = json.loads(real(name))
        for path in paths:
            v = doc
            for k in path:
                v = v[k] if isinstance(v, (dict, list)) and (isinstance(k, int) and len(v) > k or k in v) else KeyError
            c.expect(v is not KeyError, f"condition 9: {'.'.join(map(str, path))} in the real {name} capture")
    if not b.dev_bin:
        print("no binaries: source and capture checks only")
        return c.done()
    with tempfile.TemporaryDirectory(prefix=f"r7-e{nn}-") as tmp:
        work = Path(tmp)
        if eid == "E03":
            e03_census(c, b.dev_bin, oracle)
            e03_p(c, b.dev_bin, work / "p")
            e03_equivalence(c, b.dev_bin, oracle_text, work / "s")
        elif eid == "E64":
            e64_census(c, b.dev_bin, oracle)
            e64_p(c, b.dev_bin, oracle, work / "p")
            e64_equivalence(c, b.dev_bin, oracle_text, work / "s")
        elif eid == "E01":
            e01_census(c, b.dev_bin, oracle)
            e01_p(c, b.dev_bin, work / "p")
            e01_equivalence(c, b.dev_bin, oracle_text, work / "s")
        elif eid == "E07":
            e07_census(c, b.dev_bin, oracle)
            e07_p(c, b.dev_bin, work / "p")
            e07_equivalence(c, b.dev_bin, oracle_text, work / "s")
            e07_reader_parity(c, b.dev_bin, work / "r")
        else:
            e44_census(c, b.dev_bin, oracle)
            e44_p(c, b.dev_bin, oracle, work / "p")
            e44_equivalence(c, b.dev_bin, oracle_text, work / "s")
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
