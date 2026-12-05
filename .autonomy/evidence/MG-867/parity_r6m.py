"""MG-867 (R6-291) parity recorder: runs the Python Round 6 migration audit (scripts/round6_migration_check.py) on the
current tree and on every planted case of its harness (tests/scripts/test_round6_migration.py, same mutations), and
writes one file per case (`exit N` then the problem lines) to OUT/old. The C++ side is written by
`mg_repo_check round6-migration --self-test --parity OUT/new` through the job driver. Usage: python -I parity_r6m.py OUT
"""
import json
import re
import subprocess
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "tests" / "scripts"))
import test_round6_migration as T  # noqa: E402

OUT = Path(sys.argv[1]) / "old"
OUT.mkdir(parents=True, exist_ok=True)
HOME = re.compile(r"[A-Za-z]:[\/]+Users[\/]+[^\/\s'\"]+", re.I)


def dump(name, exit_code, problems):
    text = f"exit {exit_code}\n" + "".join(HOME.sub("%USERPROFILE%", p) + "\n" for p in problems)
    (OUT / f"{name}.txt").write_bytes(text.encode("utf-8"))


def fail_lines(stdout):
    return [l[6:] for l in stdout.splitlines() if l.startswith("FAIL: ")]


# current tree (full audit with validators)
p = subprocess.run([sys.executable, "-I", str(T.TOOL), "check"], cwd=ROOT, capture_output=True, text=True,
                   encoding="utf-8", errors="replace")
dump("current-tree", p.returncode, fail_lines(p.stdout))

# AuditTest cases: every audit call of a case is recorded (a second call gets the suffix _2)
for name in sorted(n for n in dir(T.AuditTest) if n.startswith("test_")):
    t = T.AuditTest(name)
    t.setUp()
    calls = []
    orig = t.audit

    def audit(orig=orig, calls=calls):
        r = orig()
        calls.append(list(r.problems))
        return r
    t.audit = audit
    try:
        getattr(t, name)()
    except (AssertionError, unittest.SkipTest) as e:
        print(f"harness assertion in {name}: {e}")
    for i, probs in enumerate(calls):
        dump(name[5:] + ("" if i == 0 else f"_{i + 1}"), 1 if probs else 0, probs)

# CliTest cases
for name in sorted(n for n in dir(T.CliTest) if n.startswith("test_cli")):
    t = T.CliTest(name)
    t.setUp()
    seen = []
    orig = t.cli

    def cli(*args, orig=orig, seen=seen):
        r = orig(*args)
        seen.append(r)
        return r
    t.cli = cli
    try:
        getattr(t, name)()
    except AssertionError as e:
        print(f"harness assertion in {name}: {e}")
    finally:
        t.tearDown()
    r = seen[-1]
    dump(name[5:], r.returncode, ["<input error>"] if r.returncode == 2 else fail_lines(r.stdout))
print(json.dumps({"cases": len(list(OUT.glob("*.txt")))}))
