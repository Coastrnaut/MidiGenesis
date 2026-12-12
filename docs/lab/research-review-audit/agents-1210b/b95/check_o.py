"""Structure check for protocol O's process extracts (b95). Run with python -I.

aisong writes no cells.jsonl, so the analysis first builds two cells.jsonl-shaped extracts (README.md): f-rows.jsonl
(arm F, 40 rows from M3) and o-rows.jsonl (arms O and O-min, 80 rows in order-file order). This script checks their
structure only: fields and types, 20 briefs x seeds 4, 5 per arm, distinct (arm, brief, seed), distinct row numbers
1..80, opposite positions for O and O-min of a pair, rc present exactly on ran rows, missing reasons allowed for the
arm (a run-lock block is never one, rulings 77; "cap priority for O" only on O-min, rulings 61), final folders only.
It never counts or prints completion (outcome-blind).

Usage: python -I check_o.py --f F-ROWS.jsonl --o O-ROWS.jsonl
Exit: 0 pass, 1 structure failure, 2 usage error.
"""
import json
import sys

ARMS = ("F", "O", "O-min")
SEEDS = (4, 5)
BRIEFS = 20
FIELDS = {"arm": str, "brief": str, "seed": int, "state": str}
MISSING_OK = {
    "F": {"operational: billing refusal"},
    "O": {"cap stop", "lane-cap stop", "time stop", "not run (budget)", "all keys refused"},
    "O-min": {"cap stop", "lane-cap stop", "time stop", "not run (budget)", "all keys refused",
              "cap priority for O", "o-min closed: S2 unreadable"},
}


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


def check_fields(where, row, errors):
    """Every required field is present and has its type."""
    for name, kind in FIELDS.items():
        if name not in row:
            errors.append("%s: missing %s" % (where, name))
        elif not typed(row[name], kind):
            errors.append("%s: %s has the wrong type" % (where, name))


def check_ran(where, row, errors):
    """A row that ran needs its exit code, its final folder and (arms O and O-min) its billed cost."""
    if not typed(row.get("rc"), int):
        errors.append("%s: ran row needs an integer rc" % where)
    folder = row.get("folder")
    if not isinstance(folder, str) or not folder:
        errors.append("%s: ran row needs its final folder" % where)
    elif "-copy" in folder.lower():
        errors.append("%s: folder is a copy; use the final folder" % where)
    if not typed(row.get("billed_usd"), (int, float)) and row.get("arm") != "F":
        errors.append("%s: ran O/O-min row needs billed_usd (S2 - S)" % where)
    if row.get("missing_reason") is not None:
        errors.append("%s: ran row has a missing_reason" % where)


def check_missing(where, row, errors):
    """A missing row needs a reason that is allowed for its arm, and no exit code."""
    arm = row.get("arm")
    reason = str(row.get("missing_reason"))
    if "lock" in reason.lower() or "blocked" in reason.lower():
        errors.append("%s: a run-lock block is operational, never a missing row (rulings 77)" % where)
    elif reason not in MISSING_OK[arm]:
        errors.append("%s: missing_reason %r not allowed for %s" % (where, reason, arm))
    if row.get("rc") is not None:
        errors.append("%s: missing row has an rc" % where)


def check_row(where, row, arms, errors):
    """All rules that one row can break on its own."""
    check_fields(where, row, errors)
    arm = row.get("arm")
    if arm not in arms:
        errors.append("%s: arm %r not allowed here" % (where, arm))
        return
    if arm != "F":
        if not typed(row.get("row"), int):
            errors.append("%s: O/O-min row needs an integer order-file row" % where)
        if row.get("position") not in ("first", "second"):
            errors.append("%s: O/O-min row needs position first or second" % where)
    if row.get("seed") not in SEEDS:
        errors.append("%s: seed %r not 4 or 5" % (where, row.get("seed")))
    state = row.get("state")
    if state == "ran":
        check_ran(where, row, errors)
    elif state == "missing":
        check_missing(where, row, errors)
    else:
        errors.append("%s: state must be ran or missing" % where)


def read_paths(argv):
    """The two file paths from the command line, or None when the command is wrong."""
    paths = {}
    position = 0
    while position + 1 < len(argv) and argv[position] in ("--f", "--o"):
        paths[argv[position]] = argv[position + 1]
        position += 2
    if set(paths) != {"--f", "--o"} or position != len(argv):
        return None
    return paths


def load_cells(paths, errors):
    """Check each row of both files. Returns the rows by (arm, brief, seed) and the set of briefs of each arm."""
    cells = {}
    briefs = {}
    for flag, arms in (("--f", ("F",)), ("--o", ("O", "O-min"))):
        for line_number, row in read_jsonl(paths[flag], errors):
            where = "%s:%d" % (flag[2:], line_number)
            check_row(where, row, arms, errors)
            key = (row.get("arm"), row.get("brief"), row.get("seed"))
            if key in cells:
                errors.append("%s: duplicate (arm, brief, seed) %r" % (where, key))
            cells[key] = row
            briefs.setdefault(row.get("arm"), set()).add(row.get("brief"))
    return cells, briefs


def check_coverage(cells, briefs, errors):
    """Each arm has the same 20 briefs, each at both seeds."""
    for arm in ARMS:
        arm_briefs = briefs.get(arm, set())
        if len(arm_briefs) != BRIEFS:
            errors.append("%s: %d distinct briefs, expected %d" % (arm, len(arm_briefs), BRIEFS))
        for brief in arm_briefs:
            for seed in SEEDS:
                if (arm, brief, seed) not in cells:
                    errors.append("%s: no row for brief %s seed %d" % (arm, brief, seed))
    if briefs.get("F") != briefs.get("O") or briefs.get("O") != briefs.get("O-min"):
        errors.append("the three arms do not have the same brief set")


def check_row_numbers(cells, errors):
    """The O and O-min rows carry the order-file numbers 1 to 80, each once."""
    numbers = []
    for (arm, _, _), row in cells.items():
        if arm in ("O", "O-min") and typed(row.get("row"), int):
            numbers.append(row["row"])
    last = 2 * BRIEFS * len(SEEDS)
    if sorted(numbers) != list(range(1, last + 1)):
        errors.append("O/O-min row numbers are not exactly 1..%d" % last)


def check_pairs(cells, errors):
    """O and O-min of one brief and seed ran back to back, one first and one second."""
    for (arm, brief, seed), row in cells.items():
        other = cells.get(("O-min", brief, seed))
        if arm != "O" or other is None:
            continue
        both_numbered = typed(row.get("row"), int) and typed(other.get("row"), int)
        if {row.get("position"), other.get("position")} != {"first", "second"}:
            errors.append("pair %s s%d: O and O-min positions must be first and second" % (brief, seed))
        elif not both_numbered or abs(row["row"] - other["row"]) != 1:
            errors.append("pair %s s%d: O and O-min are not back to back" % (brief, seed))


def main(argv):
    paths = read_paths(argv)
    if paths is None:
        print(__doc__)
        return 2
    errors = []
    cells, briefs = load_cells(paths, errors)
    check_coverage(cells, briefs, errors)
    check_row_numbers(cells, errors)
    check_pairs(cells, errors)
    rows = {arm: 0 for arm in ARMS}
    missing = {arm: 0 for arm in ARMS}
    for (arm, _, _), row in cells.items():
        if arm in ARMS:
            rows[arm] += 1
            if row.get("state") == "missing":
                missing[arm] += 1
    report = {"rows": rows, "missing_rows": missing, "errors": errors, "result": "pass" if not errors else "fail"}
    print(json.dumps(report, indent=1))
    return 0 if not errors else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
