#!/usr/bin/env python3
"""MG-304..MG-308: offline checker for the Round 3 human-factors research notes (docs/lab/engineering/rounds/round3/research/*.md).

Usage: python -I scripts/round3_research_check.py [--feature MG-304|...|all] [--root DIR]

Common rules (every feature): the note exists; required sections are present; the Evidence status section carries
the marker sentence; no wording presents design intent as observed MidiGenesis user evidence; every cited S### exists
in docs/lab/engineering/research/register/; every cited Round 3 source (S310..S349) lists the feature in `informs` and carries the
Round 3 fields; every register source in S310..S349 that informs the feature is cited; every profile-required source
is cited. Each feature then has its own profile (traceability completeness).
Exit 0 all OK, 1 violations (one 'ERROR <feature> ...' line each), 2 unreadable input. Never touches the network.
"""
import argparse
import json
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from source_register import load_register  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
REGISTER = Path("docs/lab/engineering/research/register")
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


# ------------------------------------------------------------------------------------------- MG-305 profile
HEURISTICS = [f"H{i}" for i in range(1, 11)] + [f"C{i}" for i in range(1, 9)]
MG305_COV = ("ID", "Heuristic", "Findings", "Assessment")
MG305_COLS = ("ID", "Severity", "Heuristics", "Location", "Evidence", "Reproduction steps",
              "Frequency, impact, persistence", "Recommendation", "Features")
PATHLINE_RE = re.compile(r"^([A-Za-z0-9_.\-/]+):(\d+)$")


def verify_evidence(ctx, fid, cell):
    """Backticked path:line references must exist; every other backticked token must occur in a cited file."""
    toks = [t.strip() for t in TICK_RE.findall(cell or "")]
    texts, refs = [], 0
    for t in toks:
        m = PATHLINE_RE.match(t)
        if not m:
            continue
        refs += 1
        p = ctx.root / m.group(1)
        if not p.is_file():
            ctx.err(f"{fid}: evidence file {m.group(1)} does not exist")
            continue
        body = p.read_text(encoding="utf-8", errors="replace")
        n = body.count("\n") + (0 if body.endswith("\n") else 1)
        if not 1 <= int(m.group(2)) <= n:
            ctx.err(f"{fid}: evidence line {m.group(2)} beyond {m.group(1)} ({n} lines)")
        texts.append(body)
    if refs == 0:
        ctx.err(f"{fid}: evidence needs at least one backticked path:line reference")
    for t in toks:
        if PATHLINE_RE.match(t) or "/" in t:
            continue
        if texts and not any(t in body for body in texts):
            ctx.err(f"{fid}: identifier '{t}' not found in the cited files")


def profile_mg305(ctx):
    method = section(ctx.text, "## Method") or ""
    if "one evaluator" not in method.lower():
        ctx.err("Method must disclose the evaluator count ('one evaluator')")
    if not re.search(r"\b[0-9a-f]{7,40}\b", method):
        ctx.err("Method must record the reviewed revision (commit id)")
    h = "## Findings"
    header, rows = table(ctx.text, h)
    findings = {}
    if expect_header(ctx, h, header, MG305_COLS):
        prev = 5
        for r in rows:
            if "__malformed__" in r:
                ctx.err(f"{h}: malformed row '{r['__malformed__'][:60]}'")
                continue
            fid = r["ID"]
            if not re.fullmatch(r"F\d{2}", fid) or fid in findings:
                ctx.err(f"{h}: bad or duplicate finding id '{fid}'")
                continue
            nonempty_cells(ctx, fid, r, MG305_COLS)
            sev = r["Severity"]
            if not re.fullmatch(r"[1-4]", sev):
                ctx.err(f"{fid}: severity '{sev}' must be 1-4")
                sev = "0"
            elif int(sev) > prev:
                ctx.err(f"{fid}: findings not sorted by severity (highest first)")
            prev = min(prev, int(sev)) if sev != "0" else prev
            hs = re.findall(r"\b([HC]\d{1,2})\b", r["Heuristics"])
            if not hs or any(x not in HEURISTICS for x in hs):
                ctx.err(f"{fid}: heuristics '{r['Heuristics']}' must name H1-H10 or C1-C8")
            findings[fid] = set(hs)
            verify_evidence(ctx, fid, r["Evidence"])
            steps = r["Reproduction steps"]
            if not (re.search(r"(^|\s)1\.\s", steps) and re.search(r"\s2\.\s", steps)):
                ctx.err(f"{fid}: reproduction steps need numbered steps '1.' and '2.'")
            check_feature_cell(ctx, f"{fid} Features", r["Features"])
    if not findings:
        ctx.err(f"{h}: no findings")
    h = "## Heuristic coverage"
    header, rows = table(ctx.text, h)
    seen = {}
    if expect_header(ctx, h, header, MG305_COV):
        for r in rows:
            if "__malformed__" in r or r["ID"] not in HEURISTICS or r["ID"] in seen:
                ctx.err(f"{h}: bad or duplicate row '{r.get('ID', r.get('__malformed__', ''))[:40]}'")
                continue
            seen[r["ID"]] = r
            nonempty_cells(ctx, r["ID"], r, MG305_COV)
            listed = set(re.findall(r"\bF\d{2}\b", r["Findings"]))
            for f in listed - set(findings):
                ctx.err(f"coverage row {r['ID']}: unknown finding {f}")
            expected = {f for f, hs in findings.items() if r["ID"] in hs}
            if listed != expected:
                ctx.err(f"coverage row {r['ID']}: findings {sorted(listed)} != findings naming it {sorted(expected)}")
            if not listed and r["Findings"].strip().lower() != "none":
                ctx.err(f"coverage row {r['ID']}: write 'none' when no finding applies")
    for x in HEURISTICS:
        if x not in seen:
            ctx.err(f"coverage row {x} missing")
    return f"{len(findings)} findings, {len(seen)}/18 heuristics assessed"


# ------------------------------------------------------------------------------------------- MG-306 profile
DAWS = {"Ableton Live 12": ("S320",), "Cubase Pro 16": ("S321",), "Bitwig Studio": ("S323", "S324"),
        "FL Studio": ("S325",), "Logic Pro": ("S322",)}
MG306_COLS = ("Convention",) + tuple(DAWS) + ("MidiGenesis decision", "Sources", "Features")
MG306_ALT = ("ID", "Option", "Description", "Benefits", "Costs", "Decision")
ALT_DECISIONS = ("adopt", "adopt as option", "reject", "defer")
NO_COPY = "No vendor screenshots, icons, artwork, manual text or code are reproduced in this note."


def profile_mg306(ctx):
    if NO_COPY not in (section(ctx.text, "## Assets and copying") or ""):
        ctx.err("Assets and copying section lacks the no-copy statement")
    by_id = {s.get("id"): s for s in ctx.register.get("sources", []) if isinstance(s, dict)}
    biblio = {sid for sid, s in by_id.items() if s.get("verification_level") == "bibliographic record"}
    for ln in ctx.text.splitlines():
        for sid in sorted(set(f"S{n}" for n in SRC_RE.findall(ln)) & biblio):
            if "unverified" not in ln.lower():
                ctx.err(f"{sid} is a bibliographic-record source; mark the line 'unverified': '{ln.strip()[:60]}'")
    h = "## Convention comparison"
    header, rows = table(ctx.text, h)
    n = 0
    if expect_header(ctx, h, header, MG306_COLS):
        for r in rows:
            if "__malformed__" in r:
                ctx.err(f"{h}: malformed row '{r['__malformed__'][:60]}'")
                continue
            n += 1
            nonempty_cells(ctx, r["Convention"] or f"row {n}", r, MG306_COLS)
            if not SRC_RE.search(r["Sources"]):
                ctx.err(f"row {r['Convention']}: Sources must cite registered source ids")
            check_feature_cell(ctx, f"row {r['Convention']} Features", r["Features"])
        if n < 8:
            ctx.err(f"{h}: {n} conventions; at least 8 conventions required")
    cited = {f"S{x}" for x in SRC_RE.findall(ctx.text)}
    verified = [d for d, sids in DAWS.items()
                if any(s in cited and s in by_id and s not in biblio for s in sids)]
    if len(verified) < 4:
        ctx.err(f"only {len(verified)} DAWs backed by verified sources; at least 4 required")
    h = "## Alternatives"
    header, rows = table(ctx.text, h)
    alts = 0
    if expect_header(ctx, h, header, MG306_ALT):
        for r in rows:
            if "__malformed__" in r:
                ctx.err(f"{h}: malformed row")
                continue
            alts += 1
            nonempty_cells(ctx, r["ID"], r, MG306_ALT)
            if r["Decision"] not in ALT_DECISIONS:
                ctx.err(f"{r['ID']}: decision '{r['Decision']}' not in {ALT_DECISIONS}")
        if alts < 4:
            ctx.err(f"{h}: at least 4 alternatives required")
    return f"{n} conventions, {len(verified)} verified DAWs, {alts} alternatives"


# ------------------------------------------------------------------------------------------- MG-307 profile
MG307_COLS = ("Source", "Study", "Method", "Sample", "Verification", "Key findings", "Limits", "Design implications",
              "Features")
MG307_THEMES = ("Theme", "Studies", "Decision", "Features")


def profile_mg307(ctx):
    by_id = {s.get("id"): s for s in ctx.register.get("sources", []) if isinstance(s, dict)}
    h = "## Studies"
    header, rows = table(ctx.text, h)
    studies, full = set(), 0
    if expect_header(ctx, h, header, MG307_COLS):
        for r in rows:
            if "__malformed__" in r:
                ctx.err(f"{h}: malformed row")
                continue
            sid = r["Source"]
            if not re.fullmatch(r"S\d{3}", sid) or sid not in by_id or sid in studies:
                ctx.err(f"{h}: bad, unknown or duplicate source '{sid}'")
                continue
            studies.add(sid)
            nonempty_cells(ctx, sid, r, MG307_COLS)
            want = by_id[sid].get("verification_level")
            if r["Verification"] != want:
                ctx.err(f"{sid}: verification '{r['Verification']}' != register '{want}'")
            if want == "bibliographic record":
                ctx.err(f"{sid}: a bibliographic-only record cannot count as a reviewed primary study")
            full += want == "full text"
            check_feature_cell(ctx, f"{sid} Features", r["Features"])
        if len(studies) < 5:
            ctx.err(f"{h}: {len(studies)} studies; at least 5 primary studies required")
        if full < 2:
            ctx.err(f"{h}: {full} full-text studies; at least 2 required")
    h = "## Synthesis"
    header, rows = table(ctx.text, h)
    themes = 0
    if expect_header(ctx, h, header, MG307_THEMES):
        for r in rows:
            if "__malformed__" in r:
                ctx.err(f"{h}: malformed row")
                continue
            themes += 1
            nonempty_cells(ctx, r["Theme"] or f"theme {themes}", r, MG307_THEMES)
            ids = set(f"S{n}" for n in SRC_RE.findall(r["Studies"]))
            if len(ids & studies) < 2:
                ctx.err(f"theme '{r['Theme']}' needs at least 2 studies from the study table")
            check_feature_cell(ctx, f"theme '{r['Theme']}' Features", r["Features"])
        if themes < 4:
            ctx.err(f"{h}: at least 4 themes required")
    return f"{len(studies)} primary studies, {full} full text, {themes} themes"


# ------------------------------------------------------------------------------------------- MG-308 profile
MG308_CHECK = ("ID", "Requirement", "Reference", "Measurable criterion", "Qt mapping", "Test", "Features")
MG308_CONTRAST = ("ID", "Context", "Foreground", "Background", "Ratio", "Target", "Result", "Colour source")
WCAG_REQUIRED = ("1.1.1", "1.3.1", "1.4.1", "1.4.3", "1.4.11", "2.1.1", "2.1.2", "2.1.4", "2.2.2", "2.4.3", "2.4.7",
                 "2.4.11", "2.5.7", "2.5.8", "3.3.1", "4.1.2", "4.1.3")
PLATFORM_REQUIRED = ("S339", "S341", "S342")  # reduced motion/contrast hints, Narrator smoke, Windows high contrast
HEX_RE = re.compile(r"^#([0-9A-Fa-f]{6})$")
SC_RE = re.compile(r"\b(\d\.\d\.\d{1,2})\b")
KEYS = ("Tab", "Enter", "Esc", "Space", "arrow", "Shift", "Ctrl", "Alt", "F6", "Delete")


def _lin(c):
    c = c / 255.0
    return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4


def relative_luminance(hexcolor):
    """WCAG 2.2 relative luminance of an sRGB colour given as RRGGBB."""
    r, g, b = (int(hexcolor[i:i + 2], 16) for i in (0, 2, 4))
    return 0.2126 * _lin(r) + 0.7152 * _lin(g) + 0.0722 * _lin(b)


def contrast_ratio(a, b):
    la, lb = sorted((relative_luminance(a), relative_luminance(b)), reverse=True)
    return (la + 0.05) / (lb + 0.05)


def profile_mg308(ctx):
    h = "## Desktop checklist"
    header, rows = table(ctx.text, h)
    items, covered, refs = 0, set(), set()
    if expect_header(ctx, h, header, MG308_CHECK):
        for r in rows:
            if "__malformed__" in r:
                ctx.err(f"{h}: malformed row")
                continue
            iid = r["ID"]
            if not re.fullmatch(r"A11Y-\d{2}", iid):
                ctx.err(f"{h}: bad item id '{iid}'")
                continue
            items += 1
            nonempty_cells(ctx, iid, r, MG308_CHECK)
            covered |= set(SC_RE.findall(r["Reference"]))
            refs |= {f"S{n}" for n in SRC_RE.findall(r["Reference"])}
            crit = r["Measurable criterion"]
            if not (re.search(r"\d", crit) or any(k.lower() in crit.lower() for k in KEYS)
                    or re.search(r"\b(Name|Role|ControlType|Value|State)\b", crit)):
                ctx.err(f"{iid}: measurable criterion needs a number, key name or named property")
            if not re.match(r"^(Automated|Manual):", r["Test"]):
                ctx.err(f"{iid}: Test must start with 'Automated:' or 'Manual:'")
            check_feature_cell(ctx, f"{iid} Features", r["Features"])
        if items < 20:
            ctx.err(f"{h}: {items} items; at least 20 required")
        for sc in WCAG_REQUIRED:
            if sc not in covered:
                ctx.err(f"{h}: WCAG criterion {sc} not covered by any item")
        for sid in PLATFORM_REQUIRED:
            if sid not in refs:
                ctx.err(f"{h}: platform source {sid} not referenced by any item")
    h = "## Contrast measurements"
    header, rows = table(ctx.text, h)
    n = 0
    if expect_header(ctx, h, header, MG308_CONTRAST):
        for r in rows:
            if "__malformed__" in r:
                ctx.err(f"{h}: malformed row")
                continue
            cid = r["ID"]
            n += 1
            nonempty_cells(ctx, cid, r, MG308_CONTRAST)
            fg, bg = HEX_RE.match(r["Foreground"]), HEX_RE.match(r["Background"])
            ratio = re.fullmatch(r"(\d+\.\d\d):1", r["Ratio"])
            target = re.fullmatch(r"(\d+(?:\.\d)?):1", r["Target"])
            if not (fg and bg and ratio and target):
                ctx.err(f"{cid}: colours must be #RRGGBB, ratio N.NN:1 and target N:1")
                continue
            actual = contrast_ratio(fg.group(1), bg.group(1))
            if abs(actual - float(ratio.group(1))) > 0.01:
                ctx.err(f"{cid}: stated ratio {ratio.group(1)} != computed {actual:.2f}")
            want = "meets" if actual >= float(target.group(1)) else "below"
            if r["Result"] != want:
                ctx.err(f"{cid}: result '{r['Result']}' != '{want}'")
            verify_evidence(ctx, cid, r["Colour source"])
        if n < 6:
            ctx.err(f"{h}: at least 6 contrast rows required")
    return f"{items} checklist items, {len(covered & set(WCAG_REQUIRED))}/{len(WCAG_REQUIRED)} required criteria, {n} contrast rows recomputed"


FEATURES = {
    "MG-304": {"doc": "docs/lab/engineering/rounds/round3/research/human-ai-guidelines.md", "sources": ("S310", "S311"),
               "sections": ("## Traceability matrix", "## Trade-offs"), "profile": profile_mg304},
    "MG-305": {"doc": "docs/lab/engineering/rounds/round3/research/usability-heuristics.md", "sources": ("S313", "S315", "S316", "S317"),
               "sections": ("## Heuristic coverage", "## Findings", "## Positive observations"),
               "profile": profile_mg305},
    "MG-306": {"doc": "docs/lab/engineering/rounds/round3/research/daw-editing.md", "sources": ("S320", "S321", "S322", "S323", "S325"),
               "sections": ("## Convention comparison", "## Alternatives", "## Assets and copying"),
               "profile": profile_mg306},
    "MG-307": {"doc": "docs/lab/engineering/rounds/round3/research/music-co-creation.md",
               "sources": ("S326", "S327", "S328", "S329", "S330", "S331", "S332"),
               "sections": ("## Studies", "## Synthesis"), "profile": profile_mg307},
    "MG-308": {"doc": "docs/lab/engineering/rounds/round3/research/accessibility.md",
               "sources": ("S335", "S336", "S337", "S340", "S341", "S342"),
               "sections": ("## Desktop checklist", "## Contrast measurements"), "profile": profile_mg308},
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
        register = load_register(a.root / REGISTER.parent)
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
