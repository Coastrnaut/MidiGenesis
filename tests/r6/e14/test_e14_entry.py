"""research.r7_equiv_e14 (MG-947): the E14 step list plus `mg_evidence entry analyze --entry E14` against the old
analysis (the oracle export of scripts/experiments at the pre-migration revision, MG_R7_ORACLE).

S/P: every simulated-studio case of the old test (research.r6_e14: the documented grid, a failed form check, a planted
label, resend and state violation, a resend in a timeout cell, a nondeterministic repeat, a missing terminal state, a
crashed request, a provider command without a retry policy) plus a catalog without a provider command and a provider
command with `--out` (the run manifest in the kept file, the failed envelope carrying only error.code) run the oracle
analysis and the step list on two runner contexts with the old test's simulated studio: same result, run files,
exclusions, checks and call log. Pinned behaviour (documented terminal states): estimate 1.0 over 21 cells with 0
silent switches and 0 automatic resends. The MG-909 refusals, a changed kept run manifest, a steps.json without its
cell list, describe census, overrides, the source check, the runner's not_run record and a bounded real dry run (one
repeat). Never registered mode, never the holdout. --plant-difference: the failing-verdict guard (WILL_FAIL).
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
import test_e14 as OLD  # noqa: E402  (the old test's simulated studio)

E14 = "scripts/experiments/e14/analysis.py"
SONG = sorted((EP.REPO / "tests" / "fixtures" / "mgl" / "genres").glob("*.mgl"))[0]
BANNED = ("discover", "observe", "judge", "classify", "cell_args", "mock_script")
OUT_CMD = dict(OLD.PROVIDER_CMD, params_schema={"properties": {"provider": {}, "retry_policy": {}, "out": {}}})
NOPOL = dict(OLD.PROVIDER_CMD, params_schema={"properties": {"provider": {}}},
             examples=[{"args": ["studio", "song", "create", "--provider", "mock:x", "--json"]}])


def with_out(studio):
    """The real run-manifest shape: with --out the manifest goes to the file and a failed envelope has only error.code."""
    def respond(config, program, args, **_):
        code, env = studio(config, program, args)
        if "--out" in args and env and "result" in env:
            at = len(args) - 1 - args[::-1].index("--out")  # the run-manifest --out comes after the song's --out
            Path(args[at + 1]).write_text(json.dumps(env["result"], sort_keys=True), encoding="utf-8")
            if code != 0:
                env = {"ok": False, "error": {"code": env["result"].get("error_code")}}
        return code, env
    return respond


def run_pair(work, name, oracle, new, dev_bin, kw, out=False):
    ctxs, results = [], []
    for side in ("old", "new"):
        root = work / name / side
        song = root / "tests/fixtures/r6/main/songs/main-01.mgl"
        song.parent.mkdir(parents=True, exist_ok=True)
        song.write_text("MGL 1\n", encoding="utf-8")
        sim = OLD.Sim(oracle, Path(tempfile.mkdtemp(dir=work)), **kw)
        ctx = M.Ctx(root, "E14", with_out(sim.studio) if out else sim.studio, dev_bin)
        results.append((oracle if side == "old" else new).analyze(ctx))
        ctxs.append(ctx)
    return ctxs, results


CASES = (("design", {}, False), ("form", {"form": {"rate_limited|resilient": False}}, False),
         ("label", {"label": "timeout|none"}, False), ("resend", {"resend": True}, False),
         ("resend_timeout", {"resend": "timeout|none"}, False), ("state", {"state": "refusal|resilient"}, False),
         ("flaky", {"flaky": "server_error|rate_limit_only"}, False), ("drop_state", {"drop_key": "terminal_state"}, False),
         ("crash", {"crash": "truncated_stream|none"}, False), ("no_policy", {"commands": [NOPOL]}, False),
         ("no_command", {"commands": []}, False), ("out_manifest", {"commands": [OUT_CMD]}, True))


def s_cases(c, oracle, new, dev_bin, work, plant):
    kept = None
    for i, (name, kw, out) in enumerate(CASES):
        (co, cn), (ro, rn) = run_pair(work, name, oracle, new, dev_bin, kw, out)
        diffs = M.compare_runs(co, cn, ro, rn, plant=plant and i == 0)
        c.expect(not diffs, f"E14 S {name}: old and new equal (outcome {ro.get('outcome')}): {diffs[:3]}")
        if name == "design":
            pr, sec = rn.get("primary") or {}, rn.get("secondary") or {}
            c.expect(rn.get("outcome") == "support" and pr.get("estimate") == 1.0 and pr.get("n_cells") == 21 and
                     sec.get("silent_switches") == 0 and sec.get("automatic_resends") == 0,
                     f"E14 pinned: 21 documented cells, 0 switches, 0 resends: {rn.get('outcome')}")
        if name == "out_manifest":
            kept = cn.out_dir
            outs = [x for x in M.listing(kept) if x["argv"].count("--out") == 2]
            got = len(list((kept / "inputs").glob("*-run-*.json")))
            c.expect(outs and got == len(outs), f"E14 S: every --out run manifest kept in inputs/: {got} of {len(outs)}")
    return kept


def p_cases(c, dev_bin, run, work):
    first = lambda d: next(x for x in M.listing(d) if "--provider" in x["argv"])  # noqa: E731
    M.refusals(c, "E14", dev_bin, run, work, first, "timeout|none#0")

    def change_manifest(d):
        p = d / "inputs" / "timeout-none-run-0.json"
        p.write_bytes(p.read_bytes() + b" ")
    code, e = M.analyze_dir(dev_bin, "E14", M.copy_run(run, work, "kept", change_manifest))
    r = (e or {}).get("result") or {}
    cov = {x["cell"]: x["status"] for x in (r.get("result") or {}).get("coverage", [])}
    c.expect(code == 0 and "kept_file.hash_mismatch" in [t["reason"] for t in r.get("technical_failures", [])] and
             cov.get("timeout|none") == "unobservable:provider_class",
             f"E14 P: a changed kept run manifest is a technical failure, read as absent: {code} {cov.get('timeout|none')}")

    def drop_cells(d):
        s = json.loads((d / "steps.json").read_text(encoding="utf-8"))
        s.pop("cells")
        (d / "steps.json").write_text(json.dumps(s), encoding="utf-8")
    code, e = M.analyze_dir(dev_bin, "E14", M.copy_run(run, work, "no_cells", drop_cells))
    c.expect(code == 5 and (e or {}).get("error", {}).get("code") == "entry.validation.missing_key",
             f"E14 P: steps.json without its cell list -> exit 5 missing_key: {code} {e}")


def describe_cases(c, oracle, dev_bin, work):
    k, over, devs = M.describe(dev_bin, "E14")
    c.expect(k["FAULTS"] == [[f, p] for f, p in oracle.FAULTS.items()], "E14 describe: FAULTS equals the old table")
    c.expect(k["POLICIES"] == list(oracle.POLICIES) and k["AUTO_RESENDABLE"] == list(oracle.AUTO_RESENDABLE),
             "E14 describe: POLICIES and AUTO_RESENDABLE equal the old ones")
    for name in ("REPEATS", "FAULT_OF_CODE", "SAME_COLUMNS"):
        c.expect(k[name] == getattr(oracle, name), f"E14 describe: {name} equals the old constant")
    c.expect(over == {"REPEATS"} and devs == [], f"E14 describe: overridable {over}, deviations {devs}")
    M.overrides_refused(c, "E14", dev_bin, work, "FAULTS", {"REPEATS": 1})


def real(c, oracle_text, dev_bin, work):
    bound = ("REPEATS = 10\n", "REPEATS = 1\n")
    c.expect(oracle_text.count(bound[0]) == 1, "E14 real: the oracle has the line to bound")
    base = {"tests/fixtures/r6/main/songs/main-01.mgl": SONG.read_text(encoding="utf-8")}
    old = dict(base, **{E14: oracle_text.replace(*bound)})
    new = dict(base, **{"scripts/experiments/e14/test-overrides.json": json.dumps({"REPEATS": 1})})
    M.real_compare(c, "E14", dev_bin, work, old, new)
    M.not_run_case(c, "E14", dev_bin, old, new)


def main(argv=None) -> int:
    plant = "--plant-difference" in (argv or sys.argv)
    a = EP.args(argv)
    tag = "r7_equiv_e14" + ("_failing_verdict" if plant else "")
    c = EP.Checks(tag)
    oracle_path = M.ORACLE / E14
    M.source_check(c, "E14", EP.REPO / E14, BANNED)
    if not (a.dev_bin and (Path(a.dev_bin) / ("mg_evidence.exe" if os.name == "nt" else "mg_evidence")).is_file()):
        print("no binaries: source check only")
        return c.done()
    new = M.load(EP.REPO / E14, "e14_step_list")
    with tempfile.TemporaryDirectory(prefix="r7-e14-") as tmp:
        work = Path(tmp)
        oracle = M.load(oracle_path, "e14_oracle")
        run = s_cases(c, oracle, new, a.dev_bin, work / "s", plant)
        if plant:
            return M.finish(c, tag, plant)
        describe_cases(c, oracle, a.dev_bin, work / "d")
        p_cases(c, a.dev_bin, run, work / "p")
        if (Path(a.dev_bin) / ("midigenesis_ws.exe" if os.name == "nt" else "midigenesis_ws")).is_file():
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
