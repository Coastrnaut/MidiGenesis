#!/usr/bin/env python3
"""MG-608: offline check of the Round 4 accessibility gate report (docs/lab/engineering/rounds/round4/accessibility-gate.md).

Usage: python -I scripts/round4_accessibility_gate_check.py [--root DIR]
       python -I scripts/round4_accessibility_gate_check.py --self-test

The surface ids come from `kSurfaces` in tests/gui/test_round4_accessibility_gate.cpp (the automated gate). The report
must have exactly one `## Automated checks` row per surface with result `pass`, the owner rows NR-R4, HC-R4 and AX-R4
with result `pending`, and no unsupported accessibility claim (the MG-540 claim patterns of
mg_repo_check accessibility-review, negated sentences allowed). One 'ERROR ...' line per defect; exit 0 OK, 1 defects,
2 usage. No network, no subprocess, writes only inside a temporary folder (self-test).
"""
import re
import shutil
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TEST = Path("tests/gui/test_round4_accessibility_gate.cpp")
DOC = Path("docs/lab/engineering/rounds/round4/accessibility-gate.md")
OWNER_ROWS = ("NR-R4", "HC-R4", "AX-R4")
# The MG-540 claim patterns, a private verbatim copy since the accessibility review check moved to
# `mg_repo_check accessibility-review` (MG-847); this check is ported by its own batch (MG-855).
CLAIMS = (r"\bwcag(?:\s*2(?:\.\d)?)?[\s-]+(?:compliant|conformant|certified|compliance)\b", r"\bfully accessible\b",
          r"\baccessible to (?:all|everyone)\b", r"\bnarrator[\s-]+(?:verified|confirmed|approved|tested)\b",
          r"\bscreen[\s-]reader[\s-]+(?:verified|certified|approved)\b", r"\bpasses (?:wcag|accessibility)\b",
          r"\bconforms to wcag\b", r"\baccessibility (?:certified|guaranteed)\b", r"\bhigh[\s-]contrast (?:verified|confirmed)\b",
          r"\bowner (?:confirmed|verified) (?:that )?(?:narrator|high[\s-]contrast)\b")
NEG_RE = re.compile(r"\b(not|never|no|none|without|neither|nor|cannot)\b|n't|instead of|rather than", re.I)
SURFACES_RE = re.compile(r"const QStringList kSurfaces\{(.*?)\};", re.S)


def surfaces(root):
    m = SURFACES_RE.search((root / TEST).read_text(encoding="utf-8"))
    return re.findall(r'"([a-z_]+)"', m.group(1)) if m else []


def section(text, title):
    out, on = [], False
    for ln in text.splitlines():
        if ln.startswith("## "):
            on = ln.strip() == title or ln.strip().startswith(title + " (")
            continue
        if on:
            out.append(ln)
    return out


def rows(lines):
    for ln in lines:
        if ln.startswith("|") and not ln.startswith("|---"):
            cells = [c.strip() for c in ln.strip().strip("|").split("|")]
            yield cells


def check(root):
    errors = []
    ids = surfaces(root)
    if len(ids) != len(set(ids)) or not ids:
        errors.append("ERROR test: kSurfaces missing or duplicated")
    doc = root / DOC
    if not doc.is_file():
        return errors + [f"ERROR {DOC}: missing"]
    text = doc.read_text(encoding="utf-8")
    seen = {}
    for cells in rows(section(text, "## Automated checks")):
        if not cells or cells[0] == "Surface":
            continue
        sid = cells[0].strip("`")
        seen[sid] = cells
    for sid in ids:
        if sid not in seen:
            errors.append(f"ERROR surface missing: {sid}")
        elif len(seen[sid]) < 4 or seen[sid][2] != "pass":
            errors.append(f"ERROR result not pass: {sid}")
    for sid in seen:
        if sid not in ids:
            errors.append(f"ERROR surface extra: {sid}")
    owners = {c[0]: c for c in rows(section(text, "## Owner-available checks")) if c and c[0] != "Check"}
    for o in OWNER_ROWS:
        if o not in owners:
            errors.append(f"ERROR owner row missing: {o}")
        elif owners[o][-1] != "pending":
            errors.append(f"ERROR owner row not pending: {o}")
    for sentence in re.split(r"(?<=[.!?])\s+|\n", text):
        low = sentence.lower()
        hit = next((p for p in CLAIMS if re.search(p, low)), None)
        if hit and not NEG_RE.search(sentence):
            errors.append(f"ERROR claim: {sentence.strip()[:80]}")
    return errors


def self_test():
    cases = {
        "surface missing": lambda t: re.sub(r"\| `guided_tour` \|[^\n]*\n", "", t),
        "surface extra": lambda t: t.replace("| `start_screen` |", "| `start_screen_x` |", 1),
        "result not pass": lambda t: re.sub(r"(\| `level_switch` \| [^|]+ \| )pass", r"\1fail", t),
        "owner row missing": lambda t: re.sub(r"\| AX-R4 \|[^\n]*\n", "", t),
        "owner row not pending": lambda t: re.sub(r"(\| NR-R4 \|[^\n]*\| )pending", r"\1pass", t),
        "claim": lambda t: t.replace("## Limitations", "The studio is fully accessible.\n\n## Limitations"),
    }
    base = check(ROOT)
    if base:
        print("round4 accessibility gate selftest: FAIL the live report has defects")
        return 1
    detected = 0
    with tempfile.TemporaryDirectory() as d:
        tmp = Path(d)
        (tmp / TEST.parent).mkdir(parents=True)
        (tmp / DOC.parent).mkdir(parents=True)
        shutil.copy(ROOT / TEST, tmp / TEST)
        original = (ROOT / DOC).read_text(encoding="utf-8")
        for name, mutate in cases.items():
            (tmp / DOC).write_text(mutate(original), encoding="utf-8")
            if any(e.startswith(f"ERROR {name}") for e in check(tmp)):
                detected += 1
            else:
                print(f"round4 accessibility gate selftest: FAIL {name} not detected")
                return 1
    print(f"round4 accessibility gate selftest: all {detected} defects detected")
    return 0


def main(argv):
    if argv == ["--self-test"]:
        return self_test()
    root = ROOT
    if len(argv) == 2 and argv[0] == "--root":
        root = Path(argv[1])
    elif argv:
        print(__doc__)
        return 2
    errors = check(root)
    for e in errors:
        print(e)
    if errors:
        return 1
    print(f"round4 accessibility gate: OK surfaces={len(surfaces(root))}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
