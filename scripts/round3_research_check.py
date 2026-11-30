#!/usr/bin/env python3
"""MG-304..MG-308: offline checker for the Round 3 human-factors research notes (docs/round3/research/*.md).

Usage: python -I scripts/round3_research_check.py [--feature MG-304|...|all] [--root DIR]

Common rules (every feature): the note exists; required sections are present; the Evidence status section carries
the marker sentence; no wording presents design intent as observed MidiGenesis user evidence; every cited S### exists
in docs/research/sources.json; every cited Round 3 source (S310..S349) lists the feature in `informs` and carries the
Round 3 fields; every register source in S310..S349 that informs the feature is cited; every profile-required source
is cited. Each feature then has its own profile (traceability completeness).
Exit 0 all OK, 1 violations (one 'ERROR <feature> ...' line each), 2 unreadable input. Never touches the network.
"""
import argparse
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
REGISTER = Path("docs/research/sources.json")
ROUND3_SRC = range(310, 350)
ROUND3_FEATURES = range(302, 582)
MARKER = "No statement in this note is observed MidiGenesis user evidence."
COMMON_SECTIONS = ("## Scope and non-goals", "## Sources", "## Method", "## Limitations", "## Evidence status")
ROUND3_FIELDS = ("locator", "claim", "method", "limitations", "decision", "alternatives", "test", "access_date",
                 "verification_level", "verified_via", "url")
# Phrases that would present design intent or automation as observed MidiGenesis user evidence.
FORBIDDEN = ("our users", "we observed", "users told us", "our participants", "our study", "user testing showed",
             "validated with users", "usability confirmed", "proven usable", "users preferred", "users loved",
             "in our user test", "we interviewed", "musicians told us")
SRC_RE = re.compile(r"\bS(\d{3})\b")
MG_RE = re.compile(r"\bMG-(\d{3})\b")
TICK_RE = re.compile(r"`([^`]+)`")


class Ctx:
    def __init__(self, fid, root, text, register):
        self.fid, self.root, self.text, self.register = fid, root, text, register
        self.errs = []

    def err(self, msg):
        self.errs.append(f"ERROR {self.fid} {msg}")


def section(text, heading):
    """Body of a '## ' section (until the next '## ' heading), or None."""
    lines = text.splitlines()
    out, inside = [], False
    for ln in lines:
        if ln.strip() == heading:
            inside = True
            continue
        if inside and ln.startswith("## "):
            break
        if inside:
            out.append(ln)
    return "\n".join(out) if inside else None


def split_row(line):
    cells = line.strip().strip("|").split("|")
    return [c.strip() for c in cells]


def table(text, heading):
    """First Markdown table inside a section: (header, rows as dicts). Missing -> (None, [])."""
    body = section(text, heading)
    if body is None:
        return None, []
    rows = [ln for ln in body.splitlines() if ln.strip().startswith("|")]
    if len(rows) < 2:
        return None, []
    header = split_row(rows[0])
    out = []
    for ln in rows[2:]:
        cells = split_row(ln)
        if len(cells) != len(header):
            out.append({"__malformed__": ln})
            continue
        out.append(dict(zip(header, cells)))
    return header, out


def feature_ids(cell):
    return [int(n) for n in MG_RE.findall(cell or "")]


def check_feature_cell(ctx, where, cell, minimum=1):
    ids = feature_ids(cell)
    if len(ids) < minimum:
        ctx.err(f"{where}: needs at least {minimum} feature id(s) MG-302..MG-581")
    for n in ids:
        if n not in ROUND3_FEATURES:
            ctx.err(f"{where}: feature MG-{n:03d} outside MG-302..MG-581")


def existing_paths(ctx, cell):
    found = []
    for tok in TICK_RE.findall(cell or ""):
        tok = tok.strip()
        if "/" in tok and " " not in tok and (ctx.root / tok).exists():
            found.append(tok)
    return found


def expect_header(ctx, heading, header, wanted):
    if header is None:
        ctx.err(f"{heading}: table missing")
        return False
    if header != list(wanted):
        ctx.err(f"{heading}: table header {header} != {list(wanted)}")
        return False
    return True


def nonempty_cells(ctx, rowname, row, cols):
    ok = True
    for c in cols:
        v = row.get(c, "")
        if not v or v in ("-", "TBD", "TODO", "?"):
            ctx.err(f"row {rowname}: column '{c}' empty")
            ok = False
    return ok


# ------------------------------------------------------------------------------------------- MG-304 profile
G_PHASE = {**{i: "Initially" for i in (1, 2)}, **{i: "During interaction" for i in range(3, 7)},
           **{i: "When wrong" for i in range(7, 12)}, **{i: "Over time" for i in range(12, 19)}}
MG304_COLS = ("ID", "Guideline", "Phase", "Requirement", "Non-goal or adaptation", "Failure case", "Test",
              "Features", "Status", "Sources")
STATUS = ("planned", "partially present (baseline)")


def profile_mg304(ctx):
    h = "## Traceability matrix"
    header, rows = table(ctx.text, h)
    if not expect_header(ctx, h, header, MG304_COLS):
        return "0/18 guidelines"
    seen = {}
    for r in rows:
        if "__malformed__" in r:
            ctx.err(f"{h}: malformed row '{r['__malformed__'][:60]}'")
            continue
        m = re.fullmatch(r"G(\d{1,2})", r["ID"])
        if not m or not 1 <= int(m.group(1)) <= 18:
            ctx.err(f"{h}: bad guideline id '{r['ID']}'")
            continue
        g = int(m.group(1))
        if g in seen:
            ctx.err(f"row G{g}: duplicate")
        seen[g] = r
        nonempty_cells(ctx, f"G{g}", r, MG304_COLS)
        if r["Phase"] != G_PHASE[g]:
            ctx.err(f"row G{g}: phase '{r['Phase']}' != '{G_PHASE[g]}'")
        if any("not applicable" in v.lower() for v in r.values()):
            ctx.err(f"row G{g}: 'not applicable' is not allowed; state an adaptation or non-goal")
        if not re.match(r"^(Automated|Owner walkthrough):", r["Test"]):
            ctx.err(f"row G{g}: Test must start with 'Automated:' or 'Owner walkthrough:'")
        check_feature_cell(ctx, f"row G{g} Features", r["Features"])
        if r["Status"] not in STATUS:
            ctx.err(f"row G{g}: status '{r['Status']}' not in {STATUS}")
        elif r["Status"] == STATUS[1] and not existing_paths(ctx, " ".join(r.values())):
            ctx.err(f"row G{g}: 'partially present (baseline)' needs an existing repository path in backticks")
        srcs = set(SRC_RE.findall(r["Sources"]))
        for need in ("310", "311"):
            if need not in srcs:
                ctx.err(f"row G{g}: Sources must cite S{need}")
    for g in range(1, 19):
        if g not in seen:
            ctx.err(f"row G{g}: guideline missing from traceability matrix")
    return f"{len(seen)}/18 guidelines traced"


FEATURES = {
    "MG-304": {"doc": "docs/round3/research/human-ai-guidelines.md", "sources": ("S310", "S311"),
               "sections": ("## Traceability matrix", "## Trade-offs"), "profile": profile_mg304},
}


def common(ctx, spec):
    for s in COMMON_SECTIONS + tuple(spec["sections"]):
        if section(ctx.text, s) is None:
            ctx.err(f"section '{s}' missing")
    ev = section(ctx.text, "## Evidence status") or ""
    if MARKER not in ev:
        ctx.err("Evidence status section lacks the marker sentence")
    low = ctx.text.lower()
    for p in FORBIDDEN:
        if p in low:
            ctx.err(f"observed-user-evidence wording '{p}' is not allowed")
    by_id = {s.get("id"): s for s in ctx.register.get("sources", []) if isinstance(s, dict)}
    cited = {f"S{n}" for n in SRC_RE.findall(ctx.text)}
    for sid in sorted(cited):
        s = by_id.get(sid)
        if s is None:
            ctx.err(f"cites unknown source {sid} (not in {REGISTER.as_posix()})")
            continue
        if int(sid[1:]) in ROUND3_SRC:
            if ctx.fid not in (s.get("informs") or []):
                ctx.err(f"source {sid} does not list {ctx.fid} in informs")
            for f in ROUND3_FIELDS:
                if not (isinstance(s.get(f), str) and s[f].strip()):
                    ctx.err(f"source {sid} lacks Round 3 field '{f}'")
    for sid, s in by_id.items():
        if isinstance(sid, str) and re.fullmatch(r"S\d{3}", sid) and int(sid[1:]) in ROUND3_SRC \
                and ctx.fid in (s.get("informs") or []) and sid not in cited:
            ctx.err(f"register source {sid} informs {ctx.fid} but the note never cites it")
    for need in spec["sources"]:
        if need not in cited:
            ctx.err(f"required source {need} not cited")
    return len(cited)


def run(fid, root, register):
    spec = FEATURES[fid]
    path = root / spec["doc"]
    try:
        text = path.read_text(encoding="utf-8")
    except OSError as e:
        return [f"ERROR {fid} cannot read {spec['doc']}: {e}"], None
    ctx = Ctx(fid, root, text, register)
    n = common(ctx, spec)
    summary = spec["profile"](ctx)
    return ctx.errs, f"{summary}, {n} sources cited"


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--feature", default="all")
    ap.add_argument("--root", type=Path, default=ROOT)
    a = ap.parse_args(argv)
    fids = sorted(FEATURES) if a.feature == "all" else [a.feature]
    for f in fids:
        if f not in FEATURES:
            print(f"ERROR unknown feature {f}; known: {', '.join(sorted(FEATURES))}")
            return 2
    try:
        register = json.loads((a.root / REGISTER).read_text(encoding="utf-8"))
    except (OSError, ValueError) as e:
        print(f"ERROR cannot read {REGISTER.as_posix()}: {e}")
        return 2
    errs, oks = [], []
    for f in fids:
        e, summary = run(f, a.root, register)
        if summary is None:
            print("\n".join(e))
            return 2
        errs += e
        if not e:
            oks.append(f"round3 research {f}: OK ({summary})")
    if errs:
        print("\n".join(errs))
        print(f"FAIL: {len(errs)} violation(s)")
        return 1
    print("\n".join(oks))
    return 0


if __name__ == "__main__":
    sys.exit(main())
