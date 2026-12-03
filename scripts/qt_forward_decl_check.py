#!/usr/bin/env python3
"""Qt forward-declaration check (CI fix follow-up): no elaborated `class QXxx*` inside a namespace.

Usage: python -I scripts/qt_forward_decl_check.py [--root DIR]
       python -I scripts/qt_forward_decl_check.py --self-test

An elaborated type specifier such as `class QLabel* status_;` inside `namespace mg::gui { ... }` declares
`mg::gui::QLabel` when no `::QLabel` has been declared before it. It compiles only when some earlier Qt header happens
to declare the Qt class, which differs between Qt versions (CI broke on Qt 6.8 while Qt 6.11 accepted it). Write a
global-scope `class QLabel;` (or include the header) at the top of the file and use the plain `QLabel*` instead.

Scans C++ sources and headers under src/, include/ and tests/ (comments, string and character literals and
preprocessor lines are ignored). Reports every `class Q[A-Z]\\w*` / `struct Q[A-Z]\\w*` followed by `*` or `&` whose
enclosing scopes include a namespace (named or anonymous; `extern "C"` blocks are transparent). Global scope, including
members of global-scope classes, is allowed. Exit 0 OK ("qt_forward_decl_check: OK"), 1 defects (one 'ERROR ...' line
each), 2 unreadable input. The self-test runs the checker over tests/fixtures/qt_forward_decl/ (bad.h.txt must report
exactly the lines marked `// EXPECT`, good.h.txt nothing) and requires both outcomes.
"""
import argparse
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SCAN_DIRS = ("src", "include", "tests")
EXTENSIONS = {".h", ".hpp", ".hh", ".hxx", ".inl", ".cpp", ".cc", ".cxx"}
FIXTURES = Path("tests/fixtures/qt_forward_decl")
ELABORATED = re.compile(r"\b(class|struct)\s+(Q[A-Z]\w*)\s*[*&]")
NAMESPACE_HEAD = re.compile(r"(?:\binline\s+)?\bnamespace\b(?:\s+[\w:]+)?\s*$")
EXTERN_HEAD = re.compile(r"\bextern\s*$")


def blank_code(text):
    """Return text with comments, string/char literals and preprocessor lines replaced by spaces (newlines kept)."""
    out = []
    i, n = 0, len(text)
    line_start = True
    while i < n:
        c = text[i]
        if line_start and c in " \t":
            out.append(c)
            i += 1
            continue
        if line_start and c == "#":
            # Preprocessor directive, including backslash continuations.
            while i < n:
                if text[i] == "\\" and i + 1 < n and text[i + 1] == "\n":
                    out.append(" \n")
                    i += 2
                    continue
                if text[i] == "\n":
                    break
                out.append(" ")
                i += 1
            continue
        line_start = False
        if c == "\n":
            out.append(c)
            line_start = True
            i += 1
        elif text.startswith("//", i):
            while i < n and text[i] != "\n":
                out.append(" ")
                i += 1
        elif text.startswith("/*", i):
            end = text.find("*/", i + 2)
            end = n if end < 0 else end + 2
            out.append("".join(ch if ch == "\n" else " " for ch in text[i:end]))
            i = end
        elif c == "R" and i + 1 < n and text[i + 1] == '"' and (i == 0 or not (text[i - 1].isalnum() or text[i - 1] == "_")):
            m = re.match(r'R"([^(\s]*)\(', text[i:])
            if not m:
                out.append(c)
                i += 1
                continue
            close = ")" + m.group(1) + '"'
            end = text.find(close, i + m.end())
            end = n if end < 0 else end + len(close)
            out.append("".join(ch if ch == "\n" else " " for ch in text[i:end]))
            i = end
        elif c in "\"'":
            # A digit separator (1'000) is not a character literal.
            if c == "'" and i > 0 and text[i - 1].isalnum() and i + 1 < n and text[i + 1].isalnum():
                out.append(" ")
                i += 1
                continue
            j = i + 1
            while j < n and text[j] != c and text[j] != "\n":
                j += 2 if text[j] == "\\" else 1
            end = min(j + 1, n)
            out.append("".join(ch if ch == "\n" else " " for ch in text[i:end]))
            i = end
        else:
            out.append(c)
            i += 1
    return "".join(out)


def find_defects(text):
    """Return (line, name) for every elaborated Q-class pointer/reference declared inside a namespace scope."""
    code = blank_code(text)
    hits = {m.start(): m for m in ELABORATED.finditer(code)}
    defects = []
    stack = []  # one entry per open brace: "ns", "transparent" or "other"
    stmt_start = 0
    for i, c in enumerate(code):
        if i in hits and "ns" in stack:
            m = hits[i]
            defects.append((code.count("\n", 0, i) + 1, m.group(2)))
        if c == "{":
            head = code[stmt_start:i].strip()
            if NAMESPACE_HEAD.search(head):
                stack.append("ns")
            elif EXTERN_HEAD.search(head) or head.endswith("extern"):
                stack.append("transparent")
            else:
                stack.append("other")
            stmt_start = i + 1
        elif c == "}":
            if stack:
                stack.pop()
            stmt_start = i + 1
        elif c == ";":
            stmt_start = i + 1
    return defects


def scan(root):
    errors = []
    for d in SCAN_DIRS:
        base = root / d
        if not base.is_dir():
            continue
        for path in sorted(base.rglob("*")):
            if path.suffix.lower() not in EXTENSIONS or not path.is_file():
                continue
            try:
                text = path.read_text(encoding="utf-8", errors="replace")
            except OSError as exc:
                print(f"ERROR unreadable {path}: {exc}")
                sys.exit(2)
            rel = path.relative_to(root).as_posix()
            for line, name in find_defects(text):
                errors.append(f"ERROR {rel}:{line}: elaborated 'class {name}*' inside a namespace declares a "
                              f"namespace-local {name}; forward-declare 'class {name};' at global scope and use "
                              f"'{name}*'")
    return errors


def self_test():
    ok = True
    fix = ROOT / FIXTURES
    try:
        bad = (fix / "bad.h.txt").read_text(encoding="utf-8")
        good = (fix / "good.h.txt").read_text(encoding="utf-8")
    except OSError as exc:
        print(f"ERROR fixture unreadable: {exc}")
        return 2
    expected = sorted(i + 1 for i, line in enumerate(bad.splitlines()) if "// EXPECT" in line)
    got = sorted(line for line, _ in find_defects(bad))
    if not expected:
        print("ERROR self-test: bad fixture marks no expected defect")
        ok = False
    if got != expected:
        print(f"ERROR self-test: bad fixture reported lines {got}, expected {expected}")
        ok = False
    good_hits = find_defects(good)
    if good_hits:
        print(f"ERROR self-test: good fixture reported {good_hits}")
        ok = False
    if ok:
        print(f"self-test: OK ({len(expected)} planted defects reported, clean fixture accepted)")
        return 0
    return 1


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--root", type=Path, default=ROOT)
    ap.add_argument("--self-test", action="store_true")
    args = ap.parse_args()
    if args.self_test:
        return self_test()
    errors = scan(args.root.resolve())
    for e in errors:
        print(e)
    if errors:
        return 1
    print("qt_forward_decl_check: OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
