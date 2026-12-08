"""research.r7_equiv_e01 (MG-939, Round 7 M3): the E01 step list plus `mg_evidence entry analyze --entry E01`
against the old analysis (oracle export, MG_R7_ORACLE): describe census, planted P cases, T031 raise parity, then old
and new side compared (tests/r6/runner/entry_m3.py). Never registered, never the holdout.
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
from entry_m3 import *  # noqa: E402,F401,F403  (shared M3 harness helpers)

BANNED = ("compare", "sha", "rate", "write_table", "build_label", "catalog_missing", "pair_rate", "units")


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


def e01_raise_parity(c, dev_bin, work):
    """T031 E01: a failing `smf diff` -> exit 5 (old: smf.first_difference raised); the old raise on a malformed SMF."""
    a, b, _ = roundtrip_files(dev_bin, work, "e01_rt", synthetic_plan(11))
    err = json.dumps({"ok": False, "error": {"code": "studio.io.smf", "message": "planted"}}).encode()
    d = e01_minimal(work, "e01_diff_fails", core=json.dumps(dict(json.loads(real("snapshot")), result=dict(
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


def body(c, dev_bin, oracle, oracle_text, work):
    e01_census(c, dev_bin, oracle)
    e01_p(c, dev_bin, work / "p")
    e01_raise_parity(c, dev_bin, work / "t031")
    e01_equivalence(c, dev_bin, oracle_text, work / "s")


if __name__ == "__main__":
    sys.exit(run("E01", BANNED, body))
