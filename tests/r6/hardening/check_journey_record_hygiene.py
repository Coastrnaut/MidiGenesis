"""MG-658 (R6-251) governance.round5_journey_record_hygiene: direct test of MG-641 FR-006 ("Records MUST be
deterministic: fixed seeds, fixed clocks, no time stamps, random identifiers or absolute paths in the record") and
SC-005 ("Regenerating all oracles takes one command and reproduces byte-identical files on a second run").

Steps:
  1. self-test: each of the three patterns (ISO-8601 date-time, absolute path, UUID-shaped id) and a byte mismatch
     between two regenerations are detected on synthetic records;
  2. scan every committed oracle under tests/fixtures/round5_journeys/oracles;
  3. regenerate the oracles twice into empty temporary directories (the five in-process journeys through
     `mg_core_tests round5_journeys_check`; the process journey through tests/scripts/round5_cli_journey.py when
     --ws names the midigenesis_ws executable);
  4. every file of run 1 is byte-identical to the same file of run 2 and to the committed oracle (the committed file is
     compared with line endings normalised to LF, because a Windows checkout may convert them);
  5. scan the regenerated files as in step 2.

Usage: python -I check_journey_record_hygiene.py --core-tests MG_CORE_TESTS [--ws MIDIGENESIS_WS] [--qt-bin DIR]
Offline: the journeys use labelled scripted mock providers only; nothing contacts a provider or the network.
"""
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
FIXTURES = ROOT / "tests" / "fixtures" / "round5_journeys"
ORACLES = FIXTURES / "oracles"
CLI_JOURNEY = ROOT / "tests" / "scripts" / "round5_cli_journey.py"
PROCESS_ORACLE = "cli_album_process.json"

PATTERNS = {
    "iso8601 time stamp": re.compile(r"\d{4}-\d{2}-\d{2}[T ]\d{2}:\d{2}"),
    "absolute path": re.compile(r"(?<![A-Za-z0-9])[A-Za-z]:[\\/]|(?i:users)[\\/]|/home/"),
    "uuid-shaped id": re.compile(r"[0-9a-fA-F]{8}-[0-9a-fA-F]{4}-[0-9a-fA-F]{4}-[0-9a-fA-F]{4}-[0-9a-fA-F]{12}"),
}


def scan(name, text):
    """Hygiene findings of one record: 'HYGIENE <name>: <pattern> <match>'."""
    out = []
    for label, rx in PATTERNS.items():
        m = rx.search(text)
        if m:
            out.append("HYGIENE %s: %s %r" % (name, label, m.group(0)))
    return out


def compare_runs(a, b, committed):
    """Regeneration findings: files of run a and run b must be byte-identical and equal the committed oracles."""
    out = []
    if sorted(a) != sorted(b):
        out.append("REGEN file sets differ: %s vs %s" % (sorted(a), sorted(b)))
    for name in sorted(set(a) & set(b)):
        if a[name] != b[name]:
            out.append("REGEN %s: run 1 and run 2 differ" % name)
        elif name in committed and committed[name].replace(b"\r\n", b"\n") != a[name]:
            out.append("REGEN %s: regenerated file differs from the committed oracle" % name)
        elif name not in committed:
            out.append("REGEN %s: no committed oracle" % name)
    return out


def self_test():
    clean = '{"journey":"x","mock":true,"steps":[{"obs":{"sha256":"65813a07839804b1ba5266c973e25a5941e27ad57a8b1ecff82df65ee2c5a1af"}}]}'
    planted = {
        "iso8601 time stamp": clean.replace('"x"', '"x","at":"2026-12-04T14:00:00Z"'),
        "absolute path": clean.replace('"x"', '"C:\\\\Users\\\\someone\\\\song.mgl"'),
        "uuid-shaped id": clean.replace('"x"', '"123e4567-e89b-12d3-a456-426614174000"'),
    }
    detected = 0
    if scan("clean", clean):
        print("SELFTEST clean record flagged: %s" % scan("clean", clean))
        return -1
    for label, text in planted.items():
        if any(label in f for f in scan("planted", text)):
            detected += 1
        else:
            print("SELFTEST %s not detected" % label)
    if compare_runs({"a.json": b"1"}, {"a.json": b"2"}, {"a.json": b"1"}):
        detected += 1
    else:
        print("SELFTEST byte mismatch between runs not detected")
    if compare_runs({"a.json": b"1\n"}, {"a.json": b"1\n"}, {"a.json": b"1\r\n"}):
        print("SELFTEST CRLF-only difference with the committed oracle flagged")
        return -1
    return detected


def regenerate(core_tests, ws, qt_bin, out_dir):
    out_dir.mkdir(parents=True)
    r = subprocess.run([core_tests, "round5_journeys_check", str(FIXTURES), "--write-oracles", str(out_dir)],
                       capture_output=True, text=True, timeout=300)
    if r.returncode != 0:
        print(r.stdout[-2000:], r.stderr[-2000:])
        raise SystemExit("REGEN in-process journeys failed (exit %d)" % r.returncode)
    if ws:
        env = dict(os.environ)
        if qt_bin:
            env["PATH"] = qt_bin + os.pathsep + env.get("PATH", "")
        work = out_dir.parent / (out_dir.name + "-work")
        r = subprocess.run([sys.executable, "-I", str(CLI_JOURNEY), ws, str(FIXTURES), str(work), "--write-oracles", str(out_dir)],
                           capture_output=True, text=True, timeout=300, env=env)
        if r.returncode != 0:
            print(r.stdout[-2000:], r.stderr[-2000:])
            raise SystemExit("REGEN process journey failed (exit %d)" % r.returncode)
    return {p.name: p.read_bytes() for p in sorted(out_dir.glob("*.json"))}


def main(argv):
    core_tests = ws = qt_bin = None
    i = 0
    while i < len(argv):
        if argv[i] == "--core-tests" and i + 1 < len(argv):
            core_tests = argv[i + 1]
            i += 2
        elif argv[i] == "--ws" and i + 1 < len(argv):
            ws = argv[i + 1] or None
            i += 2
        elif argv[i] == "--qt-bin" and i + 1 < len(argv):
            qt_bin = argv[i + 1] or None
            i += 2
        else:
            print(__doc__)
            return 2
    if not core_tests:
        print(__doc__)
        return 2
    st = self_test()
    if st != 4:
        print("round5 journey record hygiene: FAIL self-test detected %d of 4 defect classes" % max(st, 0))
        return 1
    committed = {p.name: p.read_bytes() for p in sorted(ORACLES.glob("*.json"))}
    findings = []
    for name, data in committed.items():
        findings += scan("oracles/" + name, data.decode("utf-8"))
    tmp = Path(tempfile.mkdtemp(prefix="mg658-hygiene-"))
    try:
        run1 = regenerate(core_tests, ws, qt_bin, tmp / "run1")
        run2 = regenerate(core_tests, ws, qt_bin, tmp / "run2")
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    expected = set(committed) if ws else set(committed) - {PROCESS_ORACLE}
    if set(run1) != expected:
        findings.append("REGEN regenerated %s, expected %s" % (sorted(run1), sorted(expected)))
    findings += compare_runs(run1, run2, committed)
    for name, data in run1.items():
        findings += scan("regenerated/" + name, data.decode("utf-8"))
    for f in findings:
        print(f)
    if findings:
        print("round5 journey record hygiene: FAIL findings=%d" % len(findings))
        return 1
    process = "process journey regenerated" if ws else "process journey skipped (no midigenesis_ws)"
    print("round5 journey record hygiene: OK oracles=%d regenerated=%d runs=2 selftest=4 (%s; MG-641 FR-006, SC-005)"
          % (len(committed), len(run1), process))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
