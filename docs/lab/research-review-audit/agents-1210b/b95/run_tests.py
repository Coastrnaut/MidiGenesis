"""Run the b95 checkers on the synthetic fixtures (python -I run_tests.py). Prints one line per case and a total."""
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
F = os.path.join(HERE, "fixtures")

CASES = [
    # (name, script, args, expected exit)
    ("t1b good", "check_t1b.py", ["--line", "L2", "t1b/L2-good/cells.jsonl"], 0),
    ("t1b duplicate key", "check_t1b.py", ["--line", "L2", "t1b/L2-dup/cells.jsonl"], 1),
    ("t1b cut without not-run records", "check_t1b.py", ["--line", "L2", "t1b/L2-cut/cells.jsonl"], 1),
    ("t1b cut with budget not-run", "check_t1b.py", ["--line", "L2", "t1b/L2-cut/cells.jsonl", "--notrun", "t1b/L2-cut/notrun.jsonl"], 0),
    ("t1b lock block as not-run", "check_t1b.py", ["--line", "L2", "t1b/L2-cut/cells.jsonl", "--notrun", "t1b/L2-cut/notrun-lock.jsonl"], 1),
    ("t1b wrong seed for line", "check_t1b.py", ["--line", "L2", "t1b/L2-wrongseed/cells.jsonl"], 1),
    ("t1b right seed for L3", "check_t1b.py", ["--line", "L3", "t1b/L2-wrongseed/cells.jsonl"], 0),
    ("t1b missing/typed fields", "check_t1b.py", ["--line", "L2", "t1b/L2-badfields/cells.jsonl"], 1),
    ("t1b mock row", "check_t1b.py", ["--line", "L2", "t1b/L2-mock/cells.jsonl"], 1),
    ("t1b copy folder", "check_t1b.py", ["--line", "L2", "t1b/L2-seg1-copy/cells.jsonl"], 1),
    ("t1b usage", "check_t1b.py", ["--line", "L9", "t1b/L2-good/cells.jsonl"], 2),
    ("rr RR-1a good", "check_rr.py", ["--line", "RR-1a", "rr/RR-1a/cells.jsonl"], 0),
    ("rr RR-1b good", "check_rr.py", ["--line", "RR-1b", "rr/RR-1b/cells.jsonl"], 0),
    ("rr RR-1a file as RR-1b", "check_rr.py", ["--line", "RR-1b", "rr/RR-1a/cells.jsonl"], 1),
    ("rr RR-1b short, no record", "check_rr.py", ["--line", "RR-1b", "rr/RR-1b-short/cells.jsonl"], 1),
    ("rr RR-1b short, cap record", "check_rr.py", ["--line", "RR-1b", "rr/RR-1b-short/cells.jsonl", "--notrun", "rr/RR-1b-short/notrun.jsonl"], 0),
    ("rr segN-copy folder", "check_rr.py", ["--line", "RR-1b", "rr/RR-1b-seg1-copy/cells.jsonl"], 1),
    ("rr RR-2 good", "check_rr.py", ["--line", "RR-2", "rr/RR-2/cells.jsonl"], 0),
    ("rr RR-4 good", "check_rr.py", ["--line", "RR-4", "rr/RR-4/cells.jsonl"], 0),
    ("rr RR-4 extra arm", "check_rr.py", ["--line", "RR-4", "rr/RR-4-extra-arm/cells.jsonl"], 1),
    ("rr pair check", "check_rr.py", ["--pair-check", "rr/RR-1a/cells.jsonl", "rr/RR-1b/cells.jsonl"], 0),
    ("rr pair check, short RR-1b (note only)", "check_rr.py", ["--pair-check", "rr/RR-1a/cells.jsonl", "rr/RR-1b-short/cells.jsonl"], 0),
    ("rr pair check, swapped seeds", "check_rr.py", ["--pair-check", "rr/RR-1b/cells.jsonl", "rr/RR-1a/cells.jsonl"], 1),
    ("o good", "check_o.py", ["--f", "o/f-rows.jsonl", "--o", "o/o-rows-good.jsonl"], 0),
    ("o O-min cap priority skips", "check_o.py", ["--f", "o/f-rows.jsonl", "--o", "o/o-rows-capprio.jsonl"], 0),
    ("o lock block as missing", "check_o.py", ["--f", "o/f-rows.jsonl", "--o", "o/o-rows-lock.jsonl"], 1),
    ("o cap priority on an O row", "check_o.py", ["--f", "o/f-rows.jsonl", "--o", "o/o-rows-o-capprio.jsonl"], 1),
    ("o same position in a pair", "check_o.py", ["--f", "o/f-rows.jsonl", "--o", "o/o-rows-samepos.jsonl"], 1),
    ("o copy folder", "check_o.py", ["--f", "o/f-rows.jsonl", "--o", "o/o-rows-copy.jsonl"], 1),
    ("o duplicate row", "check_o.py", ["--f", "o/f-rows.jsonl", "--o", "o/o-rows-dup.jsonl"], 1),
    ("o usage", "check_o.py", ["--f", "o/f-rows.jsonl"], 2),
]


def main():
    failed = 0
    for name, script, args, want in CASES:
        full = [a if a.startswith("--") or a.startswith("L") or a.startswith("RR-") else os.path.join(F, a) for a in args]
        rc = subprocess.run([sys.executable, "-I", os.path.join(HERE, script)] + full,
                            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode
        ok = rc == want
        failed += not ok
        print("%-4s %-45s rc %d (want %d)" % ("ok" if ok else "FAIL", name, rc, want))
    print("%d/%d cases pass" % (len(CASES) - failed, len(CASES)))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
