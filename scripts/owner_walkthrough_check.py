#!/usr/bin/env python3
"""MG-569: offline checker for the owner walkthrough checklist (personal audition and usability).

Usage: python -I scripts/owner_walkthrough_check.py [--root DIR]
       python -I scripts/owner_walkthrough_check.py --self-test

Reads docs/lab/engineering/rounds/round3/evaluation/owner-walkthrough.md and docs/lab/engineering/reports/owner-validation.md. Rejects:
  * a missing required section, part time estimate or the evidence-status marker sentence;
  * items whose ID does not match the part (AU, US, AC, HW), duplicate IDs, a missing expected item, empty "Do" or
    "Write down" cells, a reference without an existing file (Markdown link target or backticked repository path);
  * a status other than `pending`, `not performed (reason)` or `performed (see records/<file>)` naming an existing
    record file;
  * an owner feedback section without the no-feedback sentence and without valid rows, or a row without an ISO date
    or without a source (`records/<file>` that exists, or `owner message YYYY-MM-DD`), or with empty owner words;
  * participant-study and human-result wording (MG-315 list) outside `## Forbidden claims` unless negated;
  * e-mail addresses or user-profile paths; a Part D without a link to the owner validation guide (the guide itself is
    pinned by a recorded real-validation digest and is not edited).
Exit 0 OK ("owner_walkthrough_check: OK"), 1 defects (one 'ERROR ...' line each), 2 unreadable input. No network, no
subprocess; it never runs the owner scripts it references. The self-test plants one defect per class in a temporary
copy and requires each to be reported.
"""
import argparse
import re
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DOC = Path("docs/lab/engineering/rounds/round3/evaluation/owner-walkthrough.md")
GUIDE = Path("docs/lab/engineering/reports/owner-validation.md")
REC_DIR = Path("docs/lab/engineering/rounds/round3/evaluation/records")
PARTS = {"## Part A - Personal audition": ("AU", 5), "## Part B - Usability walkthrough": ("US", 6),
         "## Part C - Accessibility": ("AC", 4), "## Part D - Hardware and installation": ("HW", 3)}
SECTIONS = ("## Status", "## Before you start", *PARTS, "## Record form", "## Owner feedback", "## Forbidden claims",
            "## Evidence status")
EXEMPT = "## Forbidden claims"
MARKER = "No owner walkthrough, audition or feedback result is reported in this document."
NO_FEEDBACK = "No owner feedback has been given for Round 3 yet."
FORBIDDEN = (r"\busers preferred\b", r"\bparticipants preferred\b", r"\busers loved\b", r"\busers found\b",
             r"\bparticipants found\b", r"\bparticipants rated\b", r"\busers rated\b", r"\buser testing showed\b",
             r"\buser research shows\b", r"\buser study showed\b", r"\bvalidated with users\b", r"\busability confirmed\b",
             r"\bproven usable\b", r"\bour participants\b", r"\bour users\b", r"\busers told us\b", r"\bwe interviewed\b",
             r"\bmusicians told us\b", r"\bstatistically significant\b", r"\bowner (?:confirmed|approved|verified)\b",
             r"\bsounds (?:great|good|professional)\b", r"\bnarrator[\s-]+(?:verified|confirmed)\b")
NEG_RE = re.compile(r"\b(not|never|no|none|without|neither|nor|cannot|until)\b|n't|instead of|rather than", re.I)
EMAIL_RE = re.compile(r"[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,}")
PROFILE_RE = re.compile(r"[A-Za-z]:[\\/]" + "[Uu]" + r"sers[\\/]|/" + "ho" + r"me/[a-z]|/" + "Us" + r"ers/[A-Za-z]")
STATUS_RE = re.compile(r"^(pending|not performed \(.+\)|performed \(see records/([A-Za-z0-9-]+\.md)\))$")
LINK_RE = re.compile(r"\]\(([^)#\s]+)(?:#[^)]*)?\)")
PATH_RE = re.compile(r"`((?:docs|scripts|tests|src|specs)/[^`\s]+)`")
DATE_RE = re.compile(r"^\d{4}-\d{2}-\d{2}$")
ESTIMATE_RE = re.compile(r"^\*\*Time \(estimate\):\*\*", re.M)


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
        if not s.startswith("|") or re.match(r"^\|[\s:|-]+\|$", s):
            continue
        rows.append([c.strip() for c in s.strip("|").split("|")])
    return rows[1:] if rows else []


def sentences(text):
    return re.split(r"(?<=[.!?])\s+|\n\s*\n|\n[-*|]", text)


def references_exist(root, cell):
    targets = [(root / DOC.parent / t).resolve() for t in LINK_RE.findall(cell)]
    targets += [(root / p) for p in PATH_RE.findall(cell)]
    return bool(targets) and all(t.exists() for t in targets), targets


def check(root):
    errors = []

    def err(msg, name=DOC.as_posix()):
        errors.append(f"ERROR {name}: {msg}")

    try:
        text = (root / DOC).read_text(encoding="utf-8")
    except OSError as e:
        print(f"ERROR {DOC.as_posix()}: unreadable ({e})")
        return 2
    sec = sections(text)
    for s in SECTIONS:
        if s not in sec:
            err(f"missing section '{s}'")
    if MARKER not in sec.get("## Evidence status", ""):
        err("evidence status marker sentence missing")
    if len(text.splitlines()) > 200:
        err(f"checklist is {len(text.splitlines())} lines; keep it to one page (at most 200)")

    seen = set()
    items = 0
    for part, (prefix, count) in PARTS.items():
        body = sec.get(part, "")
        if part in sec and not ESTIMATE_RE.search(body):
            err(f"{part[3:]}: time estimate line missing")
        rows = table_rows(body)
        ids = []
        for r in rows:
            if len(r) != 5:
                err(f"{part[3:]}: row needs 5 cells (ID, Do, Write down, Reference, Status): {' | '.join(r)[:80]}")
                continue
            iid, do, write, ref, status = r
            ids.append(iid)
            items += 1
            if not re.fullmatch(prefix + r"\d+", iid) or iid in seen:
                err(f"{part[3:]}: invalid or duplicate item ID '{iid}' (expected {prefix}<n>)")
            seen.add(iid)
            if not do or not write:
                err(f"item {iid}: 'Do' and 'Write down' must not be empty")
            ok, targets = references_exist(root, ref)
            if not ok:
                missing = [t.as_posix() for t in targets if not t.exists()]
                err(f"item {iid}: reference missing or not found ({', '.join(missing) or 'no link or path'})")
            m = STATUS_RE.match(status)
            if not m:
                err(f"item {iid}: status must be pending, not performed (reason) or performed (see records/<file>)")
            elif m.group(2) and not (root / REC_DIR / m.group(2)).is_file():
                err(f"item {iid}: record {m.group(2)} does not exist")
        for i in range(1, count + 1):
            if part in sec and f"{prefix}{i}" not in ids:
                err(f"{part[3:]}: item {prefix}{i} missing")

    fb = sec.get("## Owner feedback", "")
    rows = table_rows(fb)
    if NO_FEEDBACK in fb and rows:
        err("owner feedback: the no-feedback sentence and feedback rows cannot both be present")
    if NO_FEEDBACK not in fb and not rows:
        err("owner feedback: state that no feedback has been given, or list dated entries")
    for r in rows:
        if len(r) < 3:
            err(f"owner feedback row needs Date, Source, Owner's words: {' | '.join(r)[:80]}")
            continue
        if not DATE_RE.match(r[0]):
            err(f"owner feedback: date '{r[0]}' is not YYYY-MM-DD")
        src = r[1].strip("`")
        rec = re.fullmatch(r"records/([A-Za-z0-9-]+\.md)", src)
        if rec:
            if not (root / REC_DIR / rec.group(1)).is_file():
                err(f"owner feedback: record {rec.group(1)} does not exist")
        elif not re.fullmatch(r"owner message \d{4}-\d{2}-\d{2}", src):
            err(f"owner feedback: source '{src}' must be records/<file> or 'owner message YYYY-MM-DD'")
        if not r[2]:
            err("owner feedback: the owner's words are empty")

    scan = "\n".join(v for k, v in sec.items() if k != EXEMPT)
    for snt in sentences(scan):
        for pat in FORBIDDEN:
            if re.search(pat, snt, re.I) and not NEG_RE.search(snt):
                err(f"unsupported claim '{snt.strip()[:100]}'")
    if EMAIL_RE.search(text):
        err("e-mail address")
    if PROFILE_RE.search(text):
        err("user-profile path")

    # The owner validation guide is pinned by a recorded real-validation digest (MG-299 in the ledger), so it is not
    # edited here; the checklist must link to it instead.
    if "](../../../reports/owner-validation.md" not in sec.get("## Part D - Hardware and installation", ""):
        err("Part D must link to docs/lab/engineering/reports/owner-validation.md")

    for e in errors:
        print(e)
    if errors:
        return 1
    print(f"owner_walkthrough_check: OK ({items} items, {len(rows)} feedback entries)")
    return 0


def self_test():
    try:
        base = (ROOT / DOC).read_text(encoding="utf-8")
        guide = (ROOT / GUIDE).read_text(encoding="utf-8")
    except OSError as e:
        print(f"ERROR unreadable input ({e})")
        return 2
    plants = {
        "missing section": (lambda t: t.replace("## Record form", "## Records"), None),
        "marker": (lambda t: t.replace(MARKER, "Nothing yet."), None),
        "time estimate": (lambda t: t.replace("**Time (estimate):**", "**Time:**", 1), None),
        "bad item id": (lambda t: re.sub(r"^\| AU2 \|", "| XX2 |", t, count=1, flags=re.M), None),
        "missing item": (lambda t: re.sub(r"^\| HW3 \|.*\n", "", t, count=1, flags=re.M), None),
        "missing reference": (lambda t: re.sub(r"^(\| US1 \|.*?)\]\(protocol\.md", r"\1](no-such-file.md", t, count=1, flags=re.M), None),
        "status not pending": (lambda t: re.sub(r"^(\| AC2 \|.*\| )pending( \|)$", r"\1passed\2", t, count=1, flags=re.M), None),
        "performed without record": (lambda t: re.sub(r"^(\| AU1 \|.*\| )pending( \|)$", r"\1performed (see records/AU1-2027-01-01.md)\2", t, count=1, flags=re.M), None),
        "feedback without source": (lambda t: t.replace(NO_FEEDBACK, "| Date | Source | Owner's words | Decision |\n|---|---|---|---|\n| 2027-01-02 | chat | liked it | none |"), None),
        "feedback bad date": (lambda t: t.replace(NO_FEEDBACK, "| Date | Source | Owner's words | Decision |\n|---|---|---|---|\n| yesterday | owner message 2027-01-02 | liked it | none |"), None),
        "no feedback statement": (lambda t: t.replace(NO_FEEDBACK, "Feedback will follow."), None),
        "claim": (lambda t: t.replace("## Record form\n", "## Record form\n\nUsers found the checklist easy.\n", 1), None),
        "email": (lambda t: t + "\nContact: someone" + "@" + "example.org\n", None),
        "profile path": (lambda t: t + "\nC:" + "\\" + "Us" + "ers\\someone\\x\n", None),
        "guide link": (lambda t: t.replace("(../../../reports/owner-validation.md#", "(../../../../guides/daw-compatibility.md#"), None),
    }
    failures = 0
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        for rel in (DOC, GUIDE):
            (root / rel).parent.mkdir(parents=True, exist_ok=True)
        (root / REC_DIR).mkdir(parents=True, exist_ok=True)
        # Referenced files must exist in the copy: mirror every link/path target as an empty file.
        for cell in LINK_RE.findall(base):
            tgt = (root / DOC.parent / cell)
            tgt.parent.mkdir(parents=True, exist_ok=True)
            tgt.touch()
        for p in PATH_RE.findall(base):
            (root / p).parent.mkdir(parents=True, exist_ok=True)
            (root / p).touch()
        (root / DOC).write_text(base, encoding="utf-8")
        (root / GUIDE).write_text(guide, encoding="utf-8")
        if check(root) != 0:
            print("self-test: the unmodified document must pass")
            return 1
        for name, (pd, pg) in plants.items():
            d = pd(base) if pd else base
            g = pg(guide) if pg else guide
            if d == base and g == guide:
                print(f"self-test: plant '{name}' did not change anything")
                failures += 1
                continue
            (root / DOC).write_text(d, encoding="utf-8")
            (root / GUIDE).write_text(g, encoding="utf-8")
            if check(root) == 0:
                print(f"self-test: defect '{name}' not detected")
                failures += 1
        (root / DOC).write_text(base, encoding="utf-8")
        (root / GUIDE).write_text(guide, encoding="utf-8")
    if failures:
        print(f"owner_walkthrough_check self-test: {failures} undetected")
        return 1
    print(f"owner_walkthrough_check self-test: OK ({len(plants)} planted defects detected)")
    return 0


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--root", default=str(ROOT))
    ap.add_argument("--self-test", action="store_true")
    a = ap.parse_args()
    return self_test() if a.self_test else check(Path(a.root))


if __name__ == "__main__":
    sys.exit(main())
