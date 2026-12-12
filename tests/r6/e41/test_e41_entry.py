"""research.r7_equiv_e41 (MG-949): the E41 step list plus `mg_evidence entry analyze --entry E41` against the old
analysis (the oracle export of scripts/experiments at the pre-migration revision, MG_R7_ORACLE), through the shared M8
harness (tests/r6/runner/entry_m8.py).

P: every simulated-studio case of the old test (research.r6_e41: every declared pair held, a violation with its
counterexample, an unflagged canary, a skipped metric, an unchecked pair, a recorded engine fail, a missing command, a
crashed canary) plus four skipped metrics (the reason names the first three), a timed-out metric census, a missing
suite table and a metric id that is not a string (the old AttributeError: both sides fail the
run). The planted MG-715 verdict tables are read from the Sim's root by both sides. S: the bounded entry (SEED 11,
CASES 20) through the runner with the slot's binaries and the repository's verdict tables (offline, 0 USD; never
registered), compared with `mg_evidence equiv compare` and the call log. R: MG-909 refusals, a missing required key
(a catalog entry without `id`), override refusals, the result check, the describe census and the source check. Never
the holdout.
"""
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
sys.path.insert(0, str(Path(__file__).resolve().parent))
import entry_m8 as M8  # noqa: E402
import test_e41 as OLD  # noqa: E402  (the old test's simulated studio and verdict tables)

ENGINE_FAIL = {"engines": [{"component": "e2", "relation": "transpose_equivariant", "verdict": "fails", "cases": 2,
                            "applied": 2}], "analyzers": [], "export": []}
NO_EXPORT = {"engines": [{"component": "e1", "relation": "transpose_equivariant", "verdict": "holds", "cases": 2,
                          "applied": 2}], "analyzers": []}


class Sim(OLD.Sim):
    """The old simulated studio plus a timed-out census and a run with a numeric metric id."""

    def __init__(self, tmp, timeout_metric=False, no_release=False, int_metric=False, **kw):
        super().__init__(tmp, **kw)
        self.timeout_metric, self.int_metric = timeout_metric, int_metric
        if no_release:
            self.bin_dirs = {}

    def studio(self, config, program, args, request=None, timeout=300, env=None, cwd=None, label=None):
        if self.timeout_metric and "--cases" in args:
            self.calls.append(list(args))
            return None, None
        code, out = super().studio(config, program, args, request, timeout, env, cwd, label)
        if self.int_metric and "--cases" in args:
            out["result"]["runs"][0]["metric"] = 5
        return code, out


def scenarios(_old):
    def mk(**kw):
        return lambda d, mod: Sim(d, **kw)
    return [("clean", mk(), None),
            ("violation", mk(violate=("rhythm.c", "time_shift:bars")), None),
            ("canary-not-flagged", mk(canary_flagged=False), None),
            ("skipped-metric", mk(skipped=["melody.x"]), None),
            ("four-skipped-metrics", mk(skipped=["melody.x", "melody.y", "harmony.z", "rhythm.w"]), None),
            ("unchecked-pair", mk(unchecked=("melody.d", "transpose")), None),
            ("engine-fail", mk(suites=ENGINE_FAIL), None),
            ("missing-suite-table", mk(suites=NO_EXPORT), None),
            ("missing-command", mk(catalog=False), None),
            ("crashed-canary", mk(crash="canary"), None),
            ("timed-out-census", mk(timeout_metric=True), None),
            ("raise-metric-not-a-string", mk(int_metric=True), None)]


def missing_id(run_dir, lines):
    """The catalog reply with a command entry without `id`: required (src/cli/studio/studio_catalog.cpp:95)."""
    line = next(x for x in lines if x["argv"][2:] == ["--help"])
    env = json.loads((run_dir / line["path"]).read_bytes())
    env["result"]["commands"][0].pop("id")
    return line["path"], json.dumps(env).encode("utf-8"), "id"


E41 = M8.Entry("E41", OLD, scenarios, files=["pairs.json"], banned=("state", "census_call", "components", "tally"),
               frozen="TIMEOUT",
               bounds=([("CASES = 1000", "CASES = 20"), ("SEED = 20261203", "SEED = 11")], {"CASES": 20, "SEED": 11}),
               d_files=lambda: {rel: None for rel in OLD.load().SUITES.values()})

if __name__ == "__main__":
    sys.exit(M8.entry_main(E41, klass="S", missing_key=missing_id))
