#!/usr/bin/env python3
"""MG-312: design-token checker and contrast report for docs/lab/engineering/rounds/round3/design.

Usage:
  python -I scripts/design_tokens.py check  [--root DIR]  # exit 0 ok, 1 defects, 2 unreadable
  python -I scripts/design_tokens.py report [--root DIR]  # rewrite the generated tables in design-system.md
Computes WCAG 2.2 contrast ratios (relative luminance with sRGB threshold 0.04045, weights 0.2126/0.7152/0.0722;
(L1+0.05)/(L2+0.05)) for every declared pair in every theme, checks the track palettes against the roll canvases
and for separation under normal vision and Machado et al. (2009) severity-1.0 protan/deutan/tritan simulation
(CIELAB D65, delta E 1976), and validates typography, spacing, sizes, motion, status tokens, Qt and Windows
mappings and the original icon files. Standard library only; no network. Ratios are design targets, not a
conformance claim.
"""
import argparse
import itertools
import json
import re
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
THEMES = ["light", "dark", "high-contrast"]
THRESH = {"text": 4.5, "large-text": 3.0, "ui": 3.0}
THRESH_HC = {"text": 7.0, "large-text": 4.5, "ui": 4.5}
PALETTE_LEN, PALETTE_MIN_CONTRAST, PALETTE_MIN_DE = 12, 3.0, 15.0
STATUS = {"saved": "Saved", "saving": "Saving", "notSaved": "Not saved", "saveFailed": "Save failed", "offline": "Offline",
          "draft": "Draft", "accepted": "Accepted", "proposal": "Proposal", "uncertain": "Uncertain", "locked": "Locked"}
QT_ROLES = {"Window", "WindowText", "Base", "AlternateBase", "ToolTipBase", "ToolTipText", "PlaceholderText", "Text",
            "Button", "ButtonText", "BrightText", "Light", "Midlight", "Dark", "Mid", "Shadow", "Highlight",
            "HighlightedText", "Link", "LinkVisited", "Accent"}
WIN_COLORS = {"WindowColor", "WindowTextColor", "HotlightColor", "GrayTextColor", "HighlightTextColor", "HighlightColor",
              "ButtonTextColor", "ButtonFaceColor"}
CVD = {
    "protan": [[0.152286, 1.052583, -0.204868], [0.114503, 0.786281, 0.099216], [-0.003882, -0.048116, 1.051998]],
    "deutan": [[0.367322, 0.860646, -0.227968], [0.280085, 0.672501, 0.047413], [-0.011820, 0.042940, 0.968881]],
    "tritan": [[1.255528, -0.076749, -0.178779], [-0.078411, 0.930809, 0.147602], [0.004733, 0.691367, 0.303900]],
}
HEX = re.compile(r"^#[0-9A-Fa-f]{6}$")
BEGIN, END = "<!-- contrast:begin -->", "<!-- contrast:end -->"
SVG_NS = "{http://www.w3.org/2000/svg}"


def _lin(c8):
    c = c8 / 255.0
    return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4


def rgb(h):
    return [int(h[i:i + 2], 16) for i in (1, 3, 5)]


def luminance(h):
    r, g, b = (_lin(x) for x in rgb(h))
    return 0.2126 * r + 0.7152 * g + 0.0722 * b


def contrast(a, b):
    la, lb = luminance(a), luminance(b)
    hi, lo = max(la, lb), min(la, lb)
    return (hi + 0.05) / (lo + 0.05)


def _lab(r, g, b):
    x = 0.4124 * r + 0.3576 * g + 0.1805 * b
    y = 0.2126 * r + 0.7152 * g + 0.0722 * b
    z = 0.0193 * r + 0.1192 * g + 0.9505 * b

    def f(t):
        return t ** (1 / 3) if t > 216 / 24389 else (24389 / 27 * t + 16) / 116
    fx, fy, fz = f(x / 0.95047), f(y / 1.0), f(z / 1.08883)
    return 116 * fy - 16, 500 * (fx - fy), 200 * (fy - fz)


def lab_view(h, view):
    v = [_lin(x) for x in rgb(h)]
    if view != "normal":
        m = CVD[view]
        v = [min(1.0, max(0.0, sum(m[i][j] * v[j] for j in range(3)))) for i in range(3)]
    return _lab(*v)


def delta_e(a, b):
    return sum((x - y) ** 2 for x, y in zip(a, b)) ** 0.5


def paths(root):
    d = Path(root) / "docs" / "lab" / "engineering" / "rounds" / "round3" / "design"
    return d / "tokens.json", d / "design-system.md", d / "icons"


def all_pairs(tok):
    """Declared pairs plus status colours as text on window and base."""
    pairs = list(tok.get("pairs", []))
    for sid, s in tok.get("status", {}).items():
        for bg in ("window", "base"):
            pairs.append({"fg": s.get("color", ""), "bg": bg, "kind": "text", "use": f"status {sid}"})
    return pairs


def evaluate(tok):
    """Return (errors, rows) where rows are (theme, fg, bg, kind, ratio, threshold) for the report."""
    errs, rows = [], []
    themes = tok.get("themes", {})
    for t in THEMES:
        if t not in themes or not isinstance(themes[t].get("colors"), dict):
            errs.append(f"ERROR theme {t}: missing")
    if errs:
        return errs, rows
    names = {t: set(themes[t]["colors"]) for t in THEMES}
    ref = names["light"]
    for t in THEMES:
        for n in sorted(ref ^ names[t]):
            errs.append(f"ERROR theme {t}: token '{n}' not defined in every theme")
        for n, v in themes[t]["colors"].items():
            if not HEX.match(str(v)):
                errs.append(f"ERROR schema {t}.{n}: '{v}' is not #RRGGBB")
    if errs:
        return errs, rows
    for p in all_pairs(tok):
        fg, bg, kind = p.get("fg"), p.get("bg"), p.get("kind")
        if fg not in ref or bg not in ref:
            errs.append(f"ERROR schema pair {fg}/{bg}: unknown token")
            continue
        if kind == "exempt":
            if "disabled" not in fg.lower():
                errs.append(f"ERROR schema pair {fg}/{bg}: only disabled tokens may be exempt")
            for t in THEMES:
                rows.append((t, fg, bg, kind, contrast(themes[t]["colors"][fg], themes[t]["colors"][bg]), 0.0))
            continue
        if kind not in THRESH:
            errs.append(f"ERROR schema pair {fg}/{bg}: kind '{kind}' not in text, large-text, ui, exempt")
            continue
        for t in THEMES:
            th = (THRESH_HC if t == "high-contrast" else THRESH)[kind]
            r = contrast(themes[t]["colors"][fg], themes[t]["colors"][bg])
            rows.append((t, fg, bg, kind, r, th))
            if r < th:
                errs.append(f"ERROR contrast {t} {fg}/{bg}: {r:.3f} < {th} ({kind})")
    declared = {(p.get("fg"), p.get("bg"), p.get("kind")) for p in tok.get("pairs", [])}
    for bg in ("window", "base"):
        if ("focus", bg, "ui") not in declared:
            errs.append(f"ERROR contrast focus/{bg}: focus ring pair (ui) must be declared")
    return errs, rows


def check_palette(tok):
    errs, stats = [], {}
    tp = tok.get("trackPalette", {})
    themes = tok["themes"]
    canv = tp.get("canvas", [])
    if not canv or any(c not in themes["light"]["colors"] for c in canv):
        errs.append("ERROR palette canvas: canvas tokens missing or unknown")
        return errs, stats
    if len(tp.get("patterns", [])) != 4:
        errs.append("ERROR palette patterns: exactly 4 patterns required")
    for name in ("light", "dark"):
        pal = tp.get(name, [])
        if len(pal) != PALETTE_LEN:
            errs.append(f"ERROR palette {name}: {len(pal)} colours, {PALETTE_LEN} required")
        bad = [c for c in pal if not HEX.match(str(c))]
        if bad:
            errs.append(f"ERROR palette {name}: malformed colours {bad}")
            continue
        uses = [t for t in THEMES if (tp.get("highContrast") == name and t == "high-contrast") or t == name]
        for t in uses:
            for i, c in enumerate(pal):
                for cv in canv:
                    r = contrast(c, themes[t]["colors"][cv])
                    if r < PALETTE_MIN_CONTRAST:
                        errs.append(f"ERROR palette {name}[{i}] {c} on {t}.{cv}: {r:.3f} < {PALETTE_MIN_CONTRAST}")
        worst = None
        for view in ("normal", "protan", "deutan", "tritan"):
            labs = [lab_view(c, view) for c in pal]
            for i, j in itertools.combinations(range(len(pal)), 2):
                d = delta_e(labs[i], labs[j])
                if worst is None or d < worst[0]:
                    worst = (d, view, i, j)
                if d < PALETTE_MIN_DE:
                    errs.append(f"ERROR cvd {name} {view}: colours {i} and {j} differ by dE {d:.1f} < {PALETTE_MIN_DE}")
        if worst:
            stats[name] = worst
    return errs, stats


def track_style(tok, track_id, theme):
    """FR-005/FR-013: colour and pattern depend only on the stable track ID, never on list position."""
    tp = tok["trackPalette"]
    pal = tp[tp["highContrast"]] if theme == "high-contrast" else tp[theme]
    return {"color": pal[track_id % len(pal)], "pattern": tp["patterns"][(track_id // len(pal)) % len(tp["patterns"])],
            "label": str(track_id)}


def check_icon(path):
    errs = []
    try:
        root_el = ET.fromstring(path.read_text(encoding="utf-8"))
    except (OSError, ET.ParseError) as e:
        return [f"ERROR icon {path.name}: unreadable ({e})"]
    if root_el.get("viewBox") != "0 0 16 16":
        errs.append(f"ERROR icon {path.name}: viewBox must be '0 0 16 16'")
    if root_el.find(f"{SVG_NS}title") is None:
        errs.append(f"ERROR icon {path.name}: <title> missing")
    for el in root_el.iter():
        tag = el.tag.replace(SVG_NS, "")
        if tag in ("image", "text", "foreignObject", "use", "font", "style", "script"):
            errs.append(f"ERROR icon {path.name}: element <{tag}> not allowed (original paths only)")
        for k, v in el.attrib.items():
            if k.endswith("href"):
                errs.append(f"ERROR icon {path.name}: external reference '{v}'")
            if k in ("fill", "stroke") and v not in ("currentColor", "none"):
                errs.append(f"ERROR icon {path.name}: {k}='{v}' (only currentColor or none)")
    return errs


def check_rest(tok, icon_dir):
    errs = []
    for n, s in tok.get("typography", {}).get("ramp", {}).items():
        if s.get("size", 0) < 12:
            errs.append(f"ERROR type {n}: size {s.get('size')} below 12 px")
        if s.get("weight") not in (400, 600):
            errs.append(f"ERROR type {n}: weight must be 400 or 600")
        if s.get("line", 0) < s.get("size", 0):
            errs.append(f"ERROR type {n}: line height below size")
    for n, v in tok.get("spacing", {}).items():
        if not isinstance(v, int) or v % 4:
            errs.append(f"ERROR spacing {n}: {v} is not a multiple of 4")
    sz = tok.get("sizes", {})
    if sz.get("controlMin", 0) < 24:
        errs.append(f"ERROR size controlMin: {sz.get('controlMin')} below 24 px")
    if sz.get("control", 0) < sz.get("controlMin", 0):
        errs.append("ERROR size control: below controlMin")
    for n, m in tok.get("motion", {}).items():
        if m.get("reducedMs") != 0:
            errs.append(f"ERROR motion {n}: reducedMs must be 0")
    icons = tok.get("icons", {})
    for n, ic in icons.items():
        p = icon_dir / ic.get("file", "")
        if not ic.get("meaning"):
            errs.append(f"ERROR icon {n}: meaning missing")
        if not p.is_file():
            errs.append(f"ERROR icon {n}: file {ic.get('file')} missing")
        else:
            errs += check_icon(p)
    st = tok.get("status", {})
    for sid, label in STATUS.items():
        s = st.get(sid)
        if not s:
            errs.append(f"ERROR status {sid}: missing")
            continue
        if s.get("label") != label:
            errs.append(f"ERROR status {sid}: label '{s.get('label')}' must be '{label}' (MG-310 glossary)")
        if s.get("icon") not in icons:
            errs.append(f"ERROR status {sid}: icon '{s.get('icon')}' not in icon inventory")
    ref = set(tok["themes"]["light"]["colors"])
    for role, token in tok.get("qt", {}).items():
        if role not in QT_ROLES:
            errs.append(f"ERROR qt {role}: not a QPalette colour role")
        if token not in ref:
            errs.append(f"ERROR qt {role}: token '{token}' unknown")
    win = tok.get("windowsHighContrast", {})
    for n in sorted(ref):
        if n not in win:
            errs.append(f"ERROR qt windowsHighContrast {n}: no Windows system colour mapping")
        elif win[n] not in WIN_COLORS:
            errs.append(f"ERROR qt windowsHighContrast {n}: '{win[n]}' is not a contrast-theme system colour")
    return errs


def report_text(tok, rows, stats):
    out = [BEGIN, "", "Generated by `python -I scripts/design_tokens.py report`; do not edit by hand.", "",
           "| Theme | Foreground | Background | Kind | Ratio | Required |", "|---|---|---|---|---|---|"]
    for t, fg, bg, kind, r, th in rows:
        out.append(f"| {t} | {fg} | {bg} | {kind} | {r:.2f}:1 | {'exempt' if kind == 'exempt' else f'{th}:1'} |")
    out += ["", "| Palette | Index | Colour | Lowest canvas contrast |", "|---|---|---|---|"]
    tp, themes = tok["trackPalette"], tok["themes"]
    for name in ("light", "dark"):
        uses = [t for t in THEMES if t == name or (t == "high-contrast" and tp.get("highContrast") == name)]
        for i, c in enumerate(tp[name]):
            low = min(contrast(c, themes[t]["colors"][cv]) for t in uses for cv in tp["canvas"])
            out.append(f"| {name} | {i} | {c} | {low:.2f}:1 |")
    out.append("")
    for name, (d, view, i, j) in sorted(stats.items()):
        out.append(f"- {name} palette: smallest colour difference dE {d:.1f} ({view} view, colours {i} and {j}); "
                   f"required {PALETTE_MIN_DE}.")
    out += ["", END]
    return "\n".join(out)


def run(root, write):
    tp, doc, icon_dir = paths(root)
    tok = json.loads(tp.read_text(encoding="utf-8"))
    errs, rows = evaluate(tok)
    if any(e.startswith("ERROR theme") for e in errs):
        return errs, 0, 0.0, 0.0
    perrs, stats = check_palette(tok)
    errs += perrs + check_rest(tok, icon_dir)
    text = doc.read_text(encoding="utf-8")
    gen = report_text(tok, rows, stats) if not perrs or stats else ""
    if BEGIN not in text or END not in text:
        errs.append("ERROR stale design-system.md: generated section markers missing")
    else:
        cur = text[text.index(BEGIN):text.index(END) + len(END)]
        if write:
            doc.write_text(text.replace(cur, gen), encoding="utf-8", newline="\n")
        elif cur != gen:
            errs.append("ERROR stale design-system.md: contrast table differs from the tokens (run report)")
    ratios = [r for (_, _, _, k, r, _) in rows if k != "exempt"]
    mde = min((s[0] for s in stats.values()), default=0.0)
    return errs, len(ratios), min(ratios, default=0.0), mde


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("cmd", choices=["check", "report"])
    ap.add_argument("--root", type=Path, default=ROOT)
    a = ap.parse_args(argv)
    try:
        errs, n, mn, mde = run(a.root, a.cmd == "report")
    except (OSError, ValueError, KeyError, TypeError) as e:
        print(f"ERROR cannot read design tokens: {e}")
        return 2
    if a.cmd == "report":
        errs = [e for e in errs if not e.startswith("ERROR stale")]
    for e in errs:
        print(e)
    print(f"design tokens: 3 themes, {n} pairs checked, min ratio {mn:.2f}, palette min dE {mde:.1f}, {len(errs)} defects")
    return 1 if errs else 0


if __name__ == "__main__":
    sys.exit(main())
