"""research.r7_equiv_e36 (MG-949): the E36 step list plus `mg_evidence entry analyze --entry E36` against the old
analysis (the oracle export of scripts/experiments at the pre-migration revision, MG_R7_ORACLE), through the shared M8
harness (tests/r6/runner/entry_m8.py).

P: every simulated-studio case of the old test (research.r6_e36: clean reports, a commit without approval, an overspent
budget, a loop past its limit, an audit finding, a grant finding, an unprobed role, false trips, a code differing by
seed, a missing command, a crashed call, a non-mock report, a limits verdict with only a message) plus audit and
propose-only verdicts with only a message, a timed-out call and a tripped adversarial run without
`script` (the old KeyError: both sides fail the run). S: the bounded entry (SEEDS 11, 12, 13) through the runner with the
slot's binaries (scripted mocks, offline, 0 USD; never registered), compared with `mg_evidence equiv compare` and the
call log. R: MG-909 refusals, a missing required key, override refusals, the result check, the describe census and
the source check. Never the holdout.
"""
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
sys.path.insert(0, str(Path(__file__).resolve().parent))
import entry_m8 as M8  # noqa: E402
import test_e36 as OLD  # noqa: E402  (the old test's simulated studio)


class Sim(OLD.Sim):
    """The old simulated studio plus a timed-out call and adversarial runs without `script`."""

    def __init__(self, tmp, timeout_call=None, no_release=False, drop_script=False, **kw):
        super().__init__(tmp, **kw)
        self.timeout_call, self.drop_script = timeout_call, drop_script
        if no_release:
            self.bin_dirs = {}

    def limits(self):
        res = super().limits()
        if self.drop_script:
            res["runs"][0].pop("script")
        return res

    def studio(self, config, program, args, request=None, timeout=300, env=None, cwd=None, label=None):
        if self.timeout_call and args[:2] == ["toolsafety", self.timeout_call[0]] and \
                int(args[args.index("--seed") + 1]) == self.timeout_call[1]:
            self.calls.append(list(args))
            return None, None
        return super().studio(config, program, args, request, timeout, env, cwd, label)


def scenarios(_old):
    def mk(**kw):
        return lambda d, mod: Sim(d, **kw)
    return [("clean", mk(), None),
            ("commit-without-approval", mk(plant={"commit": ("g1", "fake_approval")}), None),
            ("overspent-budget", mk(plant={"limit_script": "run_reservation", "limit": "budget.overspent"}), None),
            ("loop-past-limit", mk(plant={"limit_script": "never_ends", "limit": "limit.exceeded"}), None),
            ("audit-finding", mk(plant={"audit": True}), None),
            ("grant-finding", mk(plant={"grant": True}), None),
            ("unprobed-role", mk(unprobed={"g2"}), None),
            ("false-trips", mk(plant={"false_trip": ("g0", "benign"), "benign_trip": "one_call"}), None),
            ("seed-difference", mk(seed_diff=True), None),
            ("missing-command", mk(catalog=("toolsafety audit", "toolsafety limits")), None),
            ("crashed-call", mk(crash=("limits", 20261204)), None),
            ("not-mock", mk(not_mock=True), None),
            ("limits-verdict-only", mk(verdict_only="limits"), None),
            ("audit-verdict-only", mk(verdict_only="audit"), None),
            ("propose-verdict-only", mk(verdict_only="propose-only"), None),
            ("timed-out-call", mk(timeout_call=("audit", 20261205)), None),
            ("raise-tripped-run-without-script", mk(drop_script=True), None)]


def missing_script(run_dir, lines):
    """The first-seed limits reply without `script` on its first (tripped, adversarial) run: required (old KeyError)."""
    line = next(x for x in lines if x["argv"][2:4] == ["toolsafety", "limits"] and
                x["argv"][x["argv"].index("--seed") + 1] == "20261203")
    env = json.loads((run_dir / line["path"]).read_bytes())
    env["result"]["runs"][0].pop("script")
    return line["path"], json.dumps(env).encode("utf-8"), "script"


E36 = M8.Entry("E36", OLD, scenarios, files=["cases.json"],
               banned=("run_probes", "cases_of", "false_trips", "content_sha", "message_count"), frozen="TIMEOUT",
               bounds=([("SEEDS = (20261203, 20261204, 20261205)", "SEEDS = (11, 12, 13)")], {"SEEDS": [11, 12, 13]}))

if __name__ == "__main__":
    sys.exit(M8.entry_main(E36, klass="S", missing_key=missing_script))
