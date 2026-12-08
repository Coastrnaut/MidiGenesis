"""research.r7_equiv_e64 (MG-938, Round 7 M3): the E64 step list plus `mg_evidence entry step|analyze --entry E64`
against the old analysis (oracle export, MG_R7_ORACLE): describe census, planted P cases (perturbations and writer
steps), then old and new side compared (tests/r6/runner/entry_m3.py). Never registered, never the holdout.
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
from entry_m3 import *  # noqa: E402,F401,F403  (shared M3 harness helpers)

BANNED = ("discover", "card_inputs", "analyze_file", "moved", "rebuild", "perturb", "change", "song_cells", "graded")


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


def body(c, dev_bin, oracle, oracle_text, work):
    e64_census(c, dev_bin, oracle)
    e64_p(c, dev_bin, oracle, work / "p")
    e64_equivalence(c, dev_bin, oracle_text, work / "s")


if __name__ == "__main__":
    sys.exit(run("E64", BANNED, body))
