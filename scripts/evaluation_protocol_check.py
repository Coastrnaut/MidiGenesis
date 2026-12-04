#!/usr/bin/env python3
"""MG-315: offline checker for the Round 3 evaluation protocol and its filled records.

Usage: python -I scripts/evaluation_protocol_check.py [--root DIR]

Reads docs/lab/engineering/rounds/round3/evaluation/protocol.md, every docs/lab/engineering/rounds/round3/evaluation/records/*.md except README.md, and
docs/lab/engineering/research/register/. Rejects:
  * missing required sections, the evidence-status marker, walkthrough fields, record-form fields or owner decisions;
  * fewer than 6 owner walkthrough scripts, or any walkthrough not pending / not of class owner-walkthrough;
  * accessibility checks without a cited source (S410..S412), an allowed evidence class or a pending result,
    and missing coverage of keyboard, focus, Narrator and contrast;
  * wording that presents automation, scripted journeys or the owner walkthrough as participant/user research,
    outcome claims about users or participants, and participant counts (outside the `## Forbidden wording`
    section of the protocol; records have no exemption);
  * cited source IDs missing from the register or not informing MG-315;
  * records that are performed without Date, Source revision or Performer role, not performed without a reason,
    participant sessions without a consent record, an owner-walkthrough class with a non-owner performer, and
    personal identifiers (e-mail addresses, user-profile paths).
Exit 0 OK, 1 defects (one 'ERROR <file>: ...' line each), 2 unreadable input. No network, no subprocess, no writes.
"""
import argparse
import json
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from source_register import load_register  # noqa: E402

FEATURE = "MG-315"
PROTO = Path("docs/lab/engineering/rounds/round3/evaluation/protocol.md")
REC_DIR = Path("docs/lab/engineering/rounds/round3/evaluation/records")
REG = Path("docs/lab/engineering/research/register")
MIN_WALKTHROUGHS = 6
MIN_A11Y = 6
REQUIRED_SOURCES = ("S410", "S411", "S412", "S413")
A11Y_SOURCES = {"S410", "S411", "S412"}
SECTIONS = ("## Purpose and owner decision", "## Evidence classes", "## Owner walkthrough scripts", "## Record form",
            "## Optional consenting human session", "## Accessibility checks", "## Local instrumentation",
            "## Owner decisions", "## Forbidden wording", "## Limitations", "## Evidence status")
EXEMPT = "## Forbidden wording"
MARKER = "No participant study is required, and no human result in this protocol has been observed."
WALK_FIELDS = ("**Journey:**", "**Preconditions:**", "**Steps:**", "**Success criteria:**", "**Features:**",
               "**Evidence class:**", "**Status:**")
RECORD_FIELDS = ("Walkthrough", "Status", "Performer role", "Date", "Source revision", "Build", "Evidence class",
                 "Consent record", "Observations", "Issues", "Owner decisions")
CLASSES = {"automated", "scripted-measurement", "owner-walkthrough", "participant-session"}
A11Y_CLASSES = {"automated", "owner-walkthrough"}
A11Y_TOPICS = ("keyboard", "focus", "narrator", "contrast")
# Outcome claims about people that this project has no evidence for.
FORBIDDEN = ("users preferred", "participants preferred", "users loved", "users found", "participants found",
             "participants rated", "users rated", "user testing showed", "user research shows", "user study showed",
             "validated with users", "usability confirmed", "proven usable", "our participants", "our users",
             "users told us", "we interviewed", "musicians told us", "statistically significant")
RESEARCH_TERMS = ("participant research", "participant study", "user research", "user study", "usability study",
                  "human-subject", "human subject")
SUBJECTS = ("owner walkthrough", "walkthrough", "automat", "scripted", "ctest", "self-test", "checker", "measurement")
NEG_RE = re.compile(r"\b(not|never|no|none|without|neither|nor|cannot)\b|n't|instead of|rather than", re.I)
COUNT_RE = re.compile(r"\b(\d+)\s+(participants|users|testers|musicians|people)\b", re.I)
N_RE = re.compile(r"\bn\s*=\s*(\d+)", re.I)
SRC_RE = re.compile(r"\bS(\d{3})\b")
MG_RE = re.compile(r"\bMG-\d{3}\b")
EMAIL_RE = re.compile(r"[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,}")
PROFILE_RE = re.compile(r"[A-Za-z]:[\\/]" + "[Uu]" + r"sers[\\/]|/" + "ho" + r"me/[a-z]|/" + "Us" + r"ers/[A-Za-z]")
DATE_RE = re.compile(r"^\d{4}-\d{2}-\d{2}$")
REV_RE = re.compile(r"^[0-9a-f]{7,40}$")
PERFORMER_RE = re.compile(r"^(owner|P\d+)$")
CONSENT_RE = re.compile(r"^C\d+$")


def sections(text):
    """Map '## ' heading -> body text."""
    out, cur = {}, None
    for ln in text.splitlines():
        if ln.startswith("## "):
            cur = ln.strip()
            out[cur] = []
            continue
        if cur is not None:
            out[cur].append(ln)
    return {k: "\n".join(v) for k, v in out.items()}


def strip_exempt(text):
    lines, out, skip = text.splitlines(), [], False
    for ln in lines:
        if ln.startswith("## "):
            skip = ln.strip() == EXEMPT
        if not skip:
            out.append(ln)
    return "\n".join(out)


def sentences(text):
    for ln in text.splitlines():
        for s in re.split(r"(?<=[.;:!?])\s+", ln):
            if s.strip():
                yield s


def wording_errors(text, where):
    errs = []
    for s in sentences(text):
        low = s.lower()
        for p in FORBIDDEN:
            if p in low:
                errs.append(f"ERROR {where}: forbidden claim '{p}' in: {s.strip()[:120]}")
        if any(t in low for t in RESEARCH_TERMS) and any(x in low for x in SUBJECTS) \
                and not NEG_RE.search(low):
            errs.append(f"ERROR {where}: presents automation or the owner walkthrough as participant research: "
                        f"{s.strip()[:120]}")
    return errs


def table_rows(body, first_cell_re):
    rows = []
    for ln in body.splitlines():
        if ln.startswith("|"):
            cells = [c.strip() for c in ln.strip().strip("|").split("|")]
            if cells and re.match(first_cell_re, cells[0]):
                rows.append(cells)
    return rows


def check_protocol(text, register):
    errs, where = [], str(PROTO).replace("\\", "/")
    secs = sections(text)
    for h in SECTIONS:
        if h not in secs:
            errs.append(f"ERROR {where}: missing section '{h}'")
    if MARKER not in secs.get("## Evidence status", ""):
        errs.append(f"ERROR {where}: Evidence status section lacks the marker sentence '{MARKER}'")

    # Owner walkthrough scripts
    body = secs.get("## Owner walkthrough scripts", "")
    walks = re.split(r"^### ", body, flags=re.M)[1:]
    walks = [w for w in walks if re.match(r"W\d+ ", w)]
    if len(walks) < MIN_WALKTHROUGHS:
        errs.append(f"ERROR {where}: {len(walks)} walkthrough scripts, at least {MIN_WALKTHROUGHS} required")
    for w in walks:
        wid = w.split()[0]
        for f in WALK_FIELDS:
            if f not in w:
                errs.append(f"ERROR {where}: walkthrough {wid} lacks field {f.strip('*:')} ")
        if not re.search(r"^\s*1\. ", w, flags=re.M):
            errs.append(f"ERROR {where}: walkthrough {wid} has no numbered steps")
        m = re.search(r"\*\*Status:\*\*\s*(\S+)", w)
        if m and m.group(1) != "pending":
            errs.append(f"ERROR {where}: walkthrough {wid} status must be pending in the protocol (got {m.group(1)})")
        m = re.search(r"\*\*Evidence class:\*\*\s*(\S+)", w)
        if m and m.group(1) != "owner-walkthrough":
            errs.append(f"ERROR {where}: walkthrough {wid} evidence class must be owner-walkthrough (got {m.group(1)})")
        m = re.search(r"\*\*Features:\*\*(.*)", w)
        if m and not MG_RE.search(m.group(1)):
            errs.append(f"ERROR {where}: walkthrough {wid} names no MG feature")

    # Record form template
    form = secs.get("## Record form", "")
    for f in RECORD_FIELDS:
        if not re.search(rf"^- {re.escape(f)}:", form, flags=re.M):
            errs.append(f"ERROR {where}: record form lacks field '{f}'")

    # Accessibility checks
    a11y = table_rows(secs.get("## Accessibility checks", ""), r"^A\d+$")
    if len(a11y) < MIN_A11Y:
        errs.append(f"ERROR {where}: {len(a11y)} accessibility checks, at least {MIN_A11Y} required")
    joined = " ".join(" ".join(r) for r in a11y).lower()
    for t in A11Y_TOPICS:
        if t not in joined:
            errs.append(f"ERROR {where}: accessibility checks do not cover '{t}'")
    for r in a11y:
        if len(r) < 7:
            errs.append(f"ERROR {where}: accessibility check {r[0]} needs 7 columns")
            continue
        if not (set(SRC_RE.findall(r[3])) and {f"S{x}" for x in SRC_RE.findall(r[3])} & A11Y_SOURCES):
            errs.append(f"ERROR {where}: accessibility check {r[0]} cites no source from S410..S412")
        if r[4] not in A11Y_CLASSES:
            errs.append(f"ERROR {where}: accessibility check {r[0]} has evidence class '{r[4]}' (allowed: automated, owner-walkthrough)")
        if not MG_RE.search(r[5]):
            errs.append(f"ERROR {where}: accessibility check {r[0]} names no owning MG feature")
        if r[6] != "pending":
            errs.append(f"ERROR {where}: accessibility check {r[0]} result must be pending in the protocol (got '{r[6]}')")

    # Owner decisions
    if not table_rows(secs.get("## Owner decisions", ""), r"^OD-E\d+$"):
        errs.append(f"ERROR {where}: no owner decision rows (OD-E<n>)")

    # Sources
    cited = {f"S{x}" for x in SRC_RE.findall(text)}
    for sid in REQUIRED_SOURCES:
        if sid not in cited:
            errs.append(f"ERROR {where}: required source {sid} not cited")
    for sid in sorted(cited):
        s = register.get(sid)
        if s is None:
            errs.append(f"ERROR {where}: cited source {sid} missing from {REG.as_posix()}")
        elif sid.startswith("S4") and FEATURE not in (s.get("informs") or []):
            errs.append(f"ERROR {where}: cited source {sid} does not list {FEATURE} in informs")

    # Wording (outside the exempt section)
    scan = strip_exempt(text)
    errs += wording_errors(scan, where)
    for s in sentences(scan):
        for m in list(COUNT_RE.finditer(s)) + list(N_RE.finditer(s)):
            n = int(m.group(1))
            low = s.lower()
            if n > 1 or (n == 1 and "owner" not in low):
                errs.append(f"ERROR {where}: participant count stated in the protocol: {s.strip()[:120]}")
    return errs, len(walks), len(a11y)


def parse_record(text):
    fields = {}
    for ln in text.splitlines():
        m = re.match(r"^- ([A-Za-z ]+):\s*(.*)$", ln)
        if m and m.group(1) in RECORD_FIELDS:
            fields[m.group(1)] = m.group(2).strip()
    return fields


def check_record(path, text):
    where = path.as_posix()
    errs = []
    f = parse_record(text)
    for k in RECORD_FIELDS:
        if k not in f:
            errs.append(f"ERROR {where}: record lacks field '{k}'")
    status = f.get("Status", "")
    perf = f.get("Performer role", "")
    cls = f.get("Evidence class", "")
    if status == "performed":
        if not DATE_RE.match(f.get("Date", "")):
            errs.append(f"ERROR {where}: performed record needs Date YYYY-MM-DD")
        if not REV_RE.match(f.get("Source revision", "")):
            errs.append(f"ERROR {where}: performed record needs Source revision (7-40 hex)")
        if not PERFORMER_RE.match(perf):
            errs.append(f"ERROR {where}: performed record needs Performer role 'owner' or a pseudonym P<n>")
    elif status.startswith("not performed"):
        if not re.match(r"^not performed \(.+\)$", status):
            errs.append(f"ERROR {where}: 'not performed' needs a reason in parentheses")
    elif status != "pending":
        errs.append(f"ERROR {where}: Status must be pending, performed or not performed (reason)")
    if cls and cls not in CLASSES:
        errs.append(f"ERROR {where}: unknown evidence class '{cls}'")
    if (cls == "participant-session" or re.match(r"^P\d+$", perf)) and not CONSENT_RE.match(f.get("Consent record", "")):
        errs.append(f"ERROR {where}: participant session without a Consent record C<n>")
    if cls == "owner-walkthrough" and perf and perf != "owner":
        errs.append(f"ERROR {where}: evidence class owner-walkthrough requires Performer role owner (got '{perf}')")
    if EMAIL_RE.search(text):
        errs.append(f"ERROR {where}: e-mail address in a record (use a role or pseudonym)")
    if PROFILE_RE.search(text):
        errs.append(f"ERROR {where}: user profile path in a record")
    errs += wording_errors(text, where)
    return errs


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--root", type=Path, default=Path(__file__).resolve().parent.parent)
    a = ap.parse_args(argv)
    try:
        text = (a.root / PROTO).read_text(encoding="utf-8")
        reg = load_register(a.root / REG.parent)
    except (OSError, ValueError) as e:
        print(f"ERROR cannot read inputs: {e}")
        return 2
    register = {s.get("id"): s for s in reg.get("sources", []) if isinstance(s, dict)}
    errs, nw, na = check_protocol(text, register)
    records = []
    rec_dir = a.root / REC_DIR
    if rec_dir.is_dir():
        records = sorted(p for p in rec_dir.glob("*.md") if p.name != "README.md")
    for p in records:
        errs += check_record(p.relative_to(a.root), p.read_text(encoding="utf-8"))
    if errs:
        print("\n".join(errs))
        print(f"FAIL: {len(errs)} defect(s)")
        return 1
    print(f"evaluation protocol: OK ({nw} walkthroughs, {len(records)} records, {na} accessibility checks)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
