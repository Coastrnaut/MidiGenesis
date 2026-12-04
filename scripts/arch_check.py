#!/usr/bin/env python3
"""MG-143 architecture checker (standard library only, run with `python -I`).

  python -I scripts/arch_check.py [--root DIR]

Checks actual `#include` directives (comments and string literals ignored) and `target_link_libraries`
edges in every CMakeLists.txt against docs/architecture/dependency-rules.json, with link rules applied
transitively over project targets, plus MG-482 construct rules (forbidden constructions such as provider adapters
outside the factory, matched on stripped code lines outside the allowed files), and validates the ADRs the rules cite.
Exit 0 clean, 1 violations (`ARCH <rule> <location> <dependency>` / `ADR <file> <problem>`), 2 IO/rules error.
"""
import argparse
import json
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))  # python -I: make sibling modules importable
import repo_files  # noqa: E402  (git ls-files based enumeration; never walks build trees or worktrees)

REPO = Path(__file__).resolve().parent.parent
SRC_SUFFIXES = {".cpp", ".h", ".hpp", ".cc", ".cxx", ".inl"}
INCLUDE_RE = re.compile(r'^\s*#\s*include\s*[<"]([^>"]+)[>"]')
ADR_SECTIONS = ["## Status", "## Context", "## Decision", "## Consequences", "## Rules"]


def strip_code(text: str) -> list[str]:
    """Return lines with comments and string literals removed (preprocessor lines keep their include target)."""
    out, in_block = [], False
    for line in text.splitlines():
        res, i = [], 0
        while i < len(line):
            if in_block:
                j = line.find("*/", i)
                if j < 0:
                    i = len(line)
                    continue
                in_block, i = False, j + 2
                continue
            if line.startswith("/*", i):
                in_block, i = True, i + 2
                continue
            if line.startswith("//", i):
                break
            ch = line[i]
            if ch == '"' and not INCLUDE_RE.match("".join(res) + line[i:]):
                j = i + 1
                while j < len(line) and line[j] != '"':
                    j += 2 if line[j] == "\\" else 1
                i = j + 1
                continue
            res.append(ch)
            i += 1
        out.append("".join(res))
    return out


_STRIPPED: dict = {}
_DIR_FILES: dict = {}


def stripped_lines(f: Path) -> list:
    """strip_code of a file, memoized: include and construct rules scan the same file up to ~7 times."""
    key = str(f)
    if key not in _STRIPPED:
        _STRIPPED[key] = strip_code(f.read_text(encoding="utf-8", errors="replace"))
    return _STRIPPED[key]


def dir_files(d: Path) -> list:
    """sorted(d.rglob("*")) memoized per directory (several rules share a layer path)."""
    key = str(d)
    if key not in _DIR_FILES:
        _DIR_FILES[key] = sorted(d.rglob("*"))
    return _DIR_FILES[key]


def link_edges(root: Path) -> dict:
    edges = {}
    for cm in repo_files.find(root, names="CMakeLists.txt"):
        rel = cm.relative_to(root).as_posix()
        if rel.startswith(("build/", ".claude/", "out/")):
            continue
        text = re.sub(r"#[^\n]*", "", cm.read_text(encoding="utf-8", errors="replace"))
        for m in re.finditer(r"target_link_libraries\s*\(([^)]*)\)", text, re.S):
            toks = m.group(1).split()
            if not toks:
                continue
            tgt = toks[0]
            deps = [t for t in toks[1:] if t not in ("PUBLIC", "PRIVATE", "INTERFACE") and not t.startswith("$<")]
            edges.setdefault(tgt, []).extend(deps)
    return edges


def closure(edges: dict, start: str) -> list:
    seen, stack, order = set(), list(edges.get(start, [])), []
    while stack:
        d = stack.pop(0)
        if d in seen:
            continue
        seen.add(d)
        order.append(d)
        stack.extend(edges.get(d, []))
    return order


def check_adrs(root: Path, rules: dict, problems: list):
    adr_dir = root / "docs" / "architecture" / "adr"
    adrs = {p.stem: p for p in adr_dir.glob("*.md")} if adr_dir.is_dir() else {}
    all_rules = rules.get("include_rules", []) + rules.get("link_rules", []) + rules.get("construct_rules", [])
    for stem, p in sorted(adrs.items()):
        text = p.read_text(encoding="utf-8", errors="replace")
        for sec in ADR_SECTIONS:
            if sec not in text:
                problems.append(f"ADR {stem} missing section '{sec}'")
        status = text.split("## Status", 1)[-1].split("##", 1)[0] if "## Status" in text else ""
        if "Accepted" not in status:
            problems.append(f"ADR {stem} status is not Accepted")
        listed = set(re.findall(r"^-\s+([a-z0-9-]+)\s*$", text.split("## Rules", 1)[-1], re.M)) if "## Rules" in text else set()
        for r in all_rules:
            if r.get("adr") == stem and r["id"] not in listed:
                problems.append(f"ADR {stem} does not list rule {r['id']}")
    for r in all_rules:
        if r.get("adr") not in adrs:
            problems.append(f"ARCH {r['id']} rules-file cites missing ADR {r.get('adr')}")
    return adrs


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--root")
    a = ap.parse_args()
    root = Path(a.root).resolve() if a.root else REPO
    try:
        rules = json.loads((root / "docs" / "architecture" / "dependency-rules.json").read_text(encoding="utf-8"))
    except (OSError, ValueError) as e:
        print(f"cannot read rules: {e}")
        return 2
    problems = []
    files = 0
    layers = rules["layers"]
    for rule in rules.get("include_rules", []):
        pats = [re.compile(p) for p in rule["forbid"]]
        for base in layers[rule["layer"]]["paths"]:
            d = root / base
            if not d.is_dir():
                continue  # future module: rule inert until it exists
            for f in dir_files(d):
                if f.suffix.lower() not in SRC_SUFFIXES or not f.is_file():
                    continue
                files += 1
                for n, line in enumerate(stripped_lines(f), 1):
                    m = INCLUDE_RE.match(line)
                    if m and any(p.search(m.group(1)) for p in pats):
                        problems.append(f"ARCH {rule['id']} {f.relative_to(root).as_posix()}:{n} {m.group(1)}")
    edges = link_edges(root)
    for rule in rules.get("link_rules", []):
        pats = [re.compile(p) for p in rule["forbid"]]
        for tgt in rule["targets"]:
            if tgt not in edges:
                continue  # target not defined (yet)
            deps = closure(edges, tgt) if rule.get("transitive") else edges[tgt]
            for dep in deps:
                if any(p.search(dep) for p in pats):
                    problems.append(f"ARCH {rule['id']} target:{tgt} {dep}")
    # MG-482 construct rules: forbidden constructions (regex over comment- and string-stripped code) outside the
    # allowed files, e.g. provider adapters outside the factory or network objects outside the guarded transport.
    for rule in rules.get("construct_rules", []):
        pats = [re.compile(p) for p in rule["patterns"]]
        allow = set(rule.get("allow", []))
        for base in rule["paths"]:
            d = root / base
            if not d.is_dir():
                continue
            for f in dir_files(d):
                if f.suffix.lower() not in SRC_SUFFIXES or not f.is_file():
                    continue
                rel = f.relative_to(root).as_posix()
                if rel in allow or rel.startswith(("build/", ".claude/", "out/")):
                    continue
                files += 1
                for n, line in enumerate(stripped_lines(f), 1):
                    if rule.get("skip_preprocessor") and line.lstrip().startswith("#"):
                        continue
                    for p in pats:
                        m = p.search(line)
                        if m:
                            problems.append(f"ARCH {rule['id']} {rel}:{n} {m.group(0).strip()}")
                            break
    adrs = check_adrs(root, rules, problems)
    for p in problems:
        print(p)
    nrules = len(rules.get("include_rules", [])) + len(rules.get("link_rules", [])) + len(rules.get("construct_rules", []))
    if problems:
        print(f"{len(problems)} architecture problem(s)")
        return 1
    print(f"architecture clean ({files} source files, {nrules} rules, {len(adrs)} ADRs, {len(edges)} linked targets)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
