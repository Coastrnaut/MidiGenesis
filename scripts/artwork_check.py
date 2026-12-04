#!/usr/bin/env python3
"""MG-403: no copied artwork in the studio.

Usage: python -I scripts/artwork_check.py [--root DIR]
Checks, offline and read-only:
  sources   no image, icon, cursor, font or Qt resource files under src/ and include/ (the studio draws its icons from
            the embedded MG-312 drawings; anything else would be artwork of unknown origin)
  icons     docs/lab/engineering/rounds/round3/design/icons holds exactly the icons named in docs/lab/engineering/rounds/round3/design/tokens.json (icons.*.file),
            each an SVG titled "(MidiGenesis original icon, MG-312)" with a 16x16 view box and only currentColor paint
Exit 0 ok ("artwork check: ... 0 defects"), 1 defects (one 'ERROR <rule>: ...' line each).
"""
import argparse
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BANNED = {".png", ".jpg", ".jpeg", ".gif", ".bmp", ".ico", ".cur", ".svg", ".webp", ".tif", ".tiff", ".ttf", ".otf",
          ".woff", ".woff2", ".qrc", ".rc", ".icns"}
TITLE = "(MidiGenesis original icon, MG-312)"


def check(root: Path):
    errs = []
    scanned = 0
    for top in ("src", "include"):
        base = root / top
        if not base.is_dir():
            continue
        for p in sorted(base.rglob("*")):
            if p.is_file():
                scanned += 1
                if p.suffix.lower() in BANNED:
                    errs.append(f"ERROR sources: {p.relative_to(root).as_posix()} is an artwork or resource file")
    tokens = json.loads((root / "docs" / "lab" / "engineering" / "rounds" / "round3" / "design" / "tokens.json").read_text(encoding="utf-8"))
    named = {v["file"] for v in tokens.get("icons", {}).values()}
    icon_dir = root / "docs" / "lab" / "engineering" / "rounds" / "round3" / "design" / "icons"
    present = {p.name for p in icon_dir.glob("*") if p.is_file()}
    for extra in sorted(present - named):
        errs.append(f"ERROR icons: {extra} is not a token icon")
    for missing in sorted(named - present):
        errs.append(f"ERROR icons: {missing} named in tokens.json is missing")
    for name in sorted(present & named):
        text = (icon_dir / name).read_text(encoding="utf-8")
        if TITLE not in text:
            errs.append(f"ERROR icons: {name} is not titled as a MidiGenesis original MG-312 icon")
        if 'viewBox="0 0 16 16"' not in text:
            errs.append(f"ERROR icons: {name} does not use the 16x16 grid")
        for paint in re.findall(r'(?:fill|stroke)="([^"]*)"', text):
            if paint not in ("none", "currentColor"):
                errs.append(f"ERROR icons: {name} paints with {paint} (only currentColor)")
        if re.search(r"<(image|use|script|foreignObject)\b", text) or "href" in text:
            errs.append(f"ERROR icons: {name} embeds or links other content")
    return errs, scanned, len(present & named)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", type=Path, default=ROOT)
    a = ap.parse_args()
    errs, scanned, icons = check(a.root)
    for e in errs:
        print(e)
    print(f"artwork check: {scanned} source files scanned, {icons} original icons, {len(errs)} defects")
    return 1 if errs else 0


if __name__ == "__main__":
    sys.exit(main())
