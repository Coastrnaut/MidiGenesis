"""research.r7_equiv_e46 (MG-949): the E46 step list plus `mg_evidence entry analyze --entry E46` against the old
analysis (the oracle export of scripts/experiments at the pre-migration revision, MG_R7_ORACLE), through the shared M8
harness (tests/r6/runner/entry_m8.py).

P: every simulated-studio case of the old test (research.r6_e46: planted mg.bench.v1 reports with median = c * notes^k,
the superlinear stage in both censuses and in one, a zero median left out, a missing stage, a failed stage, a bench
stage_failed outcome, an absent cell, no `bench run`, a timed-out census) plus a census crashed with exit 1, a refused
census (exit 2 with an envelope), an exit-0 reply without a result, a timed-out first census and an extra cell without
`notes` (the old KeyError: both sides fail the run); cells.tsv and both bench-census files byte for byte. D: the bounded
entry (the old test's four line edits: the smoke grid, 2 iterations, bars 8 and 16, tracks 1 and 2; never the 86400 s
census) through the runner with the slot's binaries (offline, 0 USD; never registered). Timings differ run to run, so
the D check compares the call log, the outcome and the structure of the result and run files with every number masked,
never a timing value. R: MG-909 refusals, a missing required key (a catalog entry without `id`), override refusals, the
result check, the describe census and the source check. Never the holdout.
"""
import copy
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
sys.path.insert(0, str(Path(__file__).resolve().parent))
import entry_m8 as M8  # noqa: E402
import test_e46 as OLD  # noqa: E402  (the old test's simulated studio and planted bench reports)

FILES = ["cells.tsv", "bench-census-1.json", "bench-census-2.json"]
REFUSED = {"ok": False, "error": {"code": "studio.refused", "message": "planted"}}


class Sim(OLD.Sim):
    """The old simulated studio plus planted census replies and an extra cell without `notes`."""

    def __init__(self, tmp, mod, replies=None, extra_cell=False, **kw):
        super().__init__(tmp, mod, **kw)
        self.root, self.replies, self.extra_cell = tmp, replies or {}, extra_cell

    def studio(self, config, program, args, request=None, timeout=300, env=None, cwd=None, label=None):
        code, out = super().studio(config, program, args, request, timeout, env, cwd, label)
        if args[:2] != ["bench", "run"]:
            return code, out
        if self.n in self.replies:
            return copy.deepcopy(self.replies[self.n])
        if self.extra_cell and out:
            cell = copy.deepcopy(out["result"]["cells"][0])
            cell.update(bars=1024, tracks=1)
            cell.pop("notes")
            out["result"]["cells"].append(cell)
        return code, out


def scenarios(_old):
    def mk(**kw):
        return lambda d, mod: Sim(d, mod, **kw)
    return [("clean", mk(), None),
            ("superlinear-both", mk(plants={1: {"exp": {"analyze_all": 1.3}}, 2: {"exp": {"analyze_all": 1.25}}}), None),
            ("superlinear-one", mk(plants={2: {"exp": {"critic": 1.4}}}), None),
            ("zero-median", mk(plants={1: {"zero": (8, 1, "critic")}}), None),
            ("missing-stage", mk(plants={2: {"drop": (64, 4, "critic")}}), None),
            ("failed-stage", mk(plants={1: {"fail": (512, 16, "pipeline")}}), None),
            ("bench-stage-failed", mk(plants={1: {"outcome": "stage_failed"}}), None),
            ("absent-cell", mk(plants={1: {"skip_cell": (128, 2)}}), None),
            ("no-bench-run", mk(catalog=("export",)), None),
            ("timed-out-census", mk(crash=2), None),
            ("timed-out-first-census", mk(crash=1), None),
            ("crashed-census", mk(replies={1: (1, REFUSED)}), None),
            ("refused-census", mk(replies={2: (2, REFUSED)}), None),
            ("exit0-no-result", mk(replies={2: (0, {"ok": True})}), None),
            ("raise-cell-without-notes", mk(extra_cell=True), None)]


def missing_id(run_dir, lines):
    """The catalog reply with a command entry without `id`: required (src/cli/studio/studio_catalog.cpp:95)."""
    line = next(x for x in lines if x["argv"][2:] == ["--help"])
    env = json.loads((run_dir / line["path"]).read_bytes())
    env["result"]["commands"][0].pop("id")
    return line["path"], json.dumps(env).encode("utf-8"), "id"


MASKED = {"left_out", "slope_above_1", "warnings", "cells_used"}  # lists or counts that follow the timings


def shape(x, key=None):
    """The structure of a value with every number (and every timing-dependent list) masked; strings kept."""
    if key in MASKED:
        return "masked"
    if isinstance(x, dict):
        return {k: shape(v, k) for k, v in x.items()}
    if isinstance(x, list):
        return [shape(v) for v in x]
    return "number" if isinstance(x, (int, float)) and not isinstance(x, bool) or x is None else x


def real_check(c, old_dir, new_dir, runs):
    """D for E46 (row E46: D and P; the bench reads no input file): the same files, the same structure of the result and bench reports with numbers masked, and the
    same cells.tsv rows apart from the timing columns. No timing value is compared."""
    old, new = dict(runs["old"]), dict(runs["new"])
    new.pop("overrides", None)
    for k in ("scripts_r6_sha256",):
        old.pop(k, None)
        new.pop(k, None)
    c.expect(M8.canon(shape(old)) == M8.canon(shape(new)),
             f"E46 D: result structure identical with numbers masked: {M8.first_difference(shape(old), shape(new))}")
    for name in FILES:
        a, b = old_dir / name, new_dir / name
        c.expect(a.is_file() == b.is_file(), f"E46 D: {name} written on both sides or neither")
        if not (a.is_file() and b.is_file()):
            continue
        if name.endswith(".json"):
            ja, jb = json.loads(a.read_text(encoding="utf-8")), json.loads(b.read_text(encoding="utf-8"))
            c.expect(M8.canon(shape(ja)) == M8.canon(shape(jb)),
                     f"E46 D: {name} structure identical: {M8.first_difference(shape(ja), shape(jb))}")
            continue
        ra, rb = a.read_text(encoding="utf-8").splitlines(), b.read_text(encoding="utf-8").splitlines()
        c.expect(ra[:2] == rb[:2] and [x.split("\t")[:5] for x in ra[2:]] == [x.split("\t")[:5] for x in rb[2:]],
                 f"E46 D: cells.tsv header and cell columns identical ({len(ra)} vs {len(rb)} lines)")


E46 = M8.Entry("E46", OLD, scenarios, files=FILES, banned=("slope", "void_reasons"), frozen="TIMEOUT",
               bounds=(OLD.BOUNDS, {"GRID": "smoke", "ITERATIONS": 2, "BARS": [8, 16], "TRACKS": [1, 2]}),
               real_check=real_check)

if __name__ == "__main__":
    sys.exit(M8.entry_main(E46, klass="D", missing_key=missing_id))
