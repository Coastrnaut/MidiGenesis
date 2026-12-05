#!/usr/bin/env python3
"""MG-541: offline check that no document or user-visible studio text makes an unsupported accessibility claim.

Usage: python -I scripts/accessibility_claims_check.py [--root DIR]
       python -I scripts/accessibility_claims_check.py --self-test

Scans every Markdown file under docs/ (except docs/lab/engineering/rounds/archive/ and fixture folders), README.md, the specs of the
accessibility phase (specs/527..541) and the translatable strings tr("...") of src/gui/*.cpp. A sentence that
claims conformance or compliance, full accessibility, or a verified screen-reader / high-contrast result is rejected
unless it negates the claim; the `## Forbidden claims` / `## Forbidden wording` sections that define the patterns are
exempt, and a short phrase in double quotes in Markdown is a mention (an example), not a claim. The claim patterns are the MG-540 ones (now `mg_repo_check accessibility-review`), kept here as a private copy.
Exit 0 OK, 1 defects (one 'ERROR <file>: ...' line each). No network, no subprocess, no writes outside a temp folder.
"""
import argparse
import re
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
# The MG-540 claim patterns, a private verbatim copy since the accessibility review check moved to
# `mg_repo_check accessibility-review` (MG-847); this check is ported by its own batch (MG-848).
CLAIMS = (r"\bwcag(?:\s*2(?:\.\d)?)?[\s-]+(?:compliant|conformant|certified|compliance)\b", r"\bfully accessible\b",
          r"\baccessible to (?:all|everyone)\b", r"\bnarrator[\s-]+(?:verified|confirmed|approved|tested)\b",
          r"\bscreen[\s-]reader[\s-]+(?:verified|certified|approved)\b", r"\bpasses (?:wcag|accessibility)\b",
          r"\bconforms to wcag\b", r"\baccessibility (?:certified|guaranteed)\b", r"\bhigh[\s-]contrast (?:verified|confirmed)\b",
          r"\bowner (?:confirmed|verified) (?:that )?(?:narrator|high[\s-]contrast)\b")
NEG_RE = re.compile(r"\b(not|never|no|none|without|neither|nor|cannot)\b|n't|instead of|rather than", re.I)
EXEMPT = ("## Forbidden claims", "## Forbidden wording")
SPEC_RE = re.compile(r"^(52[7-9]|53\d|54[01])-mg-")
TR_RE = re.compile(r'\btr\(\s*"((?:[^"\\]|\\.)*)"')
QUOTED_RE = re.compile(r'"[^"\n]{1,80}"|“[^”\n]{1,80}”')


def strip_exempt(text):
    out, skip = [], False
    for ln in text.splitlines():
        if ln.startswith("## "):
            skip = ln.strip() in EXEMPT
        if not skip:
            out.append(ln)
    return "\n".join(out)


def scan_text(name, text):
    errs = []
    for sentence in re.split(r"(?<=[.!?])\s+|\n", text):
        low = sentence.lower()
        hit = next((p for p in CLAIMS if re.search(p, low)), None)
        if hit and not NEG_RE.search(sentence):
            errs.append(f"ERROR {name}: unsupported accessibility claim: {sentence.strip()[:110]}")
    return errs


def files(root):
    docs = root / "docs"
    for p in sorted(docs.rglob("*.md")) if docs.is_dir() else []:
        rel = p.relative_to(root).as_posix()
        if rel.startswith("docs/lab/engineering/rounds/archive/") or "/fixtures/" in rel:
            continue
        yield p, "md"
    if (root / "README.md").is_file():
        yield root / "README.md", "md"
    specs = root / "specs"
    for d in sorted(specs.iterdir()) if specs.is_dir() else []:
        if d.is_dir() and SPEC_RE.match(d.name):
            for p in sorted(d.rglob("*.md")):
                yield p, "md"
    gui = root / "src" / "gui"
    for p in sorted(gui.glob("*.cpp")) if gui.is_dir() else []:
        yield p, "cpp"


def check(root):
    errs, n = [], 0
    for p, kind in files(root):
        n += 1
        text = p.read_text(encoding="utf-8", errors="replace")
        rel = p.relative_to(root).as_posix()
        if kind == "md":
            # A quoted phrase is a mention (an example of a forbidden claim), not a claim.
            errs += scan_text(rel, QUOTED_RE.sub('""', strip_exempt(text)))
        else:
            errs += scan_text(rel, "\n".join(m.group(1) for m in TR_RE.finditer(text)))
    return errs, n


def self_test():
    cases = {
        "doc compliance": ("docs/lab/engineering/rounds/round3/ux/x.md", "# X\n\nThe studio is WCAG 2.2 compliant.\n"),
        "doc full": ("docs/guides/x.md", "The editor is fully accessible.\n"),
        "doc narrator": ("docs/lab/engineering/rounds/round3/evaluation/x.md", "Narrator verified the whole journey.\n"),
        "doc conforms": ("README.md", "MidiGenesis conforms to WCAG.\n"),
        "spec claim": ("specs/541-mg-541-accessibility-gate/x.md", "The gate passes accessibility.\n"),
        "ui string": ("src/gui/x.cpp", 'auto s = tr("This studio is accessible to everyone");\n'),
        "high contrast": ("docs/lab/engineering/rounds/round3/ux/y.md", "High contrast verified on all themes.\n"),
    }
    allowed = {
        "negated": ("docs/lab/engineering/rounds/round3/ux/ok.md", "WCAG 2.2 is a design target, not a WCAG compliance claim.\n"),
        "exempt": ("docs/lab/engineering/rounds/round3/ux/ok2.md", "## Forbidden claims\n\nNever write fully accessible.\n\n## Next\n\nFine.\n"),
        "archive": ("docs/lab/engineering/rounds/archive/old.md", "The studio is fully accessible.\n"),
        "other spec": ("specs/400-mg-400-x/spec.md", "fully accessible\n"),
        "quoted mention": ("docs/lab/engineering/rounds/round3/ux/ok3.md", 'The checker rejects claims such as "WCAG compliant" in records.\n'),
    }
    missed = []
    for label, (rel, body) in {**cases, **allowed}.items():
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / rel).parent.mkdir(parents=True, exist_ok=True)
            (root / rel).write_text(body, encoding="utf-8")
            errs, _ = check(root)
            if (label in cases) != bool(errs):
                missed.append(label + (" not detected" if label in cases else " wrongly rejected"))
    if missed:
        for m in missed:
            print(f"ERROR selftest: {m}")
        return 1
    print(f"accessibility claims selftest: all {len(cases)} claims detected, {len(allowed)} allowed texts accepted")
    return 0


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", type=Path, default=ROOT)
    ap.add_argument("--self-test", action="store_true")
    a = ap.parse_args(argv)
    if a.self_test:
        return self_test()
    errs, n = check(a.root)
    for e in errs:
        print(e)
    if errs:
        return 1
    print(f"accessibility claims: OK ({n} files scanned, 0 unsupported claims)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
