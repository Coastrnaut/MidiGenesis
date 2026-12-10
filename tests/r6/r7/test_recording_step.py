"""research.r7_recording_step (MG-909, equivalence-checklist row O10): every studio call of a run is recorded.

(a) A planted root (MG-666) whose E93 analysis is tests/r6/r7/planted_e93.py, dry run with the slot binaries, seed 7,
    fixed clock: recorded files = studio calls = listing lines, each file hashes to its attempt line's
    envelope_sha256, the manifest's recorded block matches, and the analysis read every recorded file back.
(b) The five refusals on copies of that run folder, through read_recorded and Context.recorded.
(c) A planted extra call and a planted reordered call, reported by call_log_difference.
(d) The E35 development dry run, this commit against the pinned baseline runner (before MG-909) through
    `mg_evidence equiv run`: verdict identical (or the one chore C37 addition, result.json secondary.cells, with every
    other field identical) and equal `call` lines in both attempt logs.
Dev, synthetic and planted inputs only; never --bin-root, never registered mode, never the holdout.
  python -I test_recording_step.py --midigenesis EXE --studio-core EXE --evidence EXE"""
import argparse
import hashlib
import json
import shutil
import subprocess
import sys
import tempfile
import types
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
sys.path.insert(0, str(REPO / "scripts" / "experiments"))
sys.path.insert(0, str(REPO / "tests" / "r6" / "runner"))
import freeze  # noqa: E402
import plant as P  # noqa: E402
import run_experiment as R  # noqa: E402
from tmpclean import cleanup_temp  # noqa: E402

BASELINE = "3b357b5b33b52809d97ad59ada783eecf16258c0"  # main merged last before the MG-909 runner edit
CLOCK = "2000-01-01T00:00:00+00:00"
failures = []


def expect(ok, what):
    if not ok:
        failures.append(what)


def lines(path):
    return [json.loads(x) for x in path.read_text(encoding="utf-8").splitlines() if x.strip()]


def planted_run(bins, tmp):
    """(a): the planted dry run; returns its run folder."""
    pl = P.Planted(bins=bins)
    try:
        shutil.copyfile(HERE / "planted_e93.py", pl.root / "scripts/experiments/e93/analysis.py")
        code, msgs = freeze.write(pl.root)
        expect(code == 0, f"planted re-freeze: {msgs}")
        out = tmp / "planted"
        r = pl.run("E93", "--dry-run", "--dev-bin", str(Path(bins["midigenesis_studio_core"]).resolve().parent),
                   "--seeds", "7", "--clock", CLOCK, "--out", str(out))
        expect(r.returncode == 0, f"planted dry run exit {r.returncode}: {r.stdout[-300:]} {r.stderr[-600:]}")
        keep = tmp / "planted-run"
        shutil.copytree(out, keep)
        return keep
    finally:
        cleanup_temp(pl.tmp)


def check_planted(run):
    man = json.loads((run / "manifest.json").read_text(encoding="utf-8"))
    res = json.loads((run / "result.json").read_text(encoding="utf-8"))
    attempts = lines(run / "attempts.jsonl")
    calls = [a for a in attempts if a.get("kind") == "call"]
    listing = lines(run / R.RECORDED_INDEX)
    files = sorted(p.name for p in (run / "recorded").glob("call-*.json"))
    expect(len(calls) == man["studio_calls"] == len(listing) == len(files) >= 4,
           f"calls {len(calls)}, studio_calls {man['studio_calls']}, listing {len(listing)}, files {len(files)}")
    block = man.get("recorded_inputs") or {}
    expect(block.get("count") == len(listing) and block.get("index") == R.RECORDED_INDEX,
           f"manifest recorded block {block}")
    expect(block.get("index_sha256") == hashlib.sha256((run / R.RECORDED_INDEX).read_bytes()).hexdigest(),
           "manifest index_sha256")
    expect(not any(k.endswith("_sha256") for k in block if k != "index_sha256") and "recorded_sha256" not in man,
           "no new top-level _sha256 identity field")
    for n, (call, line) in enumerate(zip(calls, listing), 1):
        data = (run / line["path"]).read_bytes()
        expect(line["path"] == f"recorded/call-{n:04d}.json" and line["call"] == n, f"call {n}: path {line['path']}")
        expect(line["seq"] == call["seq"], f"call {n}: seq {line['seq']} attempt {call['seq']}")
        expect(line["run_id"] == block.get("run_id"), f"call {n}: run id")
        expect(line["sha256"] == hashlib.sha256(data).hexdigest(), f"call {n}: listing sha256")
        expect(call["envelope_sha256"] == (line["sha256"] if data else None), f"call {n}: attempt envelope_sha256")
        expect(line["argv"] == [call["program"], "studio", *call["args"]] and line["exit"] == call["exit"],
               f"call {n}: argv/exit {line['argv']} {line['exit']}")
        expect(not any(":" in a[1:3] or a.startswith("/") for a in line["argv"]), f"call {n}: absolute path in argv")
        if data:
            json.loads(data)  # a JSON envelope
    expect([c["args"][0:2] for c in calls] == [["info", "--input"], ["info", "--input"], ["stats", "paired"],
                                               ["stats", "proportion"]], f"call order {[c['args'][:2] for c in calls]}")
    sec = (res.get("secondaries") or [{}])[0]
    expect(res.get("outcome") == "support" and sec.get("read_back") == sec.get("listed") == len(listing),
           f"planted analysis read back {sec} outcome {res.get('outcome')}")
    expect(not [a for a in attempts if a.get("kind") == "technical_failure"], "a technical failure in the clean run")
    expect(len(list((run / "stats-inputs").glob("*.json"))) == 2, "two statistics input files")
    return block.get("run_id"), listing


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


def c37_addition_only(cmp):
    """True when the one differing field is result.json $.secondary.cells, absent on the old side (chore C37: E35
    gives every (tool, path) cell its fuzzed count; the existing fields stay byte-identical)."""
    diff = [f for f in cmp.get("files") or [] if f.get("verdict") != "identical"]
    first = (diff[0].get("first_difference") or {}) if len(diff) == 1 else {}
    return ((cmp.get("counts") or {}).get("different") == 1 and (cmp.get("counts") or {}).get("not_reproduced") == 0
            and first.get("file") == "result.json" and first.get("path") == "$.secondary.cells"
            and first.get("cause") == "missing" and first.get("old") == "<absent>")


def check_baseline(evidence, release, tmp):
    """(d): E35 dev dry run, this commit against the baseline runner."""
    work = tmp / "equiv"
    r = subprocess.run([evidence, "equiv", "run", "--entry", "E35", "--old-rev", BASELINE, "--inputs", "dev",
                        "--bin", str(release), "--seeds", "7", "--python", sys.executable, "--root", str(REPO),
                        "--out", str(work), "--json"], capture_output=True, text=True, timeout=1500)
    expect(r.returncode == 0, f"equiv run exit {r.returncode}: {r.stdout[-400:]} {r.stderr[-400:]}")
    cmp_file = work / "comparison.json"
    cmp = json.loads(cmp_file.read_text(encoding="utf-8")) if cmp_file.is_file() else {}
    verdict = cmp.get("verdict")
    if verdict == "different" and c37_addition_only(cmp):  # chore C37 adds secondary.cells; every old field is identical
        verdict = "identical apart from the chore C37 secondary.cells addition"
    expect(verdict.startswith("identical") if verdict else False, f"baseline equivalence verdict {verdict}")
    old, new = (work / side / "run" / "attempts.jsonl" for side in ("old", "new"))
    if old.is_file() and new.is_file():
        # MG-949: E35 is a step list now; its `entry describe` and `entry analyze` rows (kind "analysis") shift the
        # attempt numbers, so the studio call lines are compared without `seq` (program, argv, exit, envelope hash).
        o = [{k: v for k, v in a.items() if k != "seq"} for a in lines(old) if a.get("kind") == "call"]
        n = [{k: v for k, v in a.items() if k != "seq"} for a in lines(new) if a.get("kind") == "call"]
        expect(o == n and len(n) >= 1, f"call lines differ: old {len(o)} new {len(n)}")
        expect((work / "new" / "run" / R.RECORDED_INDEX).is_file()
               and len(lines(work / "new" / "run" / R.RECORDED_INDEX)) == len(n), "new side recorded every call")
    else:
        expect(False, "equiv run left no run folders")
    return verdict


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
    ap.add_argument("--midigenesis")
    ap.add_argument("--studio-core")
    ap.add_argument("--evidence")
    ap.add_argument("--run")  # MG-1083c4: the residual parts (b) and (c) on a planted run folder of r7_recording_harness
    a, _ = ap.parse_known_args(argv)
    if a.run:
        return residual(Path(a.run))
    if not (a.midigenesis and a.studio_core and a.evidence):
        ap.error("--midigenesis, --studio-core and --evidence are required without --run")
    bins = {"midigenesis": a.midigenesis, "midigenesis_studio_core": a.studio_core}
    tmp = Path(tempfile.mkdtemp(prefix="mg909-record-"))
    verdict, n_ref, n_log = None, 0, 0
    try:
        run = planted_run(bins, tmp)
        if not failures:
            run_id, listing = check_planted(run)
            n_ref = check_refusals(run, run_id, tmp)
            n_log = check_call_log(listing)
        verdict = check_baseline(a.evidence, Path(a.studio_core).resolve().parent, tmp)
    finally:
        cleanup_temp(tmp)
    for f in failures:
        print("error:", f)
    if failures:
        print(f"r7_recording_step: FAILED ({len(failures)})")
        return 1
    print(f"r7_recording_step: OK ({n_ref} refusals, {n_log} call-log cases, baseline {BASELINE[:9]} {verdict})")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
