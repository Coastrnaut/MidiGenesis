"""research.r7_equiv_e15 (MG-948): the E15 step list plus `mg_evidence entry analyze --entry E15` against the old
analysis (the oracle export of scripts/experiments at the pre-migration revision, MG_R7_ORACLE).

S/P: the old test's simulated studio (test_e15.Sim: planted catalog, endpoints, canaries and mock categories) answers
both sides through runner contexts whose polled calls carry the Sim's poll record as the runner's ctx.last_poll: the
design (support), an endpoint in a catalog unit, a bound-only socket in a flow unit, a canary in an undeclared mock
category, an endpoint without the flow command, echoed canaries (transcript content), no payload categories, an
unreadable endpoint table and a catalog without the flow command. Same result, run files, exclusions and checks, same
call log. The import diagnostic reads the slot's real binaries on both sides. New-only: the MG-909 refusals of the
first unit call, steps.json without units (exit 5), describe census and the fixed override refusal, the source check,
the runner's not_run record and a real dry run on one planted song and brief with the endpoint poller on (poll timing
fields excluded: samples, intervals, Bound sweeps, poller start, unsampled counts). Never the holdout, never registered
mode; mocks only.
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
import test_e15 as T  # noqa: E402  (the old test's simulated studio)

E15 = "scripts/experiments/e15/analysis.py"
BANNED = ("pe_imports", "import_diagnostic", "canary", "find", "discover", "fill", "canary_song", "brief_text")
VOLATILE = ("poll", "samples", "achieved_interval_ms", "bound_sweeps", "poller_start", "unsampled")


class PollCtx(M.Ctx):
    """A runner context on the Sim: a polled call leaves the Sim's poll record in ctx.last_poll, as the runner does."""

    def __init__(self, root, sim, dev_bin):
        super().__init__(root, "E15", self.respond, dev_bin)
        self.sim, self.polled = sim, False

    def respond(self, config, program, args):
        return self.sim.studio(config, program, args, poll=self.polled)

    def studio(self, config, program, args, poll=False, **kw):
        self.polled, self.last_poll = poll, None
        out = super().studio(config, program, args, **kw)
        self.last_poll = self.sim.last_poll if poll else None
        return out


def run_pair(work, name, oracle, new, dev_bin, kw):
    ctxs, results = [], []
    for side, mod in (("old", oracle), ("new", new)):
        root = (work / name / side).resolve()
        root.mkdir(parents=True)
        ctx = PollCtx(root, T.Sim(root, **kw), dev_bin)
        results.append(mod.analyze(ctx))
        ctxs.append(ctx)
    return ctxs, results


def s_cases(c, oracle, new, dev_bin, work, plant):
    cases = (("design", {}), ("endpoint", {"endpoint_unit": ("catalog:info", "Song 2")}),
             ("bound", {"bound_unit": ("flow", "number 2")}), ("leak", {"leak_unit": "number 1"}),
             ("no_flow_endpoint", {"flow": False, "endpoint_unit": ("catalog:info", "Song 1")}), ("echo", {"echo": True}),
             ("no_categories", {"no_categories": True}), ("poll_error", {"poll_error": True}), ("no_flow", {"flow": False}),
             ("no_mock", {"mock": False}))
    run = None
    for i, (name, kw) in enumerate(cases):
        (co, cn), (ro, rn) = run_pair(work, name, oracle, new, dev_bin, kw)
        diffs = M.compare_runs(co, cn, ro, rn, plant=plant and i == 0)
        c.expect(not diffs, f"E15 S {name}: old and new equal (outcome {ro.get('outcome')}): {diffs[:3]}")
        if name == "design":
            run = cn.out_dir
            pr = rn.get("primary") or {}
            c.expect(rn.get("outcome") == "support" and pr.get("units_observed") == 6 and pr.get("canary_egress") == 0,
                     f"E15 pinned: 2 songs x info + 2 flow + 2 mock observed, support: {pr}")
        if plant:
            break
    return run


def p_cases(c, dev_bin, run, work):
    unit_call = lambda d: next(x for x in M.listing(d) if x["argv"][2:3] != ["--help"])  # noqa: E731
    M.refusals(c, "E15", dev_bin, run, work, unit_call, "catalog:info|main-01")

    def no_units(d):
        s = json.loads((d / "steps.json").read_text(encoding="utf-8"))
        s.pop("units")
        (d / "steps.json").write_text(json.dumps(s), encoding="utf-8")
    code, e = M.analyze_dir(dev_bin, "E15", M.copy_run(run, work, "no_units", no_units))
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.missing_key", f"E15 P: steps without units: {e}")


def describe_cases(c, oracle, dev_bin, work):
    k, over, devs = M.describe(dev_bin, "E15")
    for name in ("FIXTURES", "FLOW_ID", "METHOD", "LIMIT", "DEVIATIONS", "DIAGNOSTIC"):
        c.expect(k[name] == getattr(oracle, name), f"E15 describe: {name} equals the old constant")
    for name in ("COUNTER_KEYS", "NETWORK_DLLS"):
        c.expect(k[name] == list(getattr(oracle, name)), f"E15 describe: {name} equals the old constant")
    c.expect(over == set() and devs == oracle.DEVIATIONS, f"E15 describe: no overridable constant ({over})")
    work.mkdir(parents=True, exist_ok=True)
    (work / "bad.json").write_text(json.dumps({"FLOW_ID": "x"}), encoding="utf-8")
    code, e = M.tool(dev_bin, "entry", "describe", "--entry", "E15", "--test-overrides", work / "bad.json")
    c.expect(code == 5 and e["error"]["code"] == "entry.validation.override_fixed", "E15: fixed FLOW_ID refused")


def real(c, oracle_text, dev_bin, work):
    """One planted song and brief (the first in name order), the endpoint poller on; poll timing fields excluded."""
    song = sorted((EP.REPO / "tests/fixtures/r6/main/songs").glob("*.mgl"))[0]
    brief = sorted((EP.REPO / "tests/fixtures/r6/main/briefs").glob("*.md"))[0]
    base = {"tests/fixtures/r6/main/songs/" + song.name: None, "tests/fixtures/r6/main/briefs/" + brief.name: None}
    old = dict(base, **{E15: oracle_text})
    M.real_compare(c, "E15", dev_bin, work, old, base, excludes=VOLATILE, timeout=T.RUN_TIMEOUT)
    M.not_run_case(c, "E15", dev_bin, old, base)


def main(argv=None) -> int:
    plant = "--plant-difference" in (argv or sys.argv)
    a = EP.args(argv)
    tag = "r7_equiv_e15" + ("_failing_verdict" if plant else "")
    c = EP.Checks(tag)
    M.source_check(c, "E15", EP.REPO / E15, BANNED)
    if not (a.dev_bin and (Path(a.dev_bin) / ("mg_evidence.exe" if os.name == "nt" else "mg_evidence")).is_file()):
        print("no binaries: source check only")
        return c.done()
    oracle, new = T.load(), M.load(EP.REPO / E15, "e15_step_list")
    with tempfile.TemporaryDirectory(prefix="r7-e15-") as tmp:
        work = Path(tmp)
        run = s_cases(c, oracle, new, a.dev_bin, work / "s", plant)
        if plant:
            return M.finish(c, tag, plant)
        describe_cases(c, oracle, a.dev_bin, work / "d")
        p_cases(c, a.dev_bin, run, work / "p")
        if T.has_ws(a.dev_bin):
            real(c, T.ANALYSIS.read_text(encoding="utf-8"), a.dev_bin, work / "r")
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
