#!/usr/bin/env python3
"""MG-643 Round 5 handoff checker. Standard library only, offline, read-only.

Usage: python -I scripts/round5_handoff_check.py [--root DIR] [--ledger PATH] [--self-test]

Checks docs/lab/engineering/rounds/round5/handoff.md against the live ledger once the ledger declares Round 5 (`round5` block):
  R5H1 sections (Status, What changed in Round 5, Round 5 features, Owner holds, Known follow-ups, Resume, One-shot
       prompt for the next session, Future backlog); Status names the research preview, the release HOLD and a source
       revision (8+ hex characters)
  R5H2 the "## Round 5 features" table has every Round 5 ID (round5.baseline_count+1 .. +new_count) exactly once, no
       other ID, and every such ID is in the ledger
  R5H3 every status is one of ALLOWED
  R5H4 no fabricated claims: "pass" only when the ledger records pass; "pass", "merged, record pending" need the
       feature's specs/NNN-mg-NNN-* directory on the tree; a blocked or failed ledger record must be shown as
       "blocked" or "owner hold"
  R5H5 "## Owner holds" names OD-4, MG-642 with a USD amount on its line, MG-621, MG-609 and every owner check key of
       final_reconcile.ROUND5_OWNER_CHECKS
  R5H6 "## Resume" fenced block has every RESUME_COMMANDS entry; the one-shot prompt block names PROMPT_NAMES and
       carries no attribution text
  R5H7 every backticked repository path (docs/, scripts/, specs/, tests/, .autonomy/, .github/) exists
  R5H8 no e-mail address and no user-profile path
Rows behind the ledger (a recorded pass still shown otherwise, a "pending merge" feature whose spec directory is on the
tree) are 'info' lines, never errors: the lead keeps recording after the handoff is written.
Exit 0 OK, 1 violations ('ERROR R5H<n> ...' lines), 2 missing or unreadable input. Never touches the network; never
edits the ledger.
"""
from __future__ import annotations

import argparse
import json
import re
import shutil
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "scripts"))
from final_reconcile import ROUND5_OWNER_CHECKS  # noqa: E402
from handoff_check import EMAIL, FENCE, PROFILE, section  # noqa: E402
from quality_gate import ATTRIBUTION  # noqa: E402

HANDOFF5 = "docs/lab/engineering/rounds/round5/handoff.md"
LEDGER = ".autonomy/ledger.json"
SECTIONS = ("## Status", "## What changed in Round 5", "## Round 5 features", "## Owner holds", "## Known follow-ups",
            "## Resume", "## One-shot prompt for the next session", "## Future backlog")
ALLOWED = ("pass", "merged, record pending", "pending merge", "owner hold", "blocked", "in progress")
NEEDS_SPEC = ("pass", "merged, record pending")
HOLD_NAMES = ("OD-4", "MG-642", "MG-621", "MG-609")
RESUME_COMMANDS = ("git pull --ff-only origin main", "python scripts/ledger.py validate",
                   "python -I scripts/final_reconcile.py verify", "python -I scripts/round5_handoff_check.py")
PROMPT_NAMES = ("CLAUDE.md", ".autonomy/ledger.json", "docs/lab/engineering/rounds/round5/round5-plan.md")
ROW_RE = re.compile(r"^\|\s*(MG-\d{3})\s*\|([^|]*)\|([^|]*)\|(.*)\|\s*$", re.M)
ID_IN_ROW = re.compile(r"^\|\s*(MG-\d{3})\s*\|", re.M)
PATH_RE = re.compile(r"`((?:docs|scripts|specs|tests|\.autonomy|\.github)/[^`\s*<>{}]+)`")
USD = re.compile(r"\d+(?:\.\d+)?\s*USD")


class Missing(Exception):
    pass


def spec_dir(root: Path, n: int) -> bool:
    d = root / "specs"
    return d.is_dir() and any(p.is_dir() for p in d.glob(f"{n:03d}-mg-{n:03d}-*"))


def check(root: Path, ledger: Path | None = None) -> tuple[list[str], list[str], dict]:
    """Return (errors, info, counts)."""
    errs: list[str] = []
    info: list[str] = []
    lp = Path(ledger) if ledger else root / LEDGER
    if not lp.is_file():
        raise Missing(LEDGER)
    try:
        data = json.loads(lp.read_text(encoding="utf-8"))
        feats = data["features"]
    except (ValueError, KeyError) as e:
        raise Missing(f"{LEDGER} unreadable: {e}")
    r5 = data.get("round5")
    if not (isinstance(r5, dict) and isinstance(r5.get("baseline_count"), int)
            and isinstance(r5.get("new_count"), int)):
        return [], [], {"skipped": True}
    first, last = r5["baseline_count"] + 1, r5["baseline_count"] + r5["new_count"]
    span = [f"MG-{n:03d}" for n in range(first, last + 1)]
    by_id = {str(f.get("id")): f for f in feats if isinstance(f, dict)}
    hp = root / HANDOFF5
    if not hp.is_file():
        errs.append(f"ERROR R5H1 {HANDOFF5} missing while the ledger declares Round 5")
        return errs, info, {}
    text = hp.read_text(encoding="utf-8")
    secs = {h: section(text, h) for h in SECTIONS}
    for h, body in secs.items():
        if body is None:
            errs.append(f"ERROR R5H1 {HANDOFF5}: missing section '{h}'")
    st = secs["## Status"] or ""
    if not re.search(r"research preview", st, re.I):
        errs.append("ERROR R5H1 status does not state the research preview")
    if "HOLD" not in st:
        errs.append("ERROR R5H1 status does not state the release HOLD")
    if not re.search(r"\b[0-9a-f]{8,40}\b", st):
        errs.append("ERROR R5H1 status names no source revision")

    # R5H2..R5H4: the features table against the ledger and the tree
    table = secs["## Round 5 features"] or ""
    rows = {}
    for fid in ID_IN_ROW.findall(table):
        if fid in rows:
            errs.append(f"ERROR R5H2 {fid} appears more than once in the Round 5 features table")
        rows.setdefault(fid, None)
    for m in ROW_RE.finditer(table):
        if rows.get(m.group(1)) is None:
            rows[m.group(1)] = m.group(3).strip()
    for fid in rows:
        if fid not in span:
            errs.append(f"ERROR R5H2 {fid} is not a Round 5 ID ({span[0]}..{span[-1]})")
    counts: dict[str, int] = {"IDs": 0}
    for fid in span:
        if fid not in by_id:
            errs.append(f"ERROR R5H2 {fid} is not in the ledger although the ledger declares Round 5")
        if fid not in rows:
            errs.append(f"ERROR R5H2 {fid} has no row in the Round 5 features table")
            continue
        counts["IDs"] += 1
        status = rows[fid]
        if status not in ALLOWED:
            errs.append(f"ERROR R5H3 {fid} status '{status}' is not one of: {', '.join(ALLOWED)}")
            continue
        counts[status] = counts.get(status, 0) + 1
        state = str((by_id.get(fid) or {}).get("state"))
        has_spec = spec_dir(root, int(fid[3:]))
        if status == "pass" and state != "pass":
            errs.append(f"ERROR R5H4 {fid} claims pass but the ledger state is {state}")
        if status in NEEDS_SPEC and not has_spec:
            errs.append(f"ERROR R5H4 {fid} claims '{status}' but no specs/{fid[3:]}-mg-{fid[3:]}-* directory is on "
                        "this tree")
        if state in ("blocked", "failed") and status not in ("blocked", "owner hold"):
            errs.append(f"ERROR R5H4 {fid} is {state} in the ledger but the handoff says '{status}'")
        if state == "pass" and status != "pass":
            info.append(f"info: {fid} has passed in the ledger since the handoff was written (handoff: '{status}')")
        if status == "pending merge" and has_spec:
            info.append(f"info: {fid} has a spec directory on this tree now (handoff: 'pending merge'); merged since?")

    # R5H5 owner holds
    holds = secs["## Owner holds"] or ""
    for n in HOLD_NAMES:
        if n not in holds:
            errs.append(f"ERROR R5H5 '## Owner holds' does not name {n}")
    if "MG-642" in holds and not any("MG-642" in ln and USD.search(ln) for ln in holds.splitlines()):
        errs.append("ERROR R5H5 the MG-642 owner-hold line states no USD spend cap")
    for key, *_ in ROUND5_OWNER_CHECKS:
        if key not in holds:
            errs.append(f"ERROR R5H5 owner check {key} is not listed under '## Owner holds'")

    # R5H6 resume and one-shot prompt
    resume = "\n".join(FENCE.findall(secs["## Resume"] or ""))
    for c in RESUME_COMMANDS:
        if c not in resume:
            errs.append(f"ERROR R5H6 resume block lacks '{c}'")
    prompt = "\n".join(FENCE.findall(secs["## One-shot prompt for the next session"] or ""))
    if not prompt.strip():
        errs.append("ERROR R5H6 no fenced one-shot prompt")
    else:
        for n in PROMPT_NAMES:
            if n not in prompt:
                errs.append(f"ERROR R5H6 one-shot prompt does not name {n}")
    if any(rx.search(prompt) for rx in ATTRIBUTION):
        errs.append("ERROR R5H6 one-shot prompt carries attribution text")

    # R5H7 cited paths, R5H8 privacy
    for p in sorted(set(PATH_RE.findall(text))):
        if not (root / p.rstrip("/.,;:")).exists():
            errs.append(f"ERROR R5H7 cited path {p} does not exist")
    for i, ln in enumerate(text.splitlines(), 1):
        if EMAIL.search(ln):
            errs.append(f"ERROR R5H8 {HANDOFF5}:{i} e-mail address")
        if PROFILE.search(ln):
            errs.append(f"ERROR R5H8 {HANDOFF5}:{i} user-profile path")
    return errs, info, counts


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--root", type=Path, default=ROOT)
    ap.add_argument("--ledger", type=Path, default=None)
    ap.add_argument("--self-test", action="store_true")
    a = ap.parse_args(argv)
    if a.self_test:
        return self_test()
    try:
        errs, info, counts = check(a.root.resolve(), a.ledger)
    except Missing as e:
        print(f"round5 handoff: missing input {e}")
        return 2
    for ln in info:
        print(ln)
    for ln in errs:
        print(ln)
    if errs:
        print(f"round5 handoff: {len(errs)} violation(s)")
        return 1
    if counts.get("skipped"):
        print("round5 handoff: OK (not checked: the ledger does not declare Round 5)")
    else:
        print("round5 handoff: OK (" + "; ".join(f"{k}: {v}" for k, v in counts.items()) + ")")
    return 0


# ---- self-test --------------------------------------------------------------------------------------------------
FIX_FIRST, FIX_NEW = 612, 32


def fixture_handoff(statuses: dict) -> str:
    rows = "\n".join(f"| MG-{n:03d} | Feature {n} | {statuses[n]} | summary {n} |"
                     for n in range(FIX_FIRST, FIX_FIRST + FIX_NEW))
    keys = "\n".join(f"| {k} | owner check |" for k, *_ in ROUND5_OWNER_CHECKS)
    return f"""# Round 5 handoff

## Status

- MidiGenesis is a research preview. Written on source revision `0123abcd`.
- Release: HOLD (OD-4).

## What changed in Round 5

- Songs and albums; see `docs/lab/engineering/rounds/round5/round5-plan.md`.

## Round 5 features

| ID | Name | Status | Summary |
|---|---|---|---|
{rows}

## Owner holds

| Item | Action |
|---|---|
| OD-4 | release hold |
| MG-642 | real run under the 91.711733 USD hard cap |
| MG-621 | held until the redesign is merged |
| MG-609 | visual review |
{keys}

## Known follow-ups

1. Something in `scripts/round5_handoff_check.py`.

## Resume

```powershell
{chr(10).join(RESUME_COMMANDS)}
```

## One-shot prompt for the next session

```text
Read CLAUDE.md, .autonomy/ledger.json and docs/lab/engineering/rounds/round5/round5-plan.md.
```

## Future backlog

1. Next round.
"""


def build_fixture(root: Path) -> None:
    feats = []
    statuses = {}
    for n in range(FIX_FIRST, FIX_FIRST + FIX_NEW):
        state = "pass" if n == FIX_FIRST else "pending"
        feats.append({"id": f"MG-{n:03d}", "name": f"Feature {n}", "state": state})
        statuses[n] = "pass" if n == FIX_FIRST else ("pending merge" if n == 633 else
                                                      ("owner hold" if n == 621 else
                                                       ("in progress" if n == 643 else "merged, record pending")))
        if n != 633:
            (root / "specs" / f"{n:03d}-mg-{n:03d}-feature").mkdir(parents=True, exist_ok=True)
    (root / ".autonomy").mkdir(parents=True, exist_ok=True)
    (root / LEDGER).write_text(json.dumps({"features": feats, "round5": {"baseline_count": FIX_FIRST - 1,
                                                                        "new_count": FIX_NEW}}), encoding="utf-8")
    for rel in ("docs/lab/engineering/rounds/round5/round5-plan.md", "scripts/round5_handoff_check.py"):
        (root / rel).parent.mkdir(parents=True, exist_ok=True)
        (root / rel).write_text("x\n", encoding="utf-8")
    (root / HANDOFF5).write_text(fixture_handoff(statuses), encoding="utf-8", newline="\n")


def self_test() -> int:
    def edit(root, old, new):
        p = root / HANDOFF5
        t = p.read_text(encoding="utf-8")
        assert old in t, old
        p.write_text(t.replace(old, new, 1), encoding="utf-8", newline="\n")

    def ledger(root, fn):
        p = root / LEDGER
        d = json.loads(p.read_text(encoding="utf-8"))
        fn(d)
        p.write_text(json.dumps(d), encoding="utf-8")

    def set_state(fid, state):
        return lambda d: next(f for f in d["features"] if f["id"] == fid).update(state=state)

    mail = "owner" + "@" + "example.invalid"
    profile = "C:" + "\\" + "Users" + "\\" + "someone"
    cases = [
        ("section missing", "R5H1", lambda r: edit(r, "## Known follow-ups", "## Follow-ups")),
        ("status without HOLD", "R5H1", lambda r: edit(r, "Release: HOLD (OD-4).", "Release: on ice.")),
        ("id dropped", "R5H2", lambda r: edit(r, "| MG-620 | Feature 620 | merged, record pending | summary 620 |\n", "")),
        ("id duplicated", "R5H2", lambda r: edit(r, "| MG-620 |", "| MG-619 |")),
        ("foreign id in table", "R5H2", lambda r: edit(r, "| MG-620 |", "| MG-700 |")),
        ("ledger lacks a Round 5 id", "R5H2",
         lambda r: ledger(r, lambda d: d.update(features=[f for f in d["features"] if f["id"] != "MG-630"]))),
        ("status outside the allowed set", "R5H3", lambda r: edit(r, "| merged, record pending | summary 615 |",
                                                                   "| done | summary 615 |")),
        ("pass claimed ahead of the ledger", "R5H4", lambda r: edit(r, "| merged, record pending | summary 615 |",
                                                                      "| pass | summary 615 |")),
        ("merged claimed without spec directory", "R5H4",
         lambda r: edit(r, "| pending merge | summary 633 |", "| merged, record pending | summary 633 |")),
        ("blocked ledger record hidden", "R5H4", lambda r: ledger(r, set_state("MG-616", "blocked"))),
        ("owner hold OD-4 dropped", "R5H5", lambda r: edit(r, "| OD-4 | release hold |\n", "")),
        ("MG-642 cap amount dropped", "R5H5", lambda r: edit(r, "91.711733 USD hard cap", "hard cap")),
        ("owner check key dropped", "R5H5", lambda r: edit(r, f"| {ROUND5_OWNER_CHECKS[1][0]} |", "| other |")),
        ("resume command dropped", "R5H6", lambda r: edit(r, "python -I scripts/round5_handoff_check.py\n", "")),
        ("prompt attribution", "R5H6", lambda r: edit(r, "docs/lab/engineering/rounds/round5/round5-plan.md.\n```",
                                                       "docs/lab/engineering/rounds/round5/round5-plan.md.\n" + "Co-" + "Authored-"
                                                       + "By: x\n```")),
        ("missing cited path", "R5H7", lambda r: edit(r, "`scripts/round5_handoff_check.py`", "`scripts/nope.py`")),
        ("e-mail address", "R5H8", lambda r: edit(r, "## Future backlog\n", f"## Future backlog\n\nWrite to {mail}.\n")),
        ("user-profile path", "R5H8", lambda r: edit(r, "## Future backlog\n",
                                                      f"## Future backlog\n\nSee {profile}\\notes.\n")),
    ]
    failures = 0
    base = Path(tempfile.mkdtemp(prefix="mg_r5_handoff_"))
    try:
        clean = base / "clean"
        build_fixture(clean)
        errs, info, _ = check(clean)
        if errs:
            print("selftest: clean fixture rejected:\n  " + "\n  ".join(errs))
            failures += 1
        for name, rule, mutate in cases:
            root = base / re.sub(r"\W+", "_", name)
            build_fixture(root)
            mutate(root)
            errs, _, _ = check(root)
            if not any(e.startswith(f"ERROR {rule} ") for e in errs):
                print(f"selftest: defect '{name}' not detected by {rule} (got: {errs[:3]})")
                failures += 1
        # information lines, never errors: the ledger moved ahead of the handoff
        root = base / "stale"
        build_fixture(root)
        ledger(root, set_state("MG-615", "pass"))
        (root / "specs" / "633-mg-633-feature").mkdir(parents=True)
        errs, info, _ = check(root)
        if errs or not any("MG-615" in i for i in info) or not any("MG-633" in i for i in info):
            print(f"selftest: stale rows not reported as info only (errors {errs[:3]}, info {info[:3]})")
            failures += 1
        # no Round 5 declaration: not checked, OK
        root = base / "pre"
        build_fixture(root)
        ledger(root, lambda d: d.pop("round5"))
        errs, _, counts = check(root)
        if errs or not counts.get("skipped"):
            print("selftest: a ledger without the round5 block must skip the check")
            failures += 1
    finally:
        shutil.rmtree(base, ignore_errors=True)
    if failures:
        print(f"round5 handoff selftest: {failures} failure(s)")
        return 1
    print(f"round5 handoff selftest: all {len(cases)} defects detected")
    return 0


if __name__ == "__main__":
    sys.exit(main())
