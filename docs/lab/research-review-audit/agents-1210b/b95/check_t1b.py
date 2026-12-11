"""Structure check for one T1b line's cells.jsonl (b95). Run with python -I.

Checks structure only: parseable rows, required fields and types, one row per cell key (arm|prompt|seed),
the line's arm, seed and prompts, real true / mock false, and that rows plus not-run records cover the 30 cells.
It never counts or prints status values (outcome-blind).

Usage: python -I check_t1b.py --line L1..L6 CELLS.jsonl [--notrun NOTRUN.jsonl]
Exit: 0 pass, 1 structure failure, 2 usage error.
"""
import json
import sys

LINE_SEED = {"L1": 4, "L2": 4, "L3": 5, "L4": 5, "L5": 4, "L6": 4}
ARM = "claude-tools"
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
            if not isinstance(row, dict):
                errors.append("%s:%d not an object" % (path, n))
                continue
            rows.append((n, row))
    return rows


def main(argv):
    args = {"--notrun": None}
    rest = []
    i = 0
    while i < len(argv):
        if argv[i] in ("--line", "--notrun") and i + 1 < len(argv):
            args[argv[i]] = argv[i + 1]
            i += 2
        else:
            rest.append(argv[i])
            i += 1
    line = args.get("--line")
    if line not in LINE_SEED or len(rest) != 1:
        print(__doc__)
        return 2
    path = rest[0]
    errors = []
    low = path.replace("\\", "/").lower()
    if "-copy" in low or "attempt1" in low:
        errors.append("path is a copy or attempt folder; read the final line folder only")
    seed = LINE_SEED[line]
    expected = {"%s|%s|%d" % (ARM, p, seed) for p in PROMPTS}
    seen = {}
    for n, row in read_jsonl(path, errors):
        for name, kind in FIELDS.items():
            if name not in row:
                errors.append("line %d: missing %s" % (n, name))
            elif not typed(row[name], kind):
                errors.append("line %d: %s has the wrong type" % (n, name))
        if row.get("real") is not True or row.get("mock") is not False:
            errors.append("line %d: real must be true and mock false" % n)
        key = "%s|%s|%s" % (row.get("arm"), row.get("prompt"), row.get("seed"))
        if key not in expected:
            errors.append("line %d: key %s is not a %s cell" % (n, key, line))
        if key in seen:
            errors.append("line %d: duplicate key %s (first at line %d)" % (n, key, seen[key]))
        else:
            seen[key] = n
    notrun = set()
    if args["--notrun"]:
        for n, row in read_jsonl(args["--notrun"], errors):
            reason = str(row.get("reason", ""))
            key = "%s|%s|%s" % (row.get("arm"), row.get("prompt"), row.get("seed"))
            if "lock" in reason.lower() or "blocked" in reason.lower():
                errors.append("not-run %d: a run-lock block is operational, never not_run (rulings 77)" % n)
            elif reason not in NOTRUN_REASONS:
                errors.append("not-run %d: reason %r not allowed" % (n, reason))
            if key not in expected:
                errors.append("not-run %d: key %s is not a %s cell" % (n, key, line))
            if key in seen or key in notrun:
                errors.append("not-run %d: key %s already has a row or record" % (n, key))
            notrun.add(key)
    uncovered = expected - set(seen) - notrun
    if uncovered:
        errors.append("%d cells have neither a row nor a not-run record" % len(uncovered))
    report = {"line": line, "rows": len(seen), "not_run_records": len(notrun), "expected": len(expected),
              "errors": errors, "result": "pass" if not errors else "fail"}
    print(json.dumps(report, indent=1))
    return 0 if not errors else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
