"""Residual of research.r7_recording_step (MG-909, equivalence-checklist row O10), MG-1083c4.

The compiled program mg_core_tests r7_recording_harness (tests/r6/r7/recording_harness.cpp) owns the test: the planted
E93 dry run (part a) and the E35 equivalence run against the pinned baseline (part d). It calls this script, its only
caller, for the parts that exercise run_experiment.py in process and so stay Python until that runner retires (MG-1084):
(b) the five refusals on copies of the run folder, through read_recorded and Context.recorded;
(c) a planted extra call and a planted reordered call, reported by call_log_difference.
Planted inputs only; never --bin-root, never registered mode, never the holdout.
  python -I test_recording_step.py --run <run folder>"""
import argparse
import json
import shutil
import sys
import tempfile
import types
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
sys.path.insert(0, str(REPO / "scripts" / "experiments"))
sys.path.insert(0, str(REPO / "tests" / "r6" / "runner"))
import run_experiment as R  # noqa: E402
from tmpclean import cleanup_temp  # noqa: E402

failures = []


def expect(ok, what):
    if not ok:
        failures.append(what)


def lines(path):
    return [json.loads(x) for x in path.read_text(encoding="utf-8").splitlines() if x.strip()]


def check_refusals(run, run_id, tmp):
    """(b): one copy per case; read_recorded's reason and Context.recorded's technical-failure line."""
    cases = {}

    def copy(name):
        d = tmp / f"case-{name}"
        shutil.copytree(run, d)
        return d

    d = copy("no_manifest")
    (d / R.RECORDED_INDEX).unlink()
    cases["recorded.no_manifest"] = (d, "recorded/call-0001.json")
    d = copy("unlisted")
    (d / "recorded/extra.json").write_bytes(b"{}")
    cases["recorded.unlisted"] = (d, "recorded/extra.json")
    d = copy("other_run")
    rows = lines(d / R.RECORDED_INDEX)
    rows[0]["run_id"] = "20000101T000000+0000-other"  # the line (and file) of another run
    (d / R.RECORDED_INDEX).write_bytes("".join(json.dumps(x, sort_keys=True) + "\n" for x in rows).encode("utf-8"))
    cases["recorded.other_run"] = (d, "recorded/call-0001.json")
    d = copy("missing")
    (d / "recorded/call-0002.json").unlink()
    cases["recorded.missing"] = (d, "recorded/call-0002.json")
    d = copy("hash_mismatch")
    with (d / "recorded/call-0003.json").open("ab") as f:
        f.write(b" ")
    cases["recorded.hash_mismatch"] = (d, "recorded/call-0003.json")
    for reason, (folder, path) in cases.items():
        try:
            R.read_recorded(folder, path, run_id)
            expect(False, f"RR-001: {reason}: read_recorded accepted {path}")
        except R.RecordedRefusal as r:
            expect(r.reason == reason, f"RR-001: {reason}: read_recorded refused with {r.reason}")
        songs = tmp / f"ctx-{reason}" / run_id / "songs"
        ctx = R.Context(REPO, types.SimpleNamespace(id="E93"), "dry_run", False, [7], folder, {}, None, songs)
        got = ctx.recorded(path)
        tf = [a for a in lines(folder / "attempts.jsonl") if a.get("kind") == "technical_failure"]
        expect(got is None and tf == [{"kind": "technical_failure", "source": "recorded_input", "path": path,
                                       "reason": reason, "seq": 1}], f"RR-002: {reason}: Context.recorded record {tf}")
    # the clean copy still reads
    expect(R.read_recorded(run, "recorded/call-0001.json", run_id) == (run / "recorded/call-0001.json").read_bytes(),
           "RR-003: a listed file with a matching hash reads")
    return len(cases)


def check_call_log(listing):
    """(c): the expected calls are the listing; a planted extra and a planted reordered call are reported."""
    exp = [{k: x[k] for k in ("program", "config", "argv")} for x in listing]
    expect(R.call_log_difference(exp, listing) is None, "RR-004: identical call logs")
    extra = listing[:2] + [dict(listing[0], argv=listing[0]["argv"] + ["--planted"])] + listing[2:]
    d = R.call_log_difference(exp, extra)
    expect(d is not None and d["kind"] == "extra" and d["position"] == 2, f"RR-005: planted extra call: {d}")
    swapped = listing[:2] + [listing[3], listing[2]] + listing[4:]
    d = R.call_log_difference(exp, swapped)
    expect(d is not None and d["kind"] == "reordered" and d["position"] == 2, f"RR-006: planted reordered call: {d}")
    return 2


def residual(run):
    """MG-1083c4: parts (b) and (c) only, on the run folder of the compiled program's planted dry run."""
    man = json.loads((run / "manifest.json").read_text(encoding="utf-8"))
    run_id, listing = (man.get("recorded_inputs") or {}).get("run_id"), lines(run / R.RECORDED_INDEX)
    tmp = Path(tempfile.mkdtemp(prefix="mg909-residual-"))
    try:
        n_ref = check_refusals(run, run_id, tmp)
        n_log = check_call_log(listing)
    finally:
        cleanup_temp(tmp)
    for f in failures:
        print("FAIL", f)
    if failures:
        print(f"recording_residual: FAILED ({len(failures)})")
        return 1
    print(f"recording_residual: OK ({n_ref} refusals, {n_log} call-log cases)")
    return 0


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--run", required=True)  # the planted run folder of mg_core_tests r7_recording_harness
    a = ap.parse_args(argv)
    return residual(Path(a.run))


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
