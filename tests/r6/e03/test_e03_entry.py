"""research.r7_equiv_e03 (MG-938, Round 7 M3): the E03 step list plus `mg_evidence entry analyze --entry E03`
against the old analysis (oracle export, MG_R7_ORACLE): describe census, planted P cases, then old and new side on
development and synthetic plans compared (tests/r6/runner/entry_m3.py). Never registered, never the holdout.
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
from entry_m3 import *  # noqa: E402,F401,F403  (shared M3 harness helpers)

BANNED = ("edit_plan", "set_section_item", "first_item", "measure", "tension_index", "realise", "mde_at", "median_row", "run_grid", "unit_row", "decide", "discover")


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


def body(c, dev_bin, oracle, oracle_text, work):
    e03_census(c, dev_bin, oracle)
    e03_p(c, dev_bin, work / "p")
    e03_equivalence(c, dev_bin, oracle_text, work / "s")


if __name__ == "__main__":
    sys.exit(run("E03", BANNED, body))
