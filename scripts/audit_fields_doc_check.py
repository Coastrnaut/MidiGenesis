#!/usr/bin/env python3
"""Recorded-field documentation check (fix after MG-180; research paper-code mismatch item 4).

  python -I scripts/audit_fields_doc_check.py [--root DIR]
  python -I scripts/audit_fields_doc_check.py --self-test

The session audit (include/midigenesis/ai/audit.h) and the developer wire log (tests/tools/real_validation.h) each
declare the exact JSON field lists they write, as `inline constexpr ... kName[] = {"a", "b"};` arrays. The C++ checks
(core.provider_ops, test_real_validation_connect) prove the serialized JSON carries exactly those fields. This script
proves that docs/guides/privacy-security.md documents exactly the same lists: every table under the heading
"## Recorded fields" whose first column names a list (`kName`) must hold that list's fields, backticked, in its second
column, no more and no fewer. Output: `ERROR <detail>` per finding, then `audit_fields_doc_check: OK` or a count.
Standard library only; no network, no subprocess, no writes.
"""
import argparse
import re
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
DOC = "docs/guides/privacy-security.md"
SOURCES = {
    "kAuditRecordFields": "include/midigenesis/ai/audit.h",
    "kAuditRecordOptionalFields": "include/midigenesis/ai/audit.h",
    "kAuditTranscriptFields": "include/midigenesis/ai/audit.h",
    "kWireDispatchFields": "tests/tools/real_validation.h",
    "kWireResultFields": "tests/tools/real_validation.h",
    "kWireResultOptionalFields": "tests/tools/real_validation.h",
}
HEADING = "## Recorded fields"


def code_lists(text):
    """name -> list of string literals of every `kName[] = { ... };` array (or std::array) in C++ text."""
    out = {}
    for m in re.finditer(r"\b(k[A-Za-z]+Fields)\s*(?:\[\s*\])?\s*=\s*\{([^}]*)\}", text):
        out[m.group(1)] = re.findall(r'"([^"]*)"', m.group(2))
    return out


def doc_lists(text):
    """name -> list of backticked fields from the table rows under HEADING (until the next `## ` heading)."""
    out = {}
    inside = False
    for line in text.splitlines():
        if line.startswith("## "):
            inside = line.strip() == HEADING
            continue
        if not inside or not line.startswith("|"):
            continue
        cells = [c.strip() for c in line.strip().strip("|").split("|")]
        if len(cells) < 2:
            continue
        name = re.fullmatch(r"`(k[A-Za-z]+Fields)`", cells[0])
        if name:
            out[name.group(1)] = re.findall(r"`([^`]+)`", cells[1])
    return out


def compare(code, doc):
    errors = []
    for name in SOURCES:
        if name not in code:
            errors.append(f"{name}: not declared in {SOURCES[name]}")
            continue
        if name not in doc:
            errors.append(f"{name}: no row in the '{HEADING}' tables of {DOC}")
            continue
        c, d = code[name], doc[name]
        if len(set(c)) != len(c):
            errors.append(f"{name}: duplicate field in code")
        missing = [f for f in c if f not in d]
        extra = [f for f in d if f not in c]
        if missing:
            errors.append(f"{name}: documented list lacks {missing}")
        if extra:
            errors.append(f"{name}: documented list has fields the code does not write {extra}")
    return errors


def check(root):
    code = {}
    for rel in sorted(set(SOURCES.values())):
        p = root / rel
        if not p.exists():
            return [f"missing source {rel}"]
        code.update(code_lists(p.read_text(encoding="utf-8")))
    doc_path = root / DOC
    if not doc_path.exists():
        return [f"missing {DOC}"]
    return compare(code, doc_lists(doc_path.read_text(encoding="utf-8")))


def self_test():
    code = code_lists('// names kAuditRecordFields and, later, kWireDispatchFields in a comment\n'
                      'inline constexpr const char* kAuditRecordFields[] = {"seq", "model"};\n'
                      'inline constexpr std::array<std::string_view, 1> kWireDispatchFields = {"id"};')
    assert code == {"kAuditRecordFields": ["seq", "model"], "kWireDispatchFields": ["id"]}, code
    doc = doc_lists("## Recorded fields\n\n| List | Fields |\n|---|---|\n| `kAuditRecordFields` | `seq`, `model` |\n"
                    "## Next\n| `kWireDispatchFields` | `ignored` |\n")
    assert doc == {"kAuditRecordFields": ["seq", "model"]}, doc
    base = {n: ["a"] for n in SOURCES}
    assert compare(base, dict(base)) == []
    assert any("lacks" in e for e in compare(base, {**base, "kAuditRecordFields": []}))
    assert any("does not write" in e for e in compare(base, {**base, "kAuditRecordFields": ["a", "b"]}))
    assert any("no row" in e for e in compare(base, {k: v for k, v in base.items() if k != "kWireResultFields"}))
    print("audit_fields_doc_check: self-test OK")
    return 0


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", default=str(REPO))
    ap.add_argument("--self-test", action="store_true")
    a = ap.parse_args(argv)
    if a.self_test:
        return self_test()
    errors = check(Path(a.root))
    for e in errors:
        print(f"ERROR {e}")
    if errors:
        print(f"audit_fields_doc_check: {len(errors)} finding(s)")
        return 1
    print("audit_fields_doc_check: OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
