#!/usr/bin/env python3
"""MG-410 oracle: compare the C++ palette (pianoroll_palette_check --dump) with the MG-312 reference checker.

Usage: python -I tests/scripts/pianoroll_palette_oracle.py <pianoroll_palette_check executable> [--program NAME]
The reference is scripts/design_tokens.py (independent Python implementation of WCAG contrast, Machado CVD
simulation, CIELAB and the track_style rule) applied to docs/lab/engineering/rounds/round3/design/tokens.json. Every value must match
within 1e-9 (colours and styles exactly). Prints 'palette oracle: N values compared, 0 mismatches' on success.
"""
import importlib.util
import itertools
import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TOL = 1e-9
VIEWS = ["normal", "protan", "deutan", "tritan"]


def load_reference():
    spec = importlib.util.spec_from_file_location("design_tokens_ref", ROOT / "scripts" / "design_tokens.py")
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def take_program(argv):
    """Removes `--program NAME` from argv (in place) and returns [NAME], or [] without it (runner program name)."""
    if "--program" not in argv:
        return []
    i = argv.index("--program")
    name = argv[i + 1:i + 2]
    del argv[i:i + 2]
    return name


def main(argv):
    program = take_program(argv)
    if len(argv) != 2:
        print("usage: pianoroll_palette_oracle.py <pianoroll_palette_check> [--program NAME]")
        return 2
    ref = load_reference()
    tok = json.loads((ROOT / "docs" / "lab" / "engineering" / "rounds" / "round3" / "design" / "tokens.json").read_text(encoding="utf-8"))
    out = subprocess.run([argv[1], *program, "--dump"], capture_output=True, text=True, timeout=120)
    if out.returncode != 0:
        print(f"ERROR dump exit {out.returncode}: {out.stderr.strip()}")
        return 1
    dump = json.loads(out.stdout)
    tp = tok["trackPalette"]
    compared, errors = 0, []

    def num(what, got, want):
        nonlocal compared
        compared += 1
        if abs(got - want) > TOL:
            errors.append(f"{what}: {got!r} != {want!r}")

    def same(what, got, want):
        nonlocal compared
        compared += 1
        if got != want:
            errors.append(f"{what}: {got!r} != {want!r}")

    for theme in ref.THEMES:
        d = dump["themes"][theme]
        pal = tp[tp["highContrast"]] if theme == "high-contrast" else tp[theme]
        colors = tok["themes"][theme]["colors"]
        canv = [colors[c] for c in tp["canvas"]]
        same(f"{theme} colours", d["colors"], [c.upper() for c in pal])
        same(f"{theme} canvas", d["canvas"], [c.upper() for c in canv])
        for i, c in enumerate(pal):
            for k, cv in enumerate(canv):
                num(f"{theme} contrast[{i}][{k}]", d["contrast"][i][k], ref.contrast(c, cv))
        for v in VIEWS:
            labs = [ref.lab_view(c, v) for c in pal]
            for i, lab in enumerate(labs):
                for k in range(3):
                    num(f"{theme} lab {v}[{i}][{k}]", d["lab"][v][i][k], lab[k])
            best = None
            for i, j in itertools.combinations(range(len(pal)), 2):
                de = ref.delta_e(labs[i], labs[j])
                if best is None or de < best[0]:
                    best = (de, i, j)
            got = d["minDeltaE"][v]
            num(f"{theme} minDeltaE {v}", got[0], best[0])
            same(f"{theme} worst pair {v}", [got[1], got[2]], [best[1], best[2]])
        for tid, (color, pattern, label) in enumerate(d["styles"]):
            want = ref.track_style(tok, tid, theme)
            same(f"{theme} style {tid}", [color, pattern, label], [want["color"].upper(), want["pattern"], want["label"]])
    for e in errors[:20]:
        print("ERROR", e)
    print(f"palette oracle: {compared} values compared, {len(errors)} mismatches")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
