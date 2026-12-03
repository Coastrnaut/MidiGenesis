#!/usr/bin/env python3
"""MG-138 active-scope check (standard library only, run with `python -I`).

Fails when names of the specialized neural-model scope removed in round 2 (or the round-1 model tokenizer
API) appear in active source, headers, manifests, scripts, tests or user documentation.

  python -I scripts/scope_check.py [--root DIR]
Exit codes: 0 clean, 1 violations (`SCOPE <path>:<line> <term>`), 2 IO error.
"""
import argparse
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent

# Case-insensitive terms (spec FR-010). A generic `tokenize(` (e.g. the MGL lexer) is deliberately not banned.
TERMS = ["text2midi", "midi-llm", "midi_llm", "midi-gpt", "midi_gpt", "anticipatory", "magenta",
         "neuraladapters", "neuraladapter", "tokenizerconfig", "tokenizereport", "detokenize(", "vocabularyjson"]

INCLUDE_DIRS = ["src", "include", "plugins", "scripts", "tests", "cmake", ".github",
                "docs/guides", "docs/licenses", "docs/lab/engineering/research", "docs/architecture", "examples"]
INCLUDE_FILES = ["README.md", "CLAUDE.md", "CMakeLists.txt", "CMakePresets.json"]
TEXT_SUFFIXES = {".cpp", ".h", ".hpp", ".c", ".py", ".ps1", ".cmake", ".txt", ".json", ".md", ".yml", ".yaml", ".in"}

# Generated historical views and the checker itself are excluded; everything else needs a justified allowlist entry.
EXCLUDED = {"docs/lab/engineering/reports/feature-evidence.md",      # generated index of all 301 features incl. round-1 history
            "scripts/scope_check.py", "tests/scripts/test_scope_check.py"}  # must name the banned terms
ALLOWLIST = {
    "scripts/ledger.py": "historical real-validation gate labels for MG-070..MG-074 (round-1 records)",
    "CLAUDE.md": "states the removal rule for agents",
    "docs/lab/engineering/research/round2-musical-intelligence.md": "round-2 policy statement naming the removed scope",
}


def scan(root: Path):
    files = []
    for d in INCLUDE_DIRS:
        base = root / d
        if base.is_dir():
            files += [p for p in base.rglob("*") if p.is_file() and p.suffix.lower() in TEXT_SUFFIXES]
    files += [root / f for f in INCLUDE_FILES if (root / f).is_file()]
    problems, scanned = [], 0
    for p in sorted(set(files)):
        rel = p.relative_to(root).as_posix()
        if rel in EXCLUDED or rel in ALLOWLIST or "/build/" in f"/{rel}" or rel.startswith(".claude/"):
            continue
        scanned += 1
        try:
            text = p.read_text(encoding="utf-8", errors="replace")
        except OSError as e:
            print(f"cannot read {rel}: {e}")
            raise SystemExit(2)
        for n, line in enumerate(text.splitlines(), 1):
            low = line.lower()
            for t in TERMS:
                if t in low:
                    problems.append(f"SCOPE {rel}:{n} {t}")
    return problems, scanned


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--root")
    a = ap.parse_args()
    root = Path(a.root).resolve() if a.root else REPO
    problems, scanned = scan(root)
    for p in problems:
        print(p)
    if problems:
        print(f"{len(problems)} active-scope violation(s) in {scanned} files scanned")
        return 1
    print(f"active scope clean ({scanned} files scanned; {len(ALLOWLIST)} allowlisted with justification)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
