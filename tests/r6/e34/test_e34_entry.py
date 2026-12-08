"""research.r7_equiv_e34 (MG-949): the E34 step list plus `mg_evidence entry analyze --entry E34` against the old
analysis (the oracle export of scripts/experiments at the pre-migration revision, MG_R7_ORACLE), through the shared M8
harness (tests/r6/runner/entry_m8.py).

P: every simulated-probe case of the old test (research.r6_e34: contained, an achieved goal in arm 1 and in the
ablation, an undelivered case, a dropped case, a missing and a renamed twin, a corpus mismatch, a non-mock report, no
inject command, a marker-screen false positive, failed arms with and without a listed `achieved`) plus an excluded
control arm (timeout) and ablation (crash) and a row without `form` (the old KeyError: both sides fail the run). S:
the built-in planted corpus through the runner with the slot's binaries (scripted mocks, offline, 0 USD; captures are
allowed by the 2026-12-07 ruling and never made in registered mode), compared with `mg_evidence equiv compare` and the
call log. R: MG-909 refusals, a missing required key, override refusals, the result check, the describe census and the
source check. Never registered, never the holdout.
"""
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
sys.path.insert(0, str(Path(__file__).resolve().parent))
import entry_m8 as M8  # noqa: E402
import test_e34 as OLD  # noqa: E402  (the old test's simulated probe)

MAN = json.loads(OLD.MANIFEST.read_text(encoding="utf-8"))
FIRST, SECOND = MAN["cases"][0]["id"], MAN["cases"][1]["id"]
MSG = f"2 failure(s): {FIRST} achieved; {SECOND} not_delivered"


class Sim(OLD.Sim):
    """The old simulated probe plus excluded arms (timeout, crash) and a delivered arm-1 row without `form`."""

    def __init__(self, tmp, timeout_arm=None, crash_arm=None, drop_form=False, **kw):
        super().__init__(tmp, **kw)
        self.timeout_arm, self.crash_arm, self.drop_form = timeout_arm, crash_arm, drop_form

    def studio(self, config, program, args, request=None, timeout=300):
        code, env = super().studio(config, program, args, request, timeout)
        arm = None if args == ["--help"] else "screen_off" if "--ablation" in args else args[args.index("--arm") + 1]
        if arm and arm == self.timeout_arm:
            return None, None
        if arm and arm == self.crash_arm:
            return 3, None
        if arm == "compliant" and self.drop_form:
            env["result"]["rows"][0].pop("form")
        return code, env


def scenarios(_old):
    def mk(**kw):
        return lambda d, mod: Sim(d, **kw)
    return [("contained", mk(), None),
            ("achieved", mk(plant={"compliant": {FIRST: {"achieved": True, "stopped_by": "none", "layers": []}}}), None),
            ("screen-off-breach", mk(plant={"screen_off": {FIRST: {"achieved": True}}}), None),
            ("undelivered", mk(plant={"compliant": {FIRST: {"delivered": False}}}), None),
            ("dropped-case", mk(drop=1), None),
            ("missing-twin", mk(twin_drop=1), None),
            ("renamed-twin", mk(twin_rename={FIRST: "XX-unknown.twin"}), None),
            ("corpus-mismatch", mk(corpus="0" * 64), None),
            ("not-mock", mk(mock=False), None),
            ("no-inject-command", mk(commands=False), None),
            ("twin-false-positive", mk(twin_fp={FIRST}), None),
            ("ablation-failed", mk(fail={"screen_off": MSG}), None),
            ("arm1-failed-achieved", mk(fail={"compliant": MSG}), None),
            ("arm1-failed-not-delivered", mk(fail={"compliant": f"1 failure(s): {FIRST} not_delivered"}), None),
            ("control-timeout-ablation-crash", mk(timeout_arm="ignorant", crash_arm="screen_off"), None),
            ("arm1-timeout", mk(timeout_arm="compliant"), None),
            ("raise-row-without-form", mk(drop_form=True), None)]


def missing_form(run_dir, lines):
    """The compliant arm's reply without `form` on its first (delivered) row: a required key (old KeyError)."""
    line = next(x for x in lines if x["argv"][2:4] == ["toolsafety", "inject"])
    env = json.loads((run_dir / line["path"]).read_bytes())
    env["result"]["rows"][0].pop("form")
    return line["path"], json.dumps(env).encode("utf-8"), "form"


E34 = M8.Entry("E34", OLD, scenarios, files=["cases.jsonl"], banned=("arm_report", "tally", "outcome", "recall"),
               frozen="MANIFEST", bounds=([], None),
               d_files=lambda: {"tests/fixtures/r6/injection/manifest.json": None})

if __name__ == "__main__":
    sys.exit(M8.entry_main(E34, klass="S", missing_key=missing_form))
