#!/usr/bin/env python3
"""MG-568: offline checker for the keyboard-only journey document (accessibility usability test).

Usage: python -I scripts/keyboard_journey_check.py [--root DIR]
       python -I scripts/keyboard_journey_check.py --self-test

Reads docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md (and docs/lab/engineering/rounds/round3/evaluation/records/KB*.md if any). Rejects:
  * a missing required section or the evidence-status marker sentence;
  * a step catalogue that is not exactly KJ-01..KJ-21 (unique, each with a journey reference W1, W3, NR2 or NR5);
  * automated-result rows whose evidence class is not `automated`, or whose shell is not classic/studio2, or a missing
    shell; a pointer-event count other than 0;
  * failure-register rows without six fields, an ID other than KJ-F<n> (unique), a shell other than classic/studio2, a
    step not in the catalogue, an empty observation, an owner feature other than MG-NNN or a status other than
    open/closed;
  * owner checks KB1, NR1..NR5, HC1..HC3, FP1 missing, with an evidence class other than owner-walkthrough, or with a
    status other than `pending`, `not performed (reason)` or `performed (see records/<file>)` naming an existing file;
  * automated-evidence rows not labelled automated;
  * compliance, Narrator or human-result claims outside the `## Forbidden claims` section unless negated;
  * e-mail addresses or user-profile paths anywhere.
Exit 0 OK ("keyboard_journey_check: OK"), 1 defects (one 'ERROR ...' line each), 2 unreadable input. No network, no
subprocess. The self-test copies the document into a temporary folder, plants one defect per class and requires each
to be reported.
"""
import argparse
import re
import shutil
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DOC = Path("docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md")
REC_DIR = Path("docs/lab/engineering/rounds/round3/evaluation/records")
SECTIONS = ("## Status", "## How to run", "## Step catalogue", "## Automated result", "## Failure register",
            "## Owner checks", "## Owner record form", "## Automated evidence relied on", "## Limitations",
            "## Forbidden claims", "## Evidence status")
EXEMPT = "## Forbidden claims"
MARKER = "No owner, Narrator or human observation is reported in this document."
STEPS = tuple(f"KJ-{i:02d}" for i in range(1, 22))
REFS = {"W1", "W3", "NR2", "NR5"}
SHELLS = ("classic", "studio2")
OWNER = ("KB1", "NR1", "NR2", "NR3", "NR4", "NR5", "HC1", "HC2", "HC3", "FP1")
CLAIMS = (r"\bwcag(?:\s*2(?:\.\d)?)?[\s-]+(?:compliant|conformant|certified|compliance)\b", r"\bfully accessible\b",
          r"\baccessible to (?:all|everyone)\b", r"\bnarrator[\s-]+(?:verified|confirmed|approved|tested)\b",
          r"\bscreen[\s-]reader[\s-]+(?:verified|certified|approved)\b", r"\bpasses (?:wcag|accessibility)\b",
          r"\bconforms to wcag\b", r"\baccessibility (?:certified|guaranteed)\b",
          r"\bowner (?:confirmed|verified|observed)\b", r"\bnarrator (?:announced|read|said|spoke)\b",
          r"\busers preferred\b", r"\busers found\b", r"\busability confirmed\b", r"\bproven usable\b",
          r"\bvalidated with users\b", r"\buser study showed\b", r"\bstatistically significant\b")
NEG_RE = re.compile(r"\b(not|never|no|none|without|neither|nor|cannot|until)\b|n't|instead of|rather than", re.I)
EMAIL_RE = re.compile(r"[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,}")
PROFILE_RE = re.compile(r"[A-Za-z]:[\\/]" + "[Uu]" + r"sers[\\/]|/" + "ho" + r"me/[a-z]|/" + "Us" + r"ers/[A-Za-z]")
STATUS_RE = re.compile(r"^(pending|not performed \(.+\)|performed \(see records/([A-Z]{2}\d+-\d{4}-\d{2}-\d{2}\.md)\))$")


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
        cells = [c.strip().strip("`").strip() for c in s.strip("|").split("|")]
        rows.append(cells)
    return rows[1:] if rows else []  # drop the header row


def sentences(text):
    return re.split(r"(?<=[.!?])\s+|\n\s*\n|\n[-*|]", text)


def check(root):
    errors = []
    path = root / DOC
    try:
        text = path.read_text(encoding="utf-8")
    except OSError as e:
        print(f"ERROR {DOC}: unreadable ({e})")
        return 2
    sec = sections(text)

    def err(msg):
        errors.append(f"ERROR {DOC.as_posix()}: {msg}")

    for s in SECTIONS:
        if s not in sec:
            err(f"missing section '{s}'")
    if MARKER not in sec.get("## Evidence status", ""):
        err("evidence status marker sentence missing")

    # Step catalogue: | Step | Journey | Shell steps | Keys | Oracle |
    cat = table_rows(sec.get("## Step catalogue", ""))
    ids = [r[0] for r in cat if r]
    if tuple(ids) != STEPS:
        err(f"step catalogue must list exactly KJ-01..KJ-21 in order (found {', '.join(ids) or 'none'})")
    for r in cat:
        if len(r) < 2 or r[1] not in REFS:
            err(f"step {r[0] if r else '?'}: journey reference must be one of {sorted(REFS)}")

    # Automated result: | Shell | Steps | Passed | Failed | Pointer events | Evidence class |
    res = table_rows(sec.get("## Automated result", ""))
    seen = set()
    for r in res:
        if len(r) < 6:
            err(f"automated result row has {len(r)} cells, expected 6")
            continue
        if r[0] not in SHELLS:
            err(f"automated result: unknown shell '{r[0]}'")
        seen.add(r[0])
        if r[5] != "automated":
            err(f"automated result {r[0]}: evidence class must be 'automated' (found '{r[5]}')")
        if r[4] != "0":
            err(f"automated result {r[0]}: pointer events must be 0 (found '{r[4]}')")
    for s in SHELLS:
        if s not in seen:
            err(f"automated result: no row for shell {s}")

    # Failure register: | ID | Shell | Step | Observed | Owner feature | Status |
    reg = table_rows(sec.get("## Failure register", ""))
    reg_ids = set()
    for r in reg:
        if len(r) != 6 or any(not c for c in r):
            err(f"failure register row needs six non-empty fields: {' | '.join(r)}")
            continue
        if not re.fullmatch(r"KJ-F\d+", r[0]) or r[0] in reg_ids:
            err(f"failure register: invalid or duplicate ID '{r[0]}'")
        reg_ids.add(r[0])
        if r[1] not in SHELLS:
            err(f"failure register {r[0]}: unknown shell '{r[1]}'")
        if r[2] not in STEPS:
            err(f"failure register {r[0]}: step '{r[2]}' is not in the catalogue")
        if not re.fullmatch(r"MG-\d{3}", r[4]):
            err(f"failure register {r[0]}: owner feature must be MG-NNN (found '{r[4]}')")
        if r[5] not in ("open", "closed"):
            err(f"failure register {r[0]}: status must be open or closed (found '{r[5]}')")

    # Owner checks: | ID | Check | How | Evidence class | Status |
    own = {r[0]: r for r in table_rows(sec.get("## Owner checks", "")) if r}
    for oid in OWNER:
        r = own.get(oid)
        if not r:
            err(f"owner check {oid} missing")
            continue
        if len(r) < 5 or r[3] != "owner-walkthrough":
            err(f"owner check {oid}: evidence class must be owner-walkthrough")
            continue
        m = STATUS_RE.match(r[4])
        if not m:
            err(f"owner check {oid}: status must be pending, not performed (reason) or performed (see records/<file>)")
        elif m.group(2) and not (root / REC_DIR / m.group(2)).is_file():
            err(f"owner check {oid}: record {m.group(2)} does not exist")

    for r in table_rows(sec.get("## Automated evidence relied on", "")):
        if len(r) < 2 or r[1] != "automated":
            err(f"automated evidence row '{r[0] if r else '?'}' must be labelled automated")

    files = [(DOC.as_posix(), text)]
    rec_dir = root / REC_DIR
    if rec_dir.is_dir():
        files += [((REC_DIR / p.name).as_posix(), p.read_text(encoding="utf-8")) for p in sorted(rec_dir.glob("KB*.md"))]
    for name, body in files:
        scan = body if name != DOC.as_posix() else "\n".join(v for k, v in sec.items() if k != EXEMPT)
        for snt in sentences(scan):
            for pat in CLAIMS:
                if re.search(pat, snt, re.I) and not NEG_RE.search(snt):
                    errors.append(f"ERROR {name}: unsupported claim '{snt.strip()[:100]}'")
        if EMAIL_RE.search(body):
            errors.append(f"ERROR {name}: e-mail address")
        if PROFILE_RE.search(body):
            errors.append(f"ERROR {name}: user-profile path")

    for e in errors:
        print(e)
    if errors:
        return 1
    print(f"keyboard_journey_check: OK ({len(cat)} steps, {len(reg)} register rows, {len(own)} owner checks)")
    return 0


def self_test():
    src = ROOT / DOC
    try:
        base = src.read_text(encoding="utf-8")
    except OSError as e:
        print(f"ERROR {DOC}: unreadable ({e})")
        return 2
    sec_head = "## Failure register"
    plants = {
        "missing section": lambda t: t.replace("## Limitations", "## Limits"),
        "marker": lambda t: t.replace(MARKER, "Nothing to add."),
        "catalogue gap": lambda t: re.sub(r"^\| KJ-21 \|.*\n", "", t, count=1, flags=re.M),
        "bad journey ref": lambda t: re.sub(r"^(\| KJ-05 \| )NR2", r"\1W9", t, count=1, flags=re.M),
        "result class": lambda t: re.sub(r"^(\| classic \|.*\| )automated( \|)$", r"\1owner-walkthrough\2", t, count=1, flags=re.M),
        "pointer events": lambda t: re.sub(r"^(\| studio2 \|[^|]*\|[^|]*\|[^|]*\| )0( \|)", r"\g<1>3\2", t, count=1, flags=re.M),
        "register step": lambda t: t.replace(sec_head + "\n", sec_head + "\n", 1).replace("| KJ-F1 | classic | KJ-", "| KJ-F1 | classic | KJ-9", 1),
        "register owner": lambda t: re.sub(r"^(\| KJ-F1 \|(?:[^|]*\|){3}) MG-\d{3} ", r"\1 none ", t, count=1, flags=re.M),
        "register status": lambda t: re.sub(r"^(\| KJ-F1 \|.*\| )(?:open|closed)( \|)$", r"\1fixed\2", t, count=1, flags=re.M),
        "owner pending": lambda t: re.sub(r"^(\| NR3 \|.*\| owner-walkthrough \| )pending( \|)$", r"\1passed\2", t, count=1, flags=re.M),
        "owner record missing": lambda t: re.sub(r"^(\| HC1 \|.*\| owner-walkthrough \| )pending( \|)$",
                                                 r"\1performed (see records/HC1-2027-01-01.md)\2", t, count=1, flags=re.M),
        "owner class": lambda t: re.sub(r"^(\| KB1 \|.*\| )owner-walkthrough( \|)", r"\1automated\2", t, count=1, flags=re.M),
        "evidence label": lambda t: re.sub(r"^(\| `test_accessibility_gate`[^|]*\| )automated", r"\1owner", t, count=1, flags=re.M),
        "claim": lambda t: t.replace("## Limitations\n", "## Limitations\n\nNarrator verified every step of this journey.\n", 1),
        "email": lambda t: t + "\nContact: someone" + "@" + "example.org\n",
        "profile path": lambda t: t + "\nC:" + "\\" + "Us" + "ers\\someone\\x\n",
    }
    failures = 0
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        (root / DOC).parent.mkdir(parents=True)
        (root / REC_DIR).mkdir(parents=True, exist_ok=True)
        (root / DOC).write_text(base, encoding="utf-8")
        if check(root) != 0:
            print("self-test: the unmodified document must pass")
            return 1
        for name, plant in plants.items():
            planted = plant(base)
            if planted == base:
                print(f"self-test: plant '{name}' did not change the document")
                failures += 1
                continue
            (root / DOC).write_text(planted, encoding="utf-8")
            if check(root) == 0:
                print(f"self-test: defect '{name}' not detected")
                failures += 1
    if failures:
        print(f"keyboard_journey_check self-test: {failures} undetected")
        return 1
    print(f"keyboard_journey_check self-test: OK ({len(plants)} planted defects detected)")
    return 0


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--root", default=str(ROOT))
    ap.add_argument("--self-test", action="store_true")
    a = ap.parse_args()
    return self_test() if a.self_test else check(Path(a.root))


if __name__ == "__main__":
    sys.exit(main())
