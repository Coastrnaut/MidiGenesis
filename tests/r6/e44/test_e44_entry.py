"""research.r7_equiv_e44 (MG-939, Round 7 M3): the E44 step list plus `mg_evidence entry step|analyze --entry E44`
against the old analysis (oracle export, MG_R7_ORACLE): describe census, planted P cases (gate, support, crash, catalog,
missing keys), then old and new side on three development songs compared (tests/r6/runner/entry_m3.py). The planted
fixture repository gets a copy of the source list; the recorded sources are never read. Never registered, never the
holdout.
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
from entry_m3 import *  # noqa: E402,F401,F403  (shared M3 harness helpers)

BANNED = ("realise", "table_of", "fast_ratio", "control_column", "block", "rand_index", "shuffle_null", "recorded_plans", "family_report", "dup_keys", "census", "dedup_sensitivity")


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


def body(c, dev_bin, oracle, oracle_text, work):
    e44_census(c, dev_bin, oracle)
    e44_p(c, dev_bin, oracle, work / "p")
    e44_equivalence(c, dev_bin, oracle_text, work / "s")


if __name__ == "__main__":
    sys.exit(run("E44", BANNED, body))
