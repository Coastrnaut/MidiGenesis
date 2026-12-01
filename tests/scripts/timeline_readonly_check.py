#!/usr/bin/env python3
"""MG-432: source scan proving the timeline module is a read model, never a second editable authority.

Usage: python -I tests/scripts/timeline_readonly_check.py <repo root>
Fails if any file under include/midigenesis/timeline or src/timeline includes a workspace header, a Qt header or a
network header, calls a persistence/file-writing function, or defines a toJson/fromJson function (the model is never
persisted). Also requires the module to exist and to be listed in MG_CORE_MODULES (Qt-free core).
Prints 'timeline readonly: OK' on success, one 'ERROR ...' line per violation otherwise.
"""
import re
import sys
from pathlib import Path

FORBIDDEN_INCLUDE = re.compile(r'#\s*include\s*[<"](midigenesis/workspace/|midigenesis/qt/|Q[A-Za-z]|winsock|winhttp|curl/)')
FORBIDDEN_CALL = re.compile(r"\b(saveProject|loadProject|ofstream|fopen|writeFile|CreateFile[AW]?)\b")
FORBIDDEN_DEF = re.compile(r"\b(Json|Result<[^>]*>)\s+(toJson|fromJson)\s*\(")


def self_test() -> list:
    """Negative self-test: every forbidden pattern must be detected, and allowed lines must pass."""
    bad = [(FORBIDDEN_INCLUDE, '#include "midigenesis/workspace/schema.h"'), (FORBIDDEN_INCLUDE, "#include <QWidget>"),
           (FORBIDDEN_INCLUDE, '#include "midigenesis/qt/x.h"'), (FORBIDDEN_CALL, "auto s = saveProject(c, p);"),
           (FORBIDDEN_CALL, "std::ofstream f(path);"), (FORBIDDEN_CALL, "FILE* f = fopen(p, \"w\");"),
           (FORBIDDEN_DEF, "Json toJson(const Timeline& t) {"), (FORBIDDEN_DEF, "Result<Timeline> fromJson(const Json& j);")]
    good = ['#include "midigenesis/core/project.h"', "return sha256Hex(toJson(song).dump());", "Json scopeJson(const RangeSelection& s);"]
    errs = [f"ERROR self-test: not detected: {s}" for rx, s in bad if not rx.search(s)]
    for s in good:
        if FORBIDDEN_INCLUDE.search(s) or FORBIDDEN_CALL.search(s) or FORBIDDEN_DEF.search(s):
            errs.append(f"ERROR self-test: false positive: {s}")
    return errs


def main() -> int:
    root = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parents[2]
    files = sorted((root / "include/midigenesis/timeline").glob("*.h")) + sorted((root / "src/timeline").glob("*.cpp"))
    errs = self_test()
    if not files:
        errs.append("ERROR no timeline sources found")
    cm = (root / "src/CMakeLists.txt").read_text(encoding="utf-8")
    m = re.search(r"set\(MG_CORE_MODULES ([^)]*)\)", cm)
    if not m or "timeline" not in m.group(1).split():
        errs.append("ERROR timeline is not an MG_CORE_MODULES entry")
    for f in files:
        for n, line in enumerate(f.read_text(encoding="utf-8").splitlines(), 1):
            code = line.split("//", 1)[0]
            if FORBIDDEN_INCLUDE.search(code):
                errs.append(f"ERROR {f.relative_to(root)}:{n}: forbidden include: {line.strip()}")
            if FORBIDDEN_CALL.search(code):
                errs.append(f"ERROR {f.relative_to(root)}:{n}: persistence/file call: {line.strip()}")
            if FORBIDDEN_DEF.search(code):
                errs.append(f"ERROR {f.relative_to(root)}:{n}: serialization of the read model: {line.strip()}")
    for e in errs:
        print(e)
    if errs:
        return 1
    print(f"timeline readonly: OK ({len(files)} files)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
