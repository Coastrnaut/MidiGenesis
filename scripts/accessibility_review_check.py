#!/usr/bin/env python3
"""MG-540: offline checker for the owner Narrator and high-contrast walkthrough (accessibility review).

Usage: python -I scripts/accessibility_review_check.py [--root DIR]
       python -I scripts/accessibility_review_check.py --self-test

Reads docs/lab/engineering/rounds/round3/evaluation/accessibility-review.md and every docs/lab/engineering/rounds/round3/evaluation/records/NR*.md / HC*.md.
Rejects:
  * missing sections, scripts NR1..NR5 / HC1..HC3, script fields, or a script class other than owner-walkthrough;
  * a script status other than `pending`, `not performed (reason)` or `performed (see records/<ID>-YYYY-MM-DD.md)`,
    and a performed status whose record file is missing or invalid;
  * records without the MG-315 record fields, performed records without performer role (`owner`, or `P<n>` with
    consent `C<n>`), ISO date or hexadecimal source revision, a record whose Walkthrough differs from its file name;
  * compliance or verification claims and the MG-315 forbidden outcome wording, unless the sentence negates them or
    the text sits in the `## Forbidden claims` section;
  * fewer than 20 expected-announcement rows, an unknown shell or script id, a Narrator script without a row;
  * a limitations table without at least one row per category (automated-finding, platform, design);
  * automated-evidence rows not labelled automated; missing MG-315 links (W7, A3, A4, A5, A6, A8) or sources;
  * e-mail addresses or user-profile paths anywhere.
Exit 0 OK, 1 defects (one 'ERROR <file>: ...' line each), 2 unreadable input. No network, no subprocess.
The self-test copies the document into a temporary folder, plants one defect per class and requires each to fail.
"""
import argparse
import re
import shutil
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DOC = Path("docs/lab/engineering/rounds/round3/evaluation/accessibility-review.md")
REC_DIR = Path("docs/lab/engineering/rounds/round3/evaluation/records")
SCRIPTS = ("NR1", "NR2", "NR3", "NR4", "NR5", "HC1", "HC2", "HC3")
SECTIONS = ("## How to start", "## Narrator scripts", "## High-contrast scripts", "## Expected announcements",
            "## Automated evidence relied on", "## Record form", "## Remaining limitations", "## Forbidden claims",
            "## Evidence status")
EXEMPT = "## Forbidden claims"
MARKER = "No Narrator, high-contrast or human result in this document has been observed by anyone but its recorded performer."
FIELDS = ("**Preconditions:**", "**Steps:**", "**Expected:**", "**MG-315:**", "**Features:**", "**Evidence class:**",
          "**Status:**")
RECORD_FIELDS = ("Walkthrough", "Status", "Performer role", "Date", "Source revision", "Build", "Evidence class",
                 "Consent record", "Windows build", "Narrator version", "Steps performed", "Observations", "Issues",
                 "Owner decisions")
MG315 = ("W7", "A3", "A4", "A5", "A6", "A8")
SOURCES = ("S411", "S783", "S784")
SHELLS = {"studio2", "both"}
CATEGORIES = ("automated-finding", "platform", "design")
MIN_ROWS = 20
CLAIMS = (r"\bwcag(?:\s*2(?:\.\d)?)?[\s-]+(?:compliant|conformant|certified|compliance)\b", r"\bfully accessible\b",
          r"\baccessible to (?:all|everyone)\b", r"\bnarrator[\s-]+(?:verified|confirmed|approved|tested)\b",
          r"\bscreen[\s-]reader[\s-]+(?:verified|certified|approved)\b", r"\bpasses (?:wcag|accessibility)\b",
          r"\bconforms to wcag\b", r"\baccessibility (?:certified|guaranteed)\b", r"\bhigh[\s-]contrast (?:verified|confirmed)\b",
          r"\bowner (?:confirmed|verified) (?:that )?(?:narrator|high[\s-]contrast)\b")
FORBIDDEN = ("users preferred", "participants preferred", "users loved", "users found", "participants found",
             "participants rated", "users rated", "user testing showed", "user research shows", "user study showed",
             "validated with users", "usability confirmed", "proven usable", "our participants", "our users",
             "users told us", "we interviewed", "musicians told us", "statistically significant")
NEG_RE = re.compile(r"\b(not|never|no|none|without|neither|nor|cannot)\b|n't|instead of|rather than", re.I)
EMAIL_RE = re.compile(r"[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,}")
PROFILE_RE = re.compile(r"[A-Za-z]:[\\/]" + "[Uu]" + r"sers[\\/]|/" + "ho" + r"me/[a-z]|/" + "Us" + r"ers/[A-Za-z]")
DATE_RE = re.compile(r"^\d{4}-\d{2}-\d{2}$")
REV_RE = re.compile(r"^[0-9a-f]{7,40}$")
STATUS_RE = re.compile(r"^(pending|not performed \(.+\)|performed \(see records/((?:NR|HC)\d+-\d{4}-\d{2}-\d{2}\.md)\))$")
REC_NAME_RE = re.compile(r"^((?:NR|HC)\d+)-(\d{4}-\d{2}-\d{2})\.md$")


def sections(text):
    out, cur = {}, None
    for ln in text.splitlines():
        if ln.startswith("## "):
            cur = ln.strip()
            out[cur] = []
            continue
        if cur is not None:
            out[cur].append(ln)
    return {k: "\n".join(v) for k, v in out.items()}


def table_rows(body):
    rows = []
    for ln in body.splitlines():
        s = ln.strip()
        if not s.startswith("|") or set(s) <= set("|-: "):
            continue
        rows.append([c.strip() for c in s.strip("|").split("|")])
    return rows[1:] if rows else []  # drop the header


def scripts(text):
    """'### <ID> - title' blocks -> body."""
    out, cur = {}, None
    for ln in text.splitlines():
        m = re.match(r"^### ((?:NR|HC)\d+) - ", ln)
        if m:
            cur = m.group(1)
            out[cur] = []
            continue
        if ln.startswith("## ") or ln.startswith("### "):
            cur = None
            continue
        if cur is not None:
            out[cur].append(ln)
    return {k: "\n".join(v) for k, v in out.items()}


def field(body, name):
    for ln in body.splitlines():
        if ln.startswith(name):
            return ln[len(name):].strip()
    return None


def claims(name, text, exempt_section=None):
    errs = []
    secs = sections(text) if exempt_section else {}
    scan = text
    if exempt_section and exempt_section in secs:
        scan = text.replace(secs[exempt_section], "")
    for sentence in re.split(r"(?<=[.!?])\s+|\n", scan):
        low = sentence.lower()
        hits = [p for p in CLAIMS if re.search(p, low)] + [p for p in FORBIDDEN if p in low]
        if hits and not NEG_RE.search(sentence):
            errs.append(f"ERROR {name}: unsupported claim ({hits[0]}): {sentence.strip()[:100]}")
    return errs


def privacy(name, text):
    errs = []
    if EMAIL_RE.search(text):
        errs.append(f"ERROR {name}: e-mail address")
    if PROFILE_RE.search(text):
        errs.append(f"ERROR {name}: user-profile path")
    return errs


def record_fields(text):
    vals = {}
    for ln in text.splitlines():
        m = re.match(r"^\s*-\s*([A-Za-z0-9 ]+):\s*(.*)$", ln)
        if m:
            vals[m.group(1).strip()] = m.group(2).strip()
    return vals


def check_record(path):
    name = str(path.name)
    text = path.read_text(encoding="utf-8")
    errs = privacy(name, text) + claims(name, text)
    m = REC_NAME_RE.match(name)
    if not m:
        return errs + [f"ERROR {name}: record name must be <NR|HC><n>-YYYY-MM-DD.md"]
    vals = record_fields(text)
    for f in RECORD_FIELDS:
        if f not in vals:
            errs.append(f"ERROR {name}: record field '{f}' missing")
    if vals.get("Walkthrough") not in (None, m.group(1)):
        errs.append(f"ERROR {name}: Walkthrough '{vals.get('Walkthrough')}' differs from the file name")
    status = vals.get("Status", "")
    if status == "performed":
        role = vals.get("Performer role", "")
        if not re.match(r"^(owner|P\d+)$", role):
            errs.append(f"ERROR {name}: performed record needs Performer role owner or P<n>")
        if role.startswith("P") and not re.match(r"^C\d+$", vals.get("Consent record", "")):
            errs.append(f"ERROR {name}: P<n> performer needs Consent record C<n>")
        if not DATE_RE.match(vals.get("Date", "")) or vals.get("Date") != m.group(2):
            errs.append(f"ERROR {name}: performed record needs Date YYYY-MM-DD equal to the file name")
        if not REV_RE.match(vals.get("Source revision", "")):
            errs.append(f"ERROR {name}: performed record needs a hexadecimal Source revision")
        if vals.get("Evidence class") not in ("owner-walkthrough", "participant-session"):
            errs.append(f"ERROR {name}: evidence class must be owner-walkthrough or participant-session")
    elif not (status == "pending" or re.match(r"^not performed \(.+\)$", status)):
        errs.append(f"ERROR {name}: Status must be pending, performed or not performed (reason)")
    return errs


def check(root):
    doc = root / DOC
    try:
        text = doc.read_text(encoding="utf-8")
    except OSError as e:
        print(f"ERROR cannot read {DOC}: {e}")
        return None
    name = DOC.name
    errs = privacy(name, text) + claims(name, text, EXEMPT)
    secs = sections(text)
    for s in SECTIONS:
        if s not in secs:
            errs.append(f"ERROR {name}: section '{s}' missing")
    if MARKER not in text:
        errs.append(f"ERROR {name}: evidence-status marker missing")
    for ref in MG315 + SOURCES:
        if not re.search(r"\b" + ref + r"\b", text):
            errs.append(f"ERROR {name}: reference {ref} missing")
    blocks = scripts(text)
    rec_dir = root / REC_DIR
    for sid in SCRIPTS:
        body = blocks.get(sid)
        if body is None:
            errs.append(f"ERROR {name}: script {sid} missing")
            continue
        for f in FIELDS:
            if field(body, f) is None:
                errs.append(f"ERROR {name}: {sid} field {f} missing")
        if field(body, "**Evidence class:**") not in (None, "owner-walkthrough"):
            errs.append(f"ERROR {name}: {sid} evidence class must be owner-walkthrough")
        if sid.startswith("NR") and "Narrator" not in body:
            errs.append(f"ERROR {name}: {sid} does not mention Narrator")
        status = field(body, "**Status:**")
        if status is None:
            continue
        sm = STATUS_RE.match(status)
        if not sm:
            errs.append(f"ERROR {name}: {sid} status '{status}' not allowed")
        elif sm.group(2):
            rec = rec_dir / sm.group(2)
            if not sm.group(2).startswith(sid + "-"):
                errs.append(f"ERROR {name}: {sid} cites a record of another script")
            elif not rec.is_file():
                errs.append(f"ERROR {name}: {sid} is performed but {sm.group(2)} does not exist")
            elif record_fields(rec.read_text(encoding="utf-8")).get("Status") != "performed":
                errs.append(f"ERROR {name}: {sid} is performed but its record is not")
    rows = table_rows(secs.get("## Expected announcements", ""))
    if len(rows) < MIN_ROWS:
        errs.append(f"ERROR {name}: {len(rows)} expected-announcement rows, minimum {MIN_ROWS}")
    used = set()
    for r in rows:
        if len(r) != 5:
            errs.append(f"ERROR {name}: announcement row needs 5 cells: {' | '.join(r)[:80]}")
            continue
        if r[1] not in SHELLS:
            errs.append(f"ERROR {name}: announcement row {r[0]}: shell '{r[1]}' not in {sorted(SHELLS)}")
        for sid in re.split(r"[,\s]+", r[4]):
            if sid and sid not in SCRIPTS:
                errs.append(f"ERROR {name}: announcement row {r[0]}: unknown script '{sid}'")
            used.add(sid)
    for sid in SCRIPTS:
        if sid.startswith("NR") and sid not in used:
            errs.append(f"ERROR {name}: no expected announcement for {sid}")
    lim = table_rows(secs.get("## Remaining limitations", ""))
    cats = {r[1] for r in lim if len(r) >= 4}
    for c in CATEGORIES:
        if c not in cats:
            errs.append(f"ERROR {name}: no remaining limitation of category {c}")
    for r in table_rows(secs.get("## Automated evidence relied on", "")):
        if "automated" not in " ".join(r).lower():
            errs.append(f"ERROR {name}: automated-evidence row not labelled automated: {' | '.join(r)[:60]}")
    records = sorted(p for p in rec_dir.glob("*.md") if p.name.startswith(("NR", "HC"))) if rec_dir.is_dir() else []
    for p in records:
        errs += check_record(p)
    return errs, len(rows), len(lim), len(records)


def self_test():
    src = ROOT / DOC
    base = src.read_text(encoding="utf-8")
    good_record = ("- Walkthrough: NR1\n- Status: performed\n- Performer role: owner\n- Date: 2026-12-02\n"
                   "- Source revision: abcdef1\n- Build: Release\n- Evidence class: owner-walkthrough\n- Consent record:\n"
                   "- Windows build: 26100\n- Narrator version: built-in\n- Steps performed: 1-5\n- Observations: x\n"
                   "- Issues:\n- Owner decisions:\n")
    cases = {
        "performed without record": (base.replace("**Status:** pending", "**Status:** performed (see records/NR1-2026-12-02.md)", 1), {}),
        "record missing date": (base.replace("**Status:** pending", "**Status:** performed (see records/NR1-2026-12-02.md)", 1),
                                {"NR1-2026-12-02.md": good_record.replace("- Date: 2026-12-02\n", "- Date:\n")}),
        "record missing revision": (base, {"NR1-2026-12-02.md": good_record.replace("abcdef1", "")}),
        "participant without consent": (base, {"NR1-2026-12-02.md": good_record.replace("Performer role: owner", "Performer role: P1")}),
        "record wrong walkthrough": (base, {"NR1-2026-12-02.md": good_record.replace("Walkthrough: NR1", "Walkthrough: NR2")}),
        "compliance claim": (base + "\nThe studio is WCAG 2.2 compliant.\n", {}),
        "narrator verified claim": (base + "\nNarrator verified every control.\n", {}),
        "forbidden outcome wording": (base + "\nUsers preferred the new page.\n", {}),
        "status not allowed": (base.replace("**Status:** pending", "**Status:** pass", 1), {}),
        "script field missing": (base.replace("**Expected:**", "**Expect:**", 1), {}),
        "script missing": (base.replace("### HC3 - ", "### XX3 - ", 1), {}),
        "empty limitation category": (re.sub(r"^\| L\d+ \| design \|.*\n", "", base, flags=re.M), {}),
        "too few announcements": (re.sub(r"^\| `[A-Za-z]+` \| (?:studio2|both) \|.*\n", "", base, count=10, flags=re.M), {}),
        "e-mail address": (base + "\nContact: someone@example.com\n", {}),
        "profile path": (base + "\nRecord kept in C:" + "\\" + "Us" + "ers" + "\\" + "x\\notes.md\n", {}),
        "marker missing": (base.replace(MARKER, "Status unknown."), {}),
    }
    missed = []
    for label, (doc, recs) in cases.items():
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / DOC).parent.mkdir(parents=True)
            (root / DOC).write_text(doc, encoding="utf-8")
            (root / REC_DIR).mkdir(parents=True, exist_ok=True)
            for fn, body in recs.items():
                (root / REC_DIR / fn).write_text(body, encoding="utf-8")
            res = check(root)
            if res is None or not res[0]:
                missed.append(label)
    with tempfile.TemporaryDirectory() as td:  # the unchanged document passes in isolation
        root = Path(td)
        (root / DOC).parent.mkdir(parents=True)
        (root / DOC).write_text(base, encoding="utf-8")
        res = check(root)
        if res is None or res[0]:
            missed.append("clean copy rejected: " + "; ".join((res or [["unreadable"]])[0][:2]))
    if missed:
        for m in missed:
            print(f"ERROR selftest: not detected: {m}")
        return 1
    print(f"accessibility review selftest: all {len(cases)} defects detected")
    return 0


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", type=Path, default=ROOT)
    ap.add_argument("--self-test", action="store_true")
    a = ap.parse_args(argv)
    if a.self_test:
        return self_test()
    res = check(a.root)
    if res is None:
        return 2
    errs, rows, lims, recs = res
    for e in errs:
        print(e)
    if errs:
        return 1
    print(f"accessibility review: OK ({len(SCRIPTS)} scripts, {rows} expected announcements, {lims} limitations, {recs} records)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
