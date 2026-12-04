#!/usr/bin/env python3
"""MG-317: offline structural check of the Round 3 workspace ADR (docs/lab/engineering/rounds/round3/adr/0001-workspace.md).

Usage: python -I scripts/workspace_adr_check.py [--adr PATH] [--sources PATH]
Contract: specs/317-mg-317-workspace-adr/contracts/adr-structure.md.
Exit 0 valid ("workspace_adr_check: OK ..."), 1 violations (one 'ERROR ...' line each), 2 unreadable file.
Standard library only; never touches the network.
"""
import argparse
import json
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from source_register import load_register  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_ADR = ROOT / "docs" / "lab" / "engineering" / "rounds" / "round3" / "adr" / "0001-workspace.md"
DEFAULT_SOURCES = ROOT / "docs" / "lab" / "engineering" / "research"

SECTIONS = ("Context", "Sequencing divergence", "Local availability", "Alternatives", "Decision",
            "Ownership of musical state", "Commit path", "Durability and backup",
            "Identity, hashing and authorization", "Consequences", "Sources")
OWNERS = ("StudioDocument", "composer session", "coordinator state", "workbench", "MGL editor", "CLI",
          "MCP workspace sessions", "library index")
PHRASES = ("no competing mutable score copies", "compare-and-commit", "detached", "never authorization",
           "VACUUM INTO", "3.37.0", "synchronous=FULL", "foreign_keys=ON", "workspace-enabled", "never credentials")
MIN_ALTERNATIVES = 3
MIN_CRITERIA = 8
MIN_AVAILABILITY = 4
SOURCE_RANGE = range(360, 380)
SRC_RE = re.compile(r"\bS(\d{3})\b")


def sections(text):
    """Map level-2 heading -> body text."""
    out, cur, buf = {}, None, []
    for line in text.splitlines():
        m = re.match(r"^## (.+?)\s*$", line)
        if m:
            if cur is not None:
                out[cur] = "\n".join(buf)
            cur, buf = m.group(1), []
        elif cur is not None:
            buf.append(line)
    if cur is not None:
        out[cur] = "\n".join(buf)
    return out


def table(body):
    """First Markdown table in body -> (header cells, data rows)."""
    rows = [l.strip() for l in body.splitlines() if l.strip().startswith("|")]
    if len(rows) < 2:
        return [], []
    cells = [[c.strip() for c in r.strip("|").split("|")] for r in rows]
    header, data = cells[0], [c for c in cells[2:] if not all(set(x) <= set("-: ") for x in c)]
    return header, data


def check(text, registered):
    errs = []
    head = text.splitlines()[:8]
    if not head or not re.match(r"^# ADR R3-0001: .+", head[0]):
        errs.append("ERROR header: first line must be '# ADR R3-0001: <title>'")
    if not any(re.match(r"^\*\*Status\*\*: (Proposed|Accepted)\b", l) for l in head):
        errs.append("ERROR header: missing '**Status**: Proposed|Accepted'")
    if not any(re.match(r"^\*\*Date\*\*: \d{4}-\d{2}-\d{2}\b", l) for l in head):
        errs.append("ERROR header: missing '**Date**: YYYY-MM-DD'")
    secs = sections(text)
    for s in SECTIONS:
        if s not in secs:
            errs.append(f"ERROR section: missing '## {s}'")
    n_dec = len(re.findall(r"^\*\*Decision\*\*:", text, flags=re.M))
    if n_dec != 1:
        errs.append(f"ERROR decision: expected exactly one '**Decision**:' line, found {n_dec}")
    else:
        line = re.search(r"^\*\*Decision\*\*:.*$", text, flags=re.M).group(0)
        for need in ("Qt Sql", "mg_workspace_qt"):
            if need not in line:
                errs.append(f"ERROR decision: decision line must name '{need}'")
    n_alt = n_crit = 0
    if "Alternatives" in secs:
        header, rows = table(secs["Alternatives"])
        n_alt, n_crit = len(rows), max(0, len(header) - 1)
        if n_alt < MIN_ALTERNATIVES:
            errs.append(f"ERROR alternatives: {n_alt} rows, at least {MIN_ALTERNATIVES} required")
        if n_crit < MIN_CRITERIA:
            errs.append(f"ERROR alternatives: {n_crit} criteria columns, at least {MIN_CRITERIA} required")
        for r in rows:
            if len(r) != len(header) or any(not c for c in r):
                errs.append(f"ERROR alternatives: row '{r[0] if r else '?'}' has empty or missing cells")
    n_av = 0
    if "Local availability" in secs:
        _, rows = table(secs["Local availability"])
        n_av = len(rows)
        if n_av < MIN_AVAILABILITY:
            errs.append(f"ERROR availability: {n_av} rows, at least {MIN_AVAILABILITY} required")
        if not any(re.search(r"absent|not downloaded", " ".join(r), re.I) for r in rows):
            errs.append("ERROR availability: no row records an absent / not downloaded candidate")
    n_own = 0
    if "Ownership of musical state" in secs:
        _, rows = table(secs["Ownership of musical state"])
        n_own = len(rows)
        firsts = " ".join(r[0] for r in rows if r)
        for o in OWNERS:
            if o.lower() not in firsts.lower():
                errs.append(f"ERROR ownership: no row for '{o}'")
    low = text.lower()
    for p in PHRASES:
        if p.lower() not in low:
            errs.append(f"ERROR rule: required statement '{p}' missing")
    div = secs.get("Sequencing divergence", "")
    for need in ("MG-302", "MG-316"):
        if need not in div:
            errs.append(f"ERROR divergence: section must mention {need}")
    cited = sorted({int(m) for m in SRC_RE.findall(text)})
    if not cited:
        errs.append("ERROR sources: no source IDs cited")
    for n in cited:
        sid = f"S{n:03d}"
        if n not in SOURCE_RANGE:
            errs.append(f"ERROR sources: {sid} outside the allotted range S360..S379")
        elif sid not in registered:
            errs.append(f"ERROR sources: {sid} not in the source register")
    return errs, (n_alt, n_crit, len(cited), n_own)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--adr", type=Path, default=DEFAULT_ADR)
    ap.add_argument("--sources", type=Path, default=DEFAULT_SOURCES)
    a = ap.parse_args(argv)
    try:
        text = a.adr.read_text(encoding="utf-8")
        registered = {s.get("id") for s in load_register(a.sources)["sources"]}
    except (OSError, ValueError, KeyError) as e:
        print(f"ERROR cannot read input: {e}")
        return 2
    errs, (n_alt, n_crit, n_src, n_own) = check(text, registered)
    if errs:
        print("\n".join(errs))
        print(f"FAIL: {len(errs)} violation(s)")
        return 1
    print(f"workspace_adr_check: OK ({n_alt} alternatives x {n_crit} criteria, {n_src} sources, {n_own} ownership rows)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
