"""research.r7_equiv_e13 (MG-947): the E13 step list plus `mg_evidence entry analyze --entry E13` against the old
analysis (the oracle export of scripts/experiments at the pre-migration revision, MG_R7_ORACLE).

S/P: on the synthetic recorded corpus of the old tests (e13_fixture: MG-286 cell/wire, MG-375 wire-tree and MG-642 stage
shapes, never the recorded evidence) the oracle analysis and the step list run on two runner contexts whose simulated
studio answers `studio corpus census|read` from the R6-220 loader on the planted root and `studio audit export` with a
planted reply: the documented census, no call results, absent sources, paper figures that differ or match, an audit
export that crashes, times out or reports no calls. Same result, run files, exclusions and checks; the call log differs
by exactly the two declared corpus calls. Pinned behaviour (census parity): parity holds per source and the pooled cap
share is 3 of 7. A record dropped from the read reply is named (contrary), the MG-909 refusals of the audit call, a
refused census call, a read reply without records, describe census, the source check, the runner's not_run record and a
real dry run on the planted corpus. Never the recorded evidence, never registered mode, never the holdout.
--plant-difference: the failing-verdict guard (WILL_FAIL).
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
import e13_fixture as F  # noqa: E402

E13 = "scripts/experiments/e13/analysis.py"
BANNED = ("classify", "parity", "cost_table", "paper_comparison", "share", "call_class")
CALLS = [{"provider": "claude", "model": "m", "class": "call", "stop_reason": "end_turn", "millis": 10 + i,
          "usd": 0.01, "tokens": {"reported": True}} for i in range(5)] + [
    {"provider": "local", "model": "q", "class": "call", "stop_reason": "", "millis": None, "usd": 0,
     "tokens": {"reported": False}}]


def js(x):
    return json.loads(json.dumps(x, default=list))


def studio(corpus, audit):
    """The simulated studio: the loader's census and records of the planted root, a planted audit-export reply."""
    def respond(config, program, args, **_):
        if args[:2] == ["corpus", "census"]:
            return 0, {"ok": True, "result": js(corpus.load(Path(args[3])).census())}
        if args[:2] == ["corpus", "read"]:
            recs = js(list(corpus.load(Path(args[3])).iter_records()))
            return 0, {"ok": True, "result": {"schema": "midigenesis.r6.corpus_records.v1", "count": len(recs),
                                              "records": recs}}
        return audit
    return respond


def declared(old_listing):
    rows = [{"program": "midigenesis_studio_core", "config": "release",
             "argv": ["midigenesis_studio_core", "studio", "corpus", cmd, "--root", "."]} for cmd in ("census", "read")]
    return rows + old_listing


def plant_root(root, files):
    for rel, text in files.items():
        p = root / rel
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(text, encoding="utf-8")


def run_pair(work, name, oracle, new, corpus, dev_bin, files, audit, figures):
    ctxs, results = [], []
    for side in ("old", "new"):
        root = (work / name / side).resolve()
        plant_root(root, files)
        ctx = M.Ctx(root, "E13", studio(corpus, audit), dev_bin)
        mod = oracle if side == "old" else new
        mod.FIGURES = figures
        results.append(mod.analyze(ctx))
        ctxs.append(ctx)
    return ctxs, results


def s_cases(c, oracle, new, corpus, dev_bin, work, plant):
    ok = (0, {"ok": True, "result": {"calls": CALLS}})
    sources = {"scripts/experiments/corpus_sources.json": F.corpus_files()["scripts/experiments/corpus_sources.json"]}
    cases = (("design", F.corpus_files(), ok, None), ("no_results", F.corpus_files(False), ok, None),
             ("absent", sources, ok, None), ("absent_crash", sources, (3221225477, None), None),
             ("figures_differ", F.corpus_files(), ok, {"claude": {"cap_hits": 1, "refusals": 1}}),
             ("figures_match", F.corpus_files(), ok, {"claude": {"cap_hits": 2, "refusals": 1}}),
             ("audit_crash", F.corpus_files(), (3221225477, None), None),
             ("audit_timeout", F.corpus_files(), (None, None), None),
             ("audit_no_calls", F.corpus_files(), (0, {"ok": True, "result": {}}), None))
    run = None
    for i, (name, files, audit, figures) in enumerate(cases):
        (co, cn), (ro, rn) = run_pair(work, name, oracle, new, corpus, dev_bin, files, audit, figures)
        extra = None if name.startswith("absent") else declared
        diffs = M.compare_runs(co, cn, ro, rn, extra_calls=extra, plant=plant and i == 0)
        c.expect(not diffs, f"E13 S {name}: old and new equal (outcome {ro.get('outcome')}): {diffs[:3]}")
        if name == "design":
            run = cn.out_dir
            pr, par = rn.get("primary") or {}, rn.get("census_parity") or {}
            c.expect(rn.get("outcome") == "support" and par.get("ok") is True and pr.get("cap_stops") == F.CALL_CAP and
                     pr.get("n_calls_with_result") == F.CALL_WITH_RESULT,
                     f"E13 pinned: census parity holds, cap share {pr.get('cap_stops')}/{pr.get('n_calls_with_result')}")
    return run


def p_cases(c, dev_bin, run, work):
    audit = lambda d: next(x for x in M.listing(d) if x["argv"][2] == "audit")  # noqa: E731
    census = lambda d: next(x for x in M.listing(d) if x["argv"][3:4] == ["census"])  # noqa: E731
    read = lambda d: next(x for x in M.listing(d) if x["argv"][3:4] == ["read"])  # noqa: E731
    M.refusals(c, "E13", dev_bin, run, work, audit, "audit_export")

    def drop_record(d):
        def change(env):
            recs = env["result"]["records"]
            cap = next(i for i, x in enumerate(recs) if x["kind"] == "call" and x["stop_reasons"] == ["max_tokens"])
            return dict(env, result=dict(env["result"], records=recs[:cap] + recs[cap + 1:]))
        M.rewrite_call(d, read(d), change)
    code, e = M.analyze_dir(dev_bin, "E13", M.copy_run(run, work, "dropped", drop_record))
    r = ((e or {}).get("result") or {}).get("result") or {}
    diffs = (r.get("census_parity") or {}).get("differences")
    c.expect(code == 0 and r.get("outcome") == "contrary" and diffs and len(diffs) == 1 and diffs[0]["kind"] == "call"
             and diffs[0]["census"] - diffs[0]["table"] == 1, f"E13 P: a dropped record is named, contrary: {diffs}")

    code, e = M.analyze_dir(dev_bin, "E13", M.copy_run(run, work, "census_refused",
                                                        lambda d: (d / census(d)["path"]).write_bytes(b"{}")))
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.corpus", f"E13 P: a refused census call: {e}")
    code, e = M.analyze_dir(dev_bin, "E13", M.copy_run(run, work, "no_records", lambda d: M.rewrite_call(
        d, read(d), lambda env: dict(env, result={k: v for k, v in env["result"].items() if k != "records"}))))
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.missing_key",
             f"E13 P: a read reply without records -> exit 5 missing_key: {e}")


def describe_cases(c, oracle, corpus, dev_bin, work):
    k, over, devs = M.describe(dev_bin, "E13")
    for name in ("AUDIT_FIXTURE", "TOO_FEW"):
        c.expect(k[name] == getattr(oracle, name), f"E13 describe: {name} equals the old constant")
    for name in ("AUDIT_FIELDS", "MALFORMED_REASONS", "MALFORMED_STATUS"):
        c.expect(k[name] == list(getattr(oracle, name)), f"E13 describe: {name} equals the old constant")
    c.expect(k["CAP_STOPS"] == list(corpus.CAP_STOPS), "E13 describe: CAP_STOPS equals the loader's")
    c.expect(over == set() and devs == [], f"E13 describe: no overridable constant ({over}), deviations {devs}")
    Path(work).mkdir(parents=True, exist_ok=True)
    (Path(work) / "bad.json").write_text(json.dumps({"TOO_FEW": 1}), encoding="utf-8")
    code, e = M.tool(dev_bin, "entry", "describe", "--entry", "E13", "--test-overrides", Path(work) / "bad.json")
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.override_fixed", "E13: fixed TOO_FEW refused")


def real(c, oracle_text, dev_bin, work):
    base = dict(F.corpus_files(), **{F.AUDIT: (EP.REPO / F.AUDIT).read_text(encoding="utf-8")})
    old = dict(base, **{E13: oracle_text})
    M.real_compare(c, "E13", dev_bin, work, old, base, declared_calls=declared)
    M.not_run_case(c, "E13", dev_bin, old, base)


def main(argv=None) -> int:
    plant = "--plant-difference" in (argv or sys.argv)
    a = EP.args(argv)
    tag = "r7_equiv_e13" + ("_failing_verdict" if plant else "")
    c = EP.Checks(tag)
    oracle_path = M.ORACLE / E13
    M.source_check(c, "E13", EP.REPO / E13, BANNED)
    if not (a.dev_bin and (Path(a.dev_bin) / ("mg_evidence.exe" if os.name == "nt" else "mg_evidence")).is_file()):
        print("no binaries: source check only")
        return c.done()
    sys.path.insert(0, str(oracle_path.parent.parent))
    import corpus  # noqa: E402  (the oracle's R6-220 loader: the simulated studio's census and records)
    new = M.load(EP.REPO / E13, "e13_step_list")
    with tempfile.TemporaryDirectory(prefix="r7-e13-") as tmp:
        work = Path(tmp)
        oracle = M.load(oracle_path, "e13_oracle")
        run = s_cases(c, oracle, new, corpus, a.dev_bin, work / "s", plant)
        if plant:
            return M.finish(c, tag, plant)
        describe_cases(c, oracle, corpus, a.dev_bin, work / "d")
        p_cases(c, a.dev_bin, run, work / "p")
        if (Path(a.dev_bin) / ("midigenesis_studio_core.exe" if os.name == "nt" else "midigenesis_studio_core")).is_file():
            real(c, oracle_path.read_text(encoding="utf-8"), a.dev_bin, work / "r")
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
