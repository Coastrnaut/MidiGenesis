#!/usr/bin/env python3
"""MG-149 grammar reference checker. Standard library only, offline; run with `python -I`.

Usage: python -I scripts/check_mgl_grammar_doc.py [--root DIR] [--midigenesis EXE] [--self-test]

Checks docs/mgl/grammar.md against the MGL lexer:
  G1 every reserved keyword of the kKeywords list in src/mgl/lexer.cpp appears in grammar.md as `KEYWORD`
  G2 every row of the "## Keyword index" table names a lexer keyword (no stale or invented keyword), each once,
     and the table lists every lexer keyword
  G3 with --midigenesis, every fenced `mgl` example validates with `midigenesis mgl validate` (exit 0)
Output: 'ERROR G<n> ...' per defect, then 'mgl grammar doc: OK keywords=N examples=M' or a failure summary.
Exit 0 OK, 1 defects, 2 missing input. --self-test injects one defect per rule into a scratch copy and expects each
to be detected ('mgl grammar doc selftest: all N defects detected').
"""
from __future__ import annotations

import argparse
import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
LEXER = "src/mgl/lexer.cpp"
DOC = "docs/mgl/grammar.md"
KEYWORDS_RE = re.compile(r"kKeywords\s*=\s*\{(.*?)\};", re.S)
WORD_RE = re.compile(r'"([A-Z][A-Z0-9_]*)"')
FENCE_RE = re.compile(r"^```(\S*)\s*$")
ROW_RE = re.compile(r"^\|\s*`([A-Z][A-Z0-9_]*)`\s*\|")


def lexer_keywords(text: str) -> list[str]:
    m = KEYWORDS_RE.search(text)
    return WORD_RE.findall(m.group(1)) if m else []


def mgl_blocks(doc: str) -> list[tuple[int, str]]:
    blocks, cur, start = [], None, 0
    for n, line in enumerate(doc.splitlines(), 1):
        m = FENCE_RE.match(line)
        if cur is None:
            if m and m.group(1) == "mgl":
                cur, start = [], n
        elif line.strip() == "```":
            blocks.append((start, "\n".join(cur) + "\n"))
            cur = None
        else:
            cur.append(line)
    return blocks


def index_rows(doc: str) -> list[str]:
    rows, inside = [], False
    for line in doc.splitlines():
        if line.startswith("## "):
            inside = line.strip() == "## Keyword index"
            continue
        if inside:
            m = ROW_RE.match(line)
            if m:
                rows.append(m.group(1))
    return rows


def check(root: Path, midigenesis: str | None) -> tuple[list[str], int, int]:
    errors = []
    try:
        lex = (root / LEXER).read_text(encoding="utf-8")
        doc = (root / DOC).read_text(encoding="utf-8")
    except OSError as e:
        print(f"mgl grammar doc: cannot read input: {e}")
        sys.exit(2)
    kws = lexer_keywords(lex)
    if not kws:
        print(f"mgl grammar doc: no kKeywords list found in {LEXER}")
        sys.exit(2)
    for kw in kws:
        if f"`{kw}`" not in doc:
            errors.append(f"ERROR G1 {DOC}: lexer keyword {kw} is not documented (expected `{kw}`)")
    rows = index_rows(doc)
    seen = set()
    for r in rows:
        if r not in kws:
            errors.append(f"ERROR G2 {DOC}: keyword index row `{r}` is not a lexer keyword")
        if r in seen:
            errors.append(f"ERROR G2 {DOC}: keyword index row `{r}` is listed twice")
        seen.add(r)
    for kw in kws:
        if kw not in seen:
            errors.append(f"ERROR G2 {DOC}: keyword index has no row for {kw}")
    blocks = mgl_blocks(doc)
    if midigenesis:
        with tempfile.TemporaryDirectory(prefix="mgl_grammar_") as tmp:
            for i, (line, text) in enumerate(blocks, 1):
                plan = Path(tmp) / f"example_{i}.mgl"
                plan.write_text(text, encoding="utf-8", newline="\n")
                try:
                    r = subprocess.run([midigenesis, "mgl", "validate", str(plan)], capture_output=True, text=True, timeout=120)
                except (OSError, subprocess.TimeoutExpired) as e:
                    errors.append(f"ERROR G3 {DOC}:{line}: cannot run midigenesis: {e}")
                    continue
                if r.returncode != 0:
                    detail = (r.stdout + r.stderr).strip().splitlines()
                    errors.append(f"ERROR G3 {DOC}:{line}: example does not validate (exit {r.returncode}): "
                                  + " / ".join(detail[:3]))
    return errors, len(kws), len(blocks)


def self_test(root: Path, midigenesis: str | None) -> int:
    lex = (root / LEXER).read_text(encoding="utf-8")
    doc = (root / DOC).read_text(encoding="utf-8")
    kws = lexer_keywords(lex)
    victim = "LENGTH" if "LENGTH" in kws else kws[0]
    cases = [
        ("G1", lex, re.sub(rf"`{victim}`", victim.lower(), doc)),
        ("G2", lex, doc.replace("| `VOICING` |", "| `VOICING` |\n| `SWING` | invented |", 1)),
        ("G2", lex.replace('"VOICING"}', '"VOICING", "ZEBRA"}', 1), doc + "\nThe `ZEBRA` keyword.\n"),
    ]
    if midigenesis:
        cases.append(("G3", lex, doc.replace("```mgl\nMGL 1\n", "```mgl\nMGL 1\nTRACK {\n", 1)))
    detected = 0
    for rule, lex_text, doc_text in cases:
        with tempfile.TemporaryDirectory(prefix="mgl_grammar_self_") as tmp:
            t = Path(tmp)
            (t / LEXER).parent.mkdir(parents=True)
            (t / DOC).parent.mkdir(parents=True)
            (t / LEXER).write_text(lex_text, encoding="utf-8")
            (t / DOC).write_text(doc_text, encoding="utf-8")
            errors, _, _ = check(t, midigenesis)
            if any(e.startswith(f"ERROR {rule} ") for e in errors):
                detected += 1
            else:
                print(f"selftest: injected {rule} defect not detected")
    if detected == len(cases):
        print(f"mgl grammar doc selftest: all {detected} defects detected")
        return 0
    print(f"mgl grammar doc selftest: {detected}/{len(cases)} defects detected")
    return 1


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--root", default=str(ROOT))
    ap.add_argument("--midigenesis", help="built midigenesis executable; validates every mgl example")
    ap.add_argument("--self-test", action="store_true")
    a = ap.parse_args()
    root = Path(a.root)
    if a.self_test:
        return self_test(root, a.midigenesis)
    errors, nkw, nblocks = check(root, a.midigenesis)
    for e in errors:
        print(e)
    if errors:
        print(f"mgl grammar doc: FAILED {len(errors)} defects (keywords={nkw} examples={nblocks})")
        return 1
    checked = nblocks if a.midigenesis else 0
    print(f"mgl grammar doc: OK keywords={nkw} examples={nblocks} validated={checked}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
