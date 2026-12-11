"""Structure check for one RR bench line's cells.jsonl (b95). Run with python -I.

Checks structure only: parseable rows, required fields and types, one row per cell key (arm|prompt|seed), the line's
arms, seeds and prompts, real true / mock false, the final folder (never a -segN-copy or attempt-1 folder, rulings 62
and 75), and that rows plus not-run records cover the line. --pair-check confirms that RR-1a and RR-1b together give
the 60 (prompt, seed) pairs with both arms present. It never counts or prints status values (outcome-blind).

Usage: python -I check_rr.py --line RR-1a|RR-1b|RR-2|RR-4 CELLS.jsonl [--notrun NOTRUN.jsonl]
       python -I check_rr.py --pair-check RR1A.jsonl RR1B.jsonl
Exit: 0 pass, 1 structure failure, 2 usage error.
"""
import json
import sys

DIRECT, TOOLS = "claude-direct-mgl", "claude-tools"
LINES = {
    "RR-1a": ([DIRECT, TOOLS], [31]),
    "RR-1b": ([DIRECT, TOOLS], [32]),
    "RR-2": ([TOOLS], [31, 32]),
    "RR-4": ([DIRECT], list(range(21, 31))),
}
PROMPTS = ["P%03d" % i for i in range(1, 31)]
FIELDS = {"arm": str, "prompt": str, "seed": int, "status": str, "requests": int, "repairs": int,
          "tool_calls": int, "usd": (int, float), "real": bool, "mock": bool, "model": str, "stop_reasons": list}
NOTRUN_REASONS = {"not run (budget)", "not run (cap)", "not run (time)"}


def typed(value, kind):
    if kind is bool:
        return isinstance(value, bool)
    return isinstance(value, kind) and not isinstance(value, bool)


def read_jsonl(path, errors):
    rows = []
    with open(path, encoding="utf-8") as f:
        for n, line in enumerate(f, 1):
            if not line.strip():
                continue
            try:
                row = json.loads(line)
            except ValueError:
                errors.append("%s:%d not JSON" % (path, n))
                continue
            if isinstance(row, dict):
                rows.append((n, row))
            else:
                errors.append("%s:%d not an object" % (path, n))
    return rows


def key_of(row):
    return "%s|%s|%s" % (row.get("arm"), row.get("prompt"), row.get("seed"))


def check_path(path, errors):
    low = path.replace("\\", "/").lower()
    if "-copy" in low or "attempt1" in low:
        errors.append("path is a -segN-copy or attempt-1 folder; read the final folder only (rulings 62, 75)")


def check_line(line, path, notrun_path):
    arms, seeds = LINES[line]
    expected = {"%s|%s|%d" % (a, p, s) for p in PROMPTS for s in seeds for a in arms}
    errors = []
    check_path(path, errors)
    seen = {}
    for n, row in read_jsonl(path, errors):
        for name, kind in FIELDS.items():
            if name not in row:
                errors.append("line %d: missing %s" % (n, name))
            elif not typed(row[name], kind):
                errors.append("line %d: %s has the wrong type" % (n, name))
        if row.get("real") is not True or row.get("mock") is not False:
            errors.append("line %d: real must be true and mock false" % n)
        key = key_of(row)
        if key not in expected:
            errors.append("line %d: key %s is not an %s cell" % (n, key, line))
        if key in seen:
            errors.append("line %d: duplicate key %s (first at line %d)" % (n, key, seen[key]))
        else:
            seen[key] = n
    notrun = set()
    if notrun_path:
        for n, row in read_jsonl(notrun_path, errors):
            reason = str(row.get("reason", ""))
            key = key_of(row)
            if "lock" in reason.lower() or "blocked" in reason.lower():
                errors.append("not-run %d: a run-lock block is operational, never not_run" % n)
            elif reason not in NOTRUN_REASONS:
                errors.append("not-run %d: reason %r not allowed" % (n, reason))
            if key not in expected:
                errors.append("not-run %d: key %s is not an %s cell" % (n, key, line))
            if key in seen or key in notrun:
                errors.append("not-run %d: key %s already has a row or record" % (n, key))
            notrun.add(key)
    uncovered = expected - set(seen) - notrun
    if uncovered:
        errors.append("%d cells have neither a row nor a not-run record" % len(uncovered))
    return {"line": line, "rows": len(seen), "not_run_records": len(notrun), "expected": len(expected),
            "errors": errors, "result": "pass" if not errors else "fail"}


def pair_check(path_a, path_b):
    errors = []
    keys = set()
    for path, seed in ((path_a, 31), (path_b, 32)):
        check_path(path, errors)
        for n, row in read_jsonl(path, errors):
            if row.get("seed") != seed:
                errors.append("%s:%d seed %r, expected %d" % (path, n, row.get("seed"), seed))
            keys.add(key_of(row))
    pairs = [(p, s) for p in PROMPTS for s in (31, 32)]
    with_both = sum(1 for p, s in pairs if "%s|%s|%d" % (DIRECT, p, s) in keys and "%s|%s|%d" % (TOOLS, p, s) in keys)
    notes = []
    if with_both != len(pairs):
        notes.append("%d of %d pairs lack one arm's row: each must be listed as cut or not run (rulings 52)"
                     % (len(pairs) - with_both, len(pairs)))
    return {"pair_check": "RR-1a+RR-1b", "pairs_expected": len(pairs), "pairs_with_both_rows": with_both,
            "notes": notes, "errors": errors, "result": "pass" if not errors else "fail"}


def main(argv):
    if len(argv) == 3 and argv[0] == "--pair-check":
        report = pair_check(argv[1], argv[2])
    else:
        line, notrun, rest, i = None, None, [], 0
        while i < len(argv):
            if argv[i] == "--line" and i + 1 < len(argv):
                line, i = argv[i + 1], i + 2
            elif argv[i] == "--notrun" and i + 1 < len(argv):
                notrun, i = argv[i + 1], i + 2
            else:
                rest.append(argv[i])
                i += 1
        if line not in LINES or len(rest) != 1:
            print(__doc__)
            return 2
        report = check_line(line, rest[0], notrun)
    print(json.dumps(report, indent=1))
    return 0 if report["result"] == "pass" else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
