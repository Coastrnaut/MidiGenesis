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


def key_of(row):
    return "%s|%s|%s" % (row.get("arm"), row.get("prompt"), row.get("seed"))


def check_cell(where, row, errors):
    """One bench row has every required field with its type, and comes from a real provider call."""
    for name, kind in FIELDS.items():
        if name not in row:
            errors.append("%s: missing %s" % (where, name))
        elif not typed(row[name], kind):
            errors.append("%s: %s has the wrong type" % (where, name))
    if row.get("real") is not True or row.get("mock") is not False:
        errors.append("%s: real must be true and mock false" % where)


def read_cells(line, path, expected, errors):
    """Check every row of cells.jsonl. Returns the keys found, each with its first line number."""
    seen = {}
    for number, row in read_jsonl(path, errors):
        check_cell("line %d" % number, row, errors)
        key = key_of(row)
        if key not in expected:
            errors.append("line %d: key %s is not a %s cell" % (number, key, line))
        if key in seen:
            errors.append("line %d: duplicate key %s (first at line %d)" % (number, key, seen[key]))
        else:
            seen[key] = number
    return seen


def read_notrun(line, path, expected, seen, errors):
    """Check every not-run record. Returns the keys they cover."""
    notrun = set()
    for number, row in read_jsonl(path, errors):
        where = "not-run %d" % number
        reason = str(row.get("reason", ""))
        key = key_of(row)
        if "lock" in reason.lower() or "blocked" in reason.lower():
            errors.append("%s: a run-lock block is operational, never not_run (rulings 77)" % where)
        elif reason not in NOTRUN_REASONS:
            errors.append("%s: reason %r not allowed" % (where, reason))
        if key not in expected:
            errors.append("%s: key %s is not a %s cell" % (where, key, line))
        if key in seen or key in notrun:
            errors.append("%s: key %s already has a row or record" % (where, key))
        notrun.add(key)
    return notrun


def check_line(line, path, notrun_path):
    """Check one line: its rows, its not-run records, and that together they cover the 30 cells."""
    expected = {"%s|%s|%d" % (ARM, prompt, LINE_SEED[line]) for prompt in PROMPTS}
    errors = []
    low = path.replace("\\", "/").lower()
    if "-copy" in low or "attempt1" in low:
        errors.append("path is a copy or attempt folder; read the final line folder only")
    seen = read_cells(line, path, expected, errors)
    notrun = read_notrun(line, notrun_path, expected, seen, errors) if notrun_path else set()
    uncovered = expected - set(seen) - notrun
    if uncovered:
        errors.append("%d cells have neither a row nor a not-run record" % len(uncovered))
    return {"line": line, "rows": len(seen), "not_run_records": len(notrun), "expected": len(expected),
            "errors": errors, "result": "pass" if not errors else "fail"}


def read_arguments(argv):
    """Split the command line into the line name, the not-run file (or None) and the remaining paths."""
    options = {"--line": None, "--notrun": None}
    rest = []
    position = 0
    while position < len(argv):
        if argv[position] in options and position + 1 < len(argv):
            options[argv[position]] = argv[position + 1]
            position += 2
        else:
            rest.append(argv[position])
            position += 1
    return options["--line"], options["--notrun"], rest


def main(argv):
    line, notrun_path, rest = read_arguments(argv)
    if line not in LINE_SEED or len(rest) != 1:
        print(__doc__)
        return 2
    report = check_line(line, rest[0], notrun_path)
    print(json.dumps(report, indent=1))
    return 0 if report["result"] == "pass" else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
