"""research.r6_e26 (MG-825, R6-087): the E26 three-arm comparison, census and positive control, pre-built on planted
bundles (the run of record waits for MG-769 and every other registered entry).

Planted run folders (two entries with result, manifest and a .mid file, a summary and a run log) are bundled with
evidence.py `bundle` (MG-791) and judged in-process: three identical arms -> support with identity rate 1.0 (SC-001);
one changed content file in B -> contrary naming it with entry, stage and offset; a file only in A_repeat -> contrary;
environment-only differences -> support with the fields listed (SC-003); the control is the only difference of its pair
(SC-002), an impure or missed control -> not_estimable; a control file in an arm bundle -> not_estimable; a failed arm
-> not_estimable naming arm, step and exit code; differing not_run lists -> contrary. Then the registered entry runs
through the repository's runner on a planted root (dry run: arms not run, never of record). Offline only."""
import ast
import importlib.util
import json
import os
import shutil
import sys
import tempfile
import types
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
import entry_plant as EP  # noqa: E402
import evidence  # noqa: E402  (scripts/experiments, put on the path by entry_plant)

# MG-948 (B2): the pre-migration analysis from the oracle export (tests/evidence/entries/m7/CMakeLists.txt)
ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e26" / "analysis.py"


def load():
    spec = importlib.util.spec_from_file_location("e26_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    sys.path.insert(0, str(ANALYSIS.parent))
    spec.loader.exec_module(mod)
    return mod


def plant_run(folder, change=None, extra=None, host="h1", not_run=("E02",), start="2026-12-06T10:00:00Z"):
    """A small pipeline run folder; `change` alters E-02's .mid bytes, `extra` adds a content file."""
    folder.mkdir(parents=True)
    entries = []
    for eid, status in (("E01", "ran"), ("E02", "not_run" if "E02" in not_run else "ran")):
        d = folder / f"E-{eid[1:]}"
        d.mkdir()
        (d / "result.json").write_text(json.dumps({"entry": eid, "outcome": "support" if status == "ran" else "not_run",
                                                   "primary": {"estimate": 0.5}, "started_utc": start}), encoding="utf-8")
        (d / "manifest.json").write_text(json.dumps({"entry": eid, "started_utc": start, "ended_utc":
                                                     start.replace("10:00:00", "10:00:42"), "host": host}),
                                         encoding="utf-8")
        (d / "song.mid").write_bytes(b"MThd" + (change if (change and eid == "E02") else b"\x00\x00\x00\x06"))
        entries.append({"id": eid, "status": status})
    (folder / "summary.json").write_text(json.dumps({"outcome": "complete", "entries": entries}), encoding="utf-8")
    (folder / "run.log").write_text(f"run on {host} at {start}\n", encoding="utf-8")
    if extra:
        (folder / extra).write_text("extra\n", encoding="utf-8")
    evidence.bundle(folder)
    return {"bundle": folder / "bundle.zip", "run": folder, "steps": [], "failed_step": None,
            "main_checkout_unchanged": True}


def main(argv=None) -> int:
    opts = EP.args(argv)
    c = EP.Checks("r6_e26")
    mod = load()
    with tempfile.TemporaryDirectory() as td:
        t = Path(td)

        def arms(**kw):
            base = t / f"case-{len(list(t.iterdir()))}"
            return {"A": plant_run(base / "A"), "A_repeat": plant_run(base / "A_repeat", **kw.get("A_repeat", {})),
                    "B": plant_run(base / "B", **kw.get("B", {}))}, base

        a, base = arms(B={"host": "h2", "start": "2026-12-06T11:00:00Z"})
        control = mod.control_check(a["A"]["run"], base / "control")
        c.expect(control["detected"] and control["differences"] == [mod.CONTROL],
                 f"US2/AC1 the planted token is the only difference of the control pair: {control}")
        c.expect(not mod.release_problems(a["A"]["bundle"]), "US2/AC3 no control file in an arm bundle")
        res = mod.judge(a, control, base / "out")
        census = json.loads((base / "out" / "census.json").read_text(encoding="utf-8"))
        c.expect(res["outcome"] == "support" and res["primary"]["estimate"] == 1.0
                 and len(set(res["primary"]["content_roots"].values())) == 1,
                 f"US1/AC1 three identical arms -> support, rate 1.0, one content root: {res.get('reason')}")
        env = res["secondary"]["environment_fields"]["A-B"]
        c.expect(env and any(e["path"].endswith("run.log") for e in env),
                 f"US1/AC3 environment differences listed by field, outcome unchanged (SC-003): {env}")
        c.expect(census["stage_seconds"]["A"].get("E-01") == 42.0, f"wall time per stage: {census['stage_seconds']}")
        c.expect(set(census["pairs"]) == {"A-B", "A-A_repeat"} and census["pairs"]["A-B"]["content_files"] >= 7,
                 "census.json: both pairs with every content file counted")
        c.expect("p_raw" not in json.dumps(res) and res["family"] is None and res["moves"] == [],
                 "FR-010 no p-value, no family, moves nothing")

        a, base = arms(B={"change": b"\x00\x00\x00\x07"})
        res = mod.judge(a, control, base / "out")
        m = [x for x in json.loads((base / "out" / "census.json").read_text(encoding="utf-8"))["pairs"]["A-B"]["mismatches"]]
        c.expect(res["outcome"] == "contrary" and len(m) == 1 and m[0]["path"] == "E-02/song.mid"
                 and m[0]["entry"] == "E-02" and m[0]["stage"] == "song.mid" and m[0]["offset"] == 7
                 and res["primary"]["estimate"] < 1.0,
                 f"US1/AC2 one changed content file -> contrary naming it with entry, stage, offset (SC-001): {m}")
        lin = a["A"]["bundle"].parent / "lineage"
        lin.mkdir()
        (lin / "table-T1.json").write_text(json.dumps({"entity": {"e1": {"path": "E-02/song.mid"}},
                                                       "activity": {"render:T1": {}}}), encoding="utf-8")
        mod.judge(a, control, base / "out-lin")
        m = json.loads((base / "out-lin" / "census.json").read_text(encoding="utf-8"))["pairs"]["A-B"]["mismatches"]
        c.expect(m[0]["lineage"] == [{"record": "table-T1.json", "activities": ["render:T1"]}] and
                 json.loads((base / "out" / "census.json").read_text(encoding="utf-8"))["pairs"]["A-B"]["mismatches"][0]
                 ["lineage"] == "absent", f"FR-004 the writer is named from the lineage records when present: {m}")
        a, base = arms(A_repeat={"extra": "stray.txt"})
        res = mod.judge(a, control, base / "out")
        c.expect(res["outcome"] == "contrary" and "A-A_repeat stray.txt" in res["reason"],
                 f"a file in A_repeat only -> contrary (same-build repeat counts): {res.get('reason')}")
        a, base = arms(B={"not_run": ()})
        res = mod.judge(a, control, base / "out")
        c.expect(res["outcome"] == "contrary" and res["secondary"]["not_run_counts"] == {"A": 1, "A_repeat": 1, "B": 0},
                 f"US3/AC2 differing not_run lists listed and contrary: {res.get('secondary', {}).get('not_run_counts')}")

        a, base = arms()
        impure = dict(control, differences=[mod.CONTROL, "E-01/result.json"], detected=False)
        res = mod.judge(a, impure, base / "out")
        c.expect(res["outcome"] == "not_estimable" and "E-01/result.json" in res["reason"],
                 f"US2/AC2 an impure control -> not_estimable naming the extra file: {res.get('reason')}")
        res = mod.judge(a, {"detected": False, "differences": [], "token_path": mod.CONTROL}, base / "out")
        c.expect(res["outcome"] == "not_estimable" and res["reason"] == "positive control not detected",
                 f"US2/AC2 a missed control -> not_estimable: {res.get('reason')}")
        mod.plant_control(a["B"]["run"], "deadbeef")
        evidence.bundle(a["B"]["run"])
        res = mod.judge(a, control, base / "out2")
        c.expect(res["outcome"] == "not_estimable" and "control file" in res["reason"],
                 f"a control file in an arm bundle is refused: {res.get('reason')}")

        a, base = arms()
        a["B"] = {"name": "B", "bundle": None, "steps": [{"name": "build", "exit_code": 1}],
                  "failed_step": {"name": "build", "exit_code": 1}}
        res = mod.judge(a, control, base / "out")
        c.expect(res["outcome"] == "not_estimable" and "arm B step build exit 1" in res["reason"]
                 and res["coverage"][2]["status"] == "failed",
                 f"US3/AC1 a failed arm -> not_estimable naming arm, step and exit code: {res.get('reason')}")
        a, base = arms()
        a["B"]["main_checkout_unchanged"] = False
        res = mod.judge(a, control, base / "out")
        c.expect(res["outcome"] == "not_estimable" and "main checkout" in res["reason"],
                 f"FR-009 a clean-room arm that changed the main checkout -> not_estimable: {res.get('reason')}")
        a, base = arms()
        (a["B"]["bundle"]).write_bytes(a["B"]["bundle"].read_bytes()[:-40] + b"\x00" * 40)
        try:
            res = mod.judge(a, control, base / "out")
            ok = res["outcome"] == "not_estimable"
        except evidence.Fail:
            ok = True  # an unreadable bundle stops the comparison (the runner records the analysis error)
        c.expect(ok, "a damaged bundle never gives support")

    names = set()
    for n in ast.walk(ast.parse(ANALYSIS.read_text(encoding="utf-8"))):
        if isinstance(n, ast.Import):
            names |= {x.name.split(".")[0] for x in n.names}
        elif isinstance(n, ast.ImportFrom):
            names.add((n.module or "").split(".")[0])
    c.expect(not names & {"socket", "urllib", "http", "requests", "asyncio", "ssl"},
             f"FR-009 no network module imported: {sorted(names)}")

    # The registered entry through the repository's runner on a planted root: dry run, no evidence build.
    with EP.EntryRoot("E26", {}) as p:
        r, res = p.run(dev_bin=opts.dev_bin)  # MG-948: the step list runs `mg_evidence entry analyze` (release folder)
        c.expect(r.returncode == 0 and res is not None and res.get("outcome") == "not_estimable"
                 and res.get("reason", "").startswith("arms not run"),
                 f"runner dry run: arms not run: {res and res.get('reason')} {r.stdout[-300:]} {r.stderr[-600:]}")
        dev = (p.out / "deviations.md").read_text(encoding="utf-8") if (p.out / "deviations.md").is_file() else ""
        c.expect(all(f"E26 D{k}" in dev for k in range(1, 5)), "deviations D1-D4 written to deviations.md")
        c.expect(not any(x.get("kind") == "call" for x in p.attempts()), "no studio call in the dry run")
        print(f"dry run (not of record): outcome {res and res.get('outcome')}: {res and res.get('reason')}")
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
