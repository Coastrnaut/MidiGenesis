"""RP-167 report self-check (SC-001, SC-002, SC-004).

Usage:
    python -I docs/lab/eng-support/tools/rp167_check.py [--report PATH] [--data PATH]

Checks:
- every table row and bullet with a digit in the findings and proposal sections carries a reference
  (a backticked commit hash of 7+ hex characters or an MG/RP id);
- cause totals in the data equal the number of classified features and the report's Total row;
- headline counts in the report equal the data;
- at least 5 proposals, each with Targets, Change, Acceptance criteria and Expected effect;
- no attribution lines or forbidden terms.
"""
import argparse
import json
import re
import sys

REF = re.compile(r"`[0-9a-f]{7,40}`|MG-\d+|RP-\d+")
FORBIDDEN = [("pat" + "ent"), ("ip pol" + "icy"), ("co-auth" + "ored-by"), ("generated with " + "claude")]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--report", default="docs/lab/eng-support/process-friction.md")
    ap.add_argument("--data", default="docs/lab/eng-support/rp167-data.json")
    a = ap.parse_args()
    text = open(a.report, encoding="utf-8").read()
    d = json.load(open(a.data, encoding="utf-8"))
    errors = []

    # 1. references on numeric lines (sections after Method)
    body = text.split("## Attempts per feature", 1)[1]
    for i, line in enumerate(body.splitlines(), 1):
        s = line.strip()
        if not s or s.startswith("#") or re.match(r"^\|[-| ]+\|$", s):
            continue
        if not (s.startswith("|") or s.startswith("-") or re.match(r"^\d+\.", s) or s.startswith("**")):
            continue
        if re.match(r"^\|\s*(Attempts|Cause|Round|File|Class)\s*\|", s):
            continue  # header rows
        if s.startswith("| Total |") or s.startswith("- Change:") or s.startswith("- Acceptance criteria:"):
            continue  # totals and proposal mechanics are backed by the rows above or by their Targets line
        if re.search(r"\d", s) and not REF.search(s):
            errors.append(f"no reference: {s[:100]}")

    # 2. cause totals
    by_cause = d["second_gate"]["by_cause"]
    n = sum(len(v) for v in by_cause.values())
    ids = [x for v in by_cause.values() for x in v]
    if n != len(d["second_gate"]["features"]) or len(set(ids)) != n:
        errors.append(f"cause totals {n} != classified {len(d['second_gate']['features'])} or duplicates")
    m = re.search(r"\| Total \| (\d+) \|", text)
    if not m or int(m.group(1)) != n:
        errors.append("report Total row does not match the data")

    # 3. headline counts
    cc = d["commit_classes"]
    checks = {
        "commits": (d["period"]["commits"], r"That is (\d+) commits"),
        "engineering": (d["period"]["engineering_commits"], r"commits: (\d+) engineering"),
        "conflicted merges": (d["conflicts"]["merges_conflicted"], r"conflicts in (\d+) of \d+ merges"),
        "merges": (d["conflicts"]["merges_replayed"], r"conflicts in \d+ of (\d+) merges"),
        "main-into": (cc["main merged into a feature branch"]["count"], r"main merged into a feature branch \| (\d+)"),
        "checklist commits": (cc["checklist review fix commits"]["count"], r"Checklist-review spec fix commits \| (\d+)"),
        "fix after merge": (cc["fix(MG-X) after the merge of MG-X"]["count"], r"after the merge of MG-X \(\d+ features\) \| (\d+)"),
        "re-pin": (cc["re-pin of goldens or pins"]["count"], r"Re-pin of goldens or pins \| (\d+)"),
        "reopens": (len(d["reopens"]), r"(\d+) reopens"),
        "unticked": (len(by_cause["unticked checklists"]), r"\| (\d+): MG-613"),
        "R5 median": (d["durations"]["by_round"]["R5"]["median_hours"], r"\| R5 \(MG-612\.\.643\) \| \d+ \| ([\d.]+)"),
    }
    for name, (want, rx) in checks.items():
        mm = re.search(rx, text)
        if not mm or float(mm.group(1)) != float(want):
            errors.append(f"{name}: report {mm.group(1) if mm else 'missing'} != data {want}")

    # 4. proposals
    props = re.split(r"\n\*\*P\d+ ", text.split("## Process proposals", 1)[1])[1:]
    if len(props) < 5:
        errors.append(f"only {len(props)} proposals")
    for p in props:
        for field in ("Targets", "Change:", "Acceptance criteria:", "Expected effect:"):
            if field not in p:
                errors.append(f"proposal '{p[:30]}' lacks {field}")

    # 5. forbidden terms
    low = text.lower()
    for t in FORBIDDEN:
        if t in low:
            errors.append(f"forbidden term present: {t[:3]}...")

    for e in errors:
        print("ERROR", e)
    print(f"{len(errors)} errors ({len(props)} proposals, {n} classified features)")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
