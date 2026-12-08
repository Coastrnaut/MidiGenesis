"""research.r7_equiv_e60 (MG-947): the E60 step list plus `mg_evidence entry analyze --entry E60` against the old
analysis (the oracle export of scripts/experiments at the pre-migration revision, MG_R7_ORACLE).

S/P: every simulated-host case of the old test (research.r6_e60: design holds, a stale edit that commits, a refused
control, a crashed edit, a failed import, a workspace with one editable note) runs the oracle analysis and the step list
on two runner contexts with the old test's simulated host (entry_sim recording; the import is the runner's setup
attempt): same result, run files, exclusions, checks and call log. Pinned behaviour (stale-base refusal): the
stale_disjoint refusal rate and the refusal codes. A differing case set, the MG-909 refusals, a changed kept snapshot,
a missing optional key, describe census, overrides, the source check, the runner's not_run record and a bounded real
dry run (one workspace, one case per class, a development song under the main-01 name). Never the registered songs,
never registered mode, never the holdout. --plant-difference: the failing-verdict guard (WILL_FAIL).
"""
import os
import json
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "runner"))
sys.path.insert(0, str(HERE))
import entry_m7 as M  # noqa: E402
import entry_plant as EP  # noqa: E402
import test_e60 as OLD  # noqa: E402  (the old test's simulated host)

E60 = "scripts/experiments/e60/analysis.py"
SONG = (EP.REPO / "tests" / "fixtures" / "mgl" / "genres").glob("*.mgl")
SONG = sorted(SONG)[0]
IDS, PER = ["main-01", "main-04"], 2
BANNED = ("editable", "crashed", "rate", "make_cases", "run_case_rows", "classify")


def plant_root(root, oracle, ids, per):
    for s in ids:
        p = root / "tests/fixtures/r6/main/songs" / f"{s}.mgl"
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text("MGL 1\n", encoding="utf-8")
    cases = root / "scripts/experiments/e60/cases.json"
    cases.parent.mkdir(parents=True, exist_ok=True)
    cases.write_text(json.dumps(oracle.make_cases(ids, per), indent=1, sort_keys=True) + "\n", encoding="utf-8")
    return cases


def run_pair(work, name, oracle, new, dev_bin, kw, cases_text=None):
    ctxs, results = [], []
    for side in ("old", "new"):
        root = work / name / side
        cases = plant_root(root, oracle, IDS, PER)
        if cases_text is not None:
            cases.write_text(cases_text, encoding="utf-8")
        sim = OLD.Sim(Path(tempfile.mkdtemp(dir=work)), **kw)
        ctx = M.Ctx(root, "E60", sim.studio, dev_bin, importer=sim.workspace_import,
                    overrides={"SONG_IDS": IDS, "PER_CLASS": PER} if side == "new" else None)
        if side == "old":
            oracle.SONG_IDS = IDS
            oracle.make_cases.__defaults__ = (IDS, PER)
            oracle.CASES = cases
        results.append((oracle if side == "old" else new).analyze(ctx))
        ctxs.append(ctx)
    return ctxs, results


def s_cases(c, oracle, new, dev_bin, work, plant):
    crash = next(x["case"] for x in oracle.make_cases(IDS, PER)["cases"] if x["class"] == "stale_disjoint")
    support = None
    for i, (name, kw) in enumerate((("design", {}), ("stale_commits", {"stale_commits": True}),
                                    ("refuse_control", {"refuse_control": 1}), ("crash", {"crash": crash}),
                                    ("import_fails", {"import_fails": "main-04"}), ("one_note", {"one_note": "main-01"}))):
        (co, cn), (ro, rn) = run_pair(work, name, oracle, new, dev_bin, kw)
        diffs = M.compare_runs(co, cn, ro, rn, plant=plant and i == 0)
        c.expect(not diffs, f"E60 S {name}: old and new equal (outcome {ro.get('outcome')}): {diffs[:3]}")
        if name == "design":
            support = cn.out_dir
            sec = rn.get("secondary") or {}
            c.expect(rn.get("outcome") == "support" and rn["primary"]["estimate"] == 1.0 and
                     sec["refusal_codes"]["stale_disjoint"] == {"ws.service.stale": 4},
                     f"E60 pinned: stale-base refusal 1.0 with ws.service.stale: {rn.get('outcome')}")
    (co, cn), (ro, rn) = run_pair(work, "differs", oracle, new, dev_bin, {}, cases_text='{"cases": []}\n')
    c.expect(not M.compare_runs(co, cn, ro, rn) and rn.get("outcome") == "not_estimable" and not cn.listing(),
             f"E60 S: a differing case set gives the same not_estimable record and no call: {rn}")
    return support


def p_cases(c, dev_bin, run, work):
    ov = {"SONG_IDS": IDS, "PER_CLASS": PER}
    info = lambda d: next(x for x in M.listing(d) if x["argv"][2] == "info")  # noqa: E731
    M.refusals(c, "E60", dev_bin, run, work, info, "main-01#01", ov)

    def change_snapshot(d):
        p = sorted((d / "inputs").glob("*.song.json"))[0]
        p.write_bytes(p.read_bytes() + b" ")
    code, e = M.analyze_dir(dev_bin, "E60", M.copy_run(run, work, "kept", change_snapshot), ov)
    r = (e or {}).get("result") or {}
    c.expect(code == 0 and "kept_file.hash_mismatch" in [t["reason"] for t in r.get("technical_failures", [])] and
             r["result"]["outcome"] == "not_estimable", f"E60 P: a changed kept snapshot is a technical failure: {code}")

    def drop_head(d):
        M.rewrite_call(d, info(d), lambda env: {k: v for k, v in env.items() if k != "result"})
    code, e = M.analyze_dir(dev_bin, "E60", M.copy_run(run, work, "no_head", drop_head), ov)
    cov = ((((e or {}).get("result") or {}).get("result") or {}).get("coverage")) or []
    c.expect(code == 0 and cov and cov[0]["status"] == "not_observed: no head or fewer than two editable notes",
             f"E60 P: an info reply without result.head keeps the old default (case not observed): {cov[:1]}")


def describe_cases(c, oracle, dev_bin, work):
    k, over, devs = M.describe(dev_bin, "E60")
    for name in ("SONGS", "SONG_IDS", "PER_CLASS", "SEED"):
        c.expect(k[name] == getattr(oracle, name), f"E60 describe: {name} equals the old constant")
    c.expect(k["CLASSES"] == list(oracle.CLASSES) and devs == oracle.DEVIATIONS == k["DEVIATIONS"],
             "E60 describe: CLASSES and DEVIATIONS equal the old ones")
    c.expect(over == {"SONG_IDS", "PER_CLASS"}, f"E60 describe: overridable {over}")
    M.overrides_refused(c, "E60", dev_bin, work, "SEED", {"PER_CLASS": 1})


def real(c, oracle_text, dev_bin, work, oracle):
    text = oracle_text
    for a, b in OLD.BOUNDS:
        c.expect(text.count(a) == 1, f"E60 real: the oracle has the line to bound: {a}")
        text = text.replace(a, b)
    base = {"scripts/experiments/e60/cases.json": json.dumps(oracle.make_cases(["main-01"], 1), indent=1,
                                                             sort_keys=True) + "\n",
            "tests/fixtures/r6/main/songs/main-01.mgl": SONG.read_text(encoding="utf-8")}
    new = dict(base, **{"scripts/experiments/e60/test-overrides.json": json.dumps({"SONG_IDS": ["main-01"],
                                                                                   "PER_CLASS": 1})})
    M.real_compare(c, "E60", dev_bin, work, dict(base, **{E60: text}), new)
    M.not_run_case(c, "E60", dev_bin, dict(base, **{E60: text}), new)


def main(argv=None) -> int:
    plant = "--plant-difference" in (argv or sys.argv)
    a = EP.args(argv)
    tag = "r7_equiv_e60" + ("_failing_verdict" if plant else "")
    c = EP.Checks(tag)
    oracle_path = M.ORACLE / E60
    oracle_text = oracle_path.read_text(encoding="utf-8")
    M.source_check(c, "E60", EP.REPO / E60, BANNED)
    if not (a.dev_bin and (Path(a.dev_bin) / ("mg_evidence.exe" if os.name == "nt" else "mg_evidence")).is_file()):
        print("no binaries: source check only")
        return c.done()
    new = M.load(EP.REPO / E60, "e60_step_list")
    with tempfile.TemporaryDirectory(prefix="r7-e60-") as tmp:
        work = Path(tmp)
        oracle = M.load(oracle_path, "e60_oracle")
        run = s_cases(c, oracle, new, a.dev_bin, work / "s", plant)
        if plant:
            return M.finish(c, tag, plant)
        describe_cases(c, M.load(oracle_path, "e60_oracle_d"), a.dev_bin, work / "d")
        p_cases(c, a.dev_bin, run, work / "p")
        if (Path(a.dev_bin) / ("midigenesis_ws.exe" if os.name == "nt" else "midigenesis_ws")).is_file():
            real(c, oracle_text, a.dev_bin, work / "r", M.load(oracle_path, "e60_oracle_r"))
    return c.done()


if __name__ == "__main__":
    if "--plant-difference" in sys.argv:
        try:
            code = main()
        except Exception as e:  # noqa: BLE001  (a crash is not the planted verdict: exit 0 fails the WILL_FAIL test)
            print(f"guard crashed: {type(e).__name__}: {e}")
            code = 0
        sys.exit(code)
    sys.exit(main())
