#!/usr/bin/env python3
"""MG-311: render and check the Studio 2.0 conceptual wireframes.

Usage:
  python -I scripts/ux_wireframes.py render [--root DIR]   # screens.json -> 14 SVGs + generated section of wireframes.md
  python -I scripts/ux_wireframes.py check  [--root DIR]   # validate files; exit 0 ok, 1 defects, 2 unreadable input
The layout specifications in docs/lab/engineering/rounds/round3/ux/wireframes/screens.json are written by hand; this script only draws them
with the documented responsive rules. Output is deterministic; check re-renders in memory and fails on any drift.
Neutral greys only, text >= 12 px. No network, standard library only.
"""
import argparse
import json
import re
import sys
import xml.etree.ElementTree as ET
from pathlib import Path


ROOT = Path(__file__).resolve().parent.parent

# Private copy of the capability-map table parser of the former scripts/ux_capability_check.py (MG-844 ported that
# check to `mg_repo_check ux-capability`); this script only reads the rows.
HEADER = ["Object", "Kind", "Current location", "Workspace", "Level", "Discovery path", "Steps", "Notes"]
ROW = re.compile(r"^\|\s*`([^`]+)`\s*\|")


def parse_map(text):
    rows, errs, header_ok = [], [], False
    for n, line in enumerate(text.splitlines(), 1):
        s = line.strip()
        if s.startswith("| Object |"):
            cells = [c.strip() for c in s.strip("|").split("|")]
            header_ok = cells == HEADER
            if not header_ok:
                errs.append(f"ERROR field header: line {n} must be '| {' | '.join(HEADER)} |'")
            continue
        m = ROW.match(s)
        if not m:
            continue
        cells = [c.strip() for c in s.strip("|").split("|")]
        if len(cells) != len(HEADER):
            errs.append(f"ERROR field {m.group(1)}: line {n} has {len(cells)} cells, expected {len(HEADER)}")
            continue
        rows.append({"object": m.group(1), "kind": cells[1], "current": cells[2], "workspace": cells[3],
                     "level": cells[4], "path": cells[5], "steps": cells[6], "notes": cells[7], "line": n})
    if not header_ok:
        errs.append("ERROR field header: capability table header not found")
    return rows, errs

SIZES = [(1280, 720), (1920, 1080)]
SCREENS = ["compose", "edit", "arrange", "analyze", "history", "first-run", "recovery"]
WORKSPACES = ["compose", "edit", "arrange", "analyze", "history"]
LABEL = "Conceptual wireframe — not built UI"
HEADER_FULL = ["song", "revision", "save", "state", "tasks", "transport", "tempo"]
HEADER_REDUCED = ["song", "save", "transport"]
MIN_CALLOUTS = 5
MIN_FONT = 12
KEYWORDS = {"recovery": ["nothing is sent", "new revision", "retry", "discard"], "first-run": ["offline", "consent"]}
SVG_NS = "http://www.w3.org/2000/svg"
BEGIN, END = "<!-- wireframes:begin -->", "<!-- wireframes:end -->"

# Neutral palette (greys only; status uses text and shape).
BG, REGION, ELEM, STROKE, TEXT, TEXT2, MARK = "#FFFFFF", "#EFEFEF", "#FFFFFF", "#6B6B6B", "#1F1F1F", "#4D4D4D", "#1F1F1F"
HEADER_H, TABS_H, STATUS_H = 56, 36, 28


def esc(s):
    return s.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;").replace('"', "&quot;")


class Canvas:
    def __init__(self):
        self.parts = []

    def rect(self, x, y, w, h, fill=ELEM, stroke=STROKE, dash=False, rx=2, extra="", sw=1):
        d = ' stroke-dasharray="6 4"' if dash else ""
        self.parts.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{rx}" fill="{fill}" stroke="{stroke}"'
                          f' stroke-width="{sw}"{d}{extra}/>')

    def text(self, x, y, s, size=12, weight="normal", fill=TEXT, anchor="start", extra=""):
        self.parts.append(f'<text x="{x}" y="{y}" font-family="Segoe UI, sans-serif" font-size="{size}"'
                          f' font-weight="{weight}" fill="{fill}" text-anchor="{anchor}"{extra}>{esc(s)}</text>')

    def raw(self, s):
        self.parts.append(s)


def wrap(s, width_px, size=12):
    cap = max(10, int(width_px / (size * 0.56)))
    words, lines, cur = s.split(), [], ""
    for w in words:
        if cur and len(cur) + 1 + len(w) > cap:
            lines.append(cur)
            cur = w
        else:
            cur = (cur + " " + w).strip()
    if cur:
        lines.append(cur)
    return lines


def header(cv, W, scr, boxes):
    cv.rect(0, 0, W, HEADER_H, fill=REGION, rx=0)
    items = HEADER_FULL if scr.get("header", "full") == "full" else HEADER_REDUCED
    h = scr.get("headerText", {})
    texts = {
        "song": h.get("song", "Untitled song · Version: Unnamed version"),
        "revision": h.get("revision", "Revision 42 · 10:14"),
        "save": h.get("save", "Saved"),
        "state": h.get("state", "Accepted"),
        "tasks": h.get("tasks", "Tasks: 0 queued · 0 running"),
        "transport": "Play  Stop  Loop  17:1",
        "tempo": h.get("tempo", "96 BPM · A minor · 4/4"),
    }
    widths = {"song": 0.24, "revision": 0.11, "save": 0.09, "state": 0.09, "tasks": 0.17, "transport": 0.14, "tempo": 0.16}
    scale = 1.0 / sum(widths[i] for i in items)
    x = 8
    for it in items:
        w = int((W - 16) * widths[it] * scale) - 8
        cv.raw(f'<g class="header-item" data-item="{it}">')
        cv.rect(x, 10, w, 36)
        if it == "save":  # shape marker plus text: check mark for Saved
            cv.raw(f'<path d="M{x + 10} {28} l5 6 l10 -12" fill="none" stroke="{MARK}" stroke-width="2"/>')
            cv.text(x + 32, 33, texts[it], weight="600")
        elif it == "state":  # filled square = accepted, dashed square = draft
            dashed = texts[it].lower().startswith("draft")
            cv.rect(x + 10, 21, 12, 12, fill=ELEM if dashed else MARK, stroke=MARK, dash=dashed, rx=0)
            cv.text(x + 30, 33, texts[it], weight="600")
        else:
            cv.text(x + 10, 33, texts[it])
        cv.raw("</g>")
        boxes["hdr-" + it] = (x, 10, w, 36)
        x += w + 8
    if scr.get("header", "full") == "full":
        y = HEADER_H
        cv.rect(0, y, W, TABS_H, fill=BG, rx=0)
        tx = 8
        for i, name in enumerate(["Compose", "Edit", "Arrange", "Analyze", "History"]):
            active = scr.get("workspace") == name
            cv.rect(tx, y + 4, 120, 28, fill=REGION if active else ELEM)
            cv.text(tx + 60, y + 23, f"{name} Ctrl+{i + 1}", weight="600" if active else "normal", anchor="middle")
            tx += 128
        boxes["hdr-tabs"] = (8, y + 4, tx - 16, 28)
        cv.rect(W - 420, y + 4, 200, 28)
        cv.text(W - 410, y + 23, "Search commands (Ctrl+K)", fill=TEXT2)
        boxes["hdr-search"] = (W - 420, y + 4, 200, 28)
        cv.rect(W - 212, y + 4, 204, 28)
        lvl = scr.get("level", "AI-first")
        cv.text(W - 202, y + 23, f"Level: {lvl} (Ctrl+Shift+L)")
        boxes["hdr-level"] = (W - 212, y + 4, 204, 28)


def draw_element(cv, el, x, y, w, h):
    k, label = el["kind"], el.get("label", "")
    if k == "button":
        cv.rect(x, y, w, h, rx=4)
        cv.text(x + w // 2, y + h // 2 + 5, label, weight="600", anchor="middle")
    elif k == "text":
        for i, line in enumerate(wrap(label, w)):
            cv.text(x, y + 16 + 18 * i, line)
    elif k == "tabs":
        parts = label.split("|")
        tw = max(60, (w - 4 * (len(parts) - 1)) // max(1, len(parts)))
        for i, p in enumerate(parts):
            cv.rect(x + i * (tw + 4), y, tw, h, fill=REGION if i == 0 else ELEM)
            cv.text(x + i * (tw + 4) + 8, y + h // 2 + 5, p.strip())
    elif k == "banner":
        cv.raw(f'<g class="banner" data-id="{el["id"]}">')
        cv.rect(x, y, w, h, stroke=MARK, sw=3)
        cv.raw(f'<path d="M{x + 14} {y + 30} l10 -18 l10 18 z" fill="none" stroke="{MARK}" stroke-width="2"/>')
        for i, line in enumerate(label.split("|")):
            cv.text(x + 44, y + 22 + 18 * i, line.strip(), weight="600" if i == 0 else "normal")
        cv.raw("</g>")
    else:
        cv.rect(x, y, w, h, dash=el.get("dashed", False))
        cv.text(x + 10, y + 20, label, weight="600")
        if k == "list":
            for i, line in enumerate(el.get("items", [])):
                if y + 44 + 22 * i > y + h - 8:
                    break
                cv.rect(x + 10, y + 30 + 22 * i, w - 20, 18, fill=REGION, stroke=REGION)
                cv.text(x + 16, y + 44 + 22 * i, line)
        elif k == "roll":
            rows = max(4, (h - 40) // 16)
            for r in range(rows):
                cv.raw(f'<line x1="{x + 40}" y1="{y + 32 + 16 * r}" x2="{x + w - 8}" y2="{y + 32 + 16 * r}" stroke="{REGION}"/>')
            cv.rect(x + 8, y + 32, 28, rows * 16 - 8, fill=REGION, stroke=STROKE)
            seed = sum(map(ord, el["id"]))
            for i in range(min(18, (w - 60) // 50)):
                nx = x + 48 + i * 50 + (seed * (i + 3)) % 17
                ny = y + 36 + ((seed + i * 7) % max(1, rows - 1)) * 16
                ghost = i % 3 == 2
                cv.rect(nx, ny, 40, 10, fill=ELEM if ghost else STROKE, stroke=STROKE, dash=ghost, rx=1)
        elif k == "timeline":
            secs = el.get("items", ["Intro", "Verse", "Chorus", "Verse", "Chorus", "Outro"])
            sw = (w - 20) // max(1, len(secs))
            for i, s in enumerate(secs):
                cv.rect(x + 10 + i * sw, y + 30, sw - 6, max(24, h - 44), fill=REGION)
                cv.text(x + 16 + i * sw, y + 48, s)
        for i, line in enumerate(el.get("lines", [])):
            cv.text(x + 10, y + 40 + 18 * i, line, fill=TEXT2)


def layout_region(cv, elems, x, y, w, h, boxes, as_tabs=None):
    """Stack elements vertically; buttons/tabs/text take fixed heights, panels share the rest."""
    if as_tabs:
        tw = max(70, (w - 8) // len(as_tabs))
        for i, el in enumerate(as_tabs):
            cv.rect(x + 4 + i * tw, y + 4, tw - 4, 28, fill=REGION if i == 0 else ELEM)
            cv.text(x + 12 + i * tw, y + 23, el.get("tab", el.get("label", ""))[:max(4, tw // 8)])
            boxes[el["id"]] = (x + 4 + i * tw, y + 4, tw - 4, 28)
        y += 36
        h -= 36
    fixed = {"button": 32, "tabs": 32, "text": 40, "banner": 76}
    flex = [e for e in elems if e["kind"] not in fixed]
    used = sum(fixed[e["kind"]] for e in elems if e["kind"] in fixed) + 8 * (len(elems) + 1)
    each = max(40, (h - used) // max(1, len(flex)))
    cy = y + 8
    for el in elems:
        eh = fixed.get(el["kind"], each)
        draw_element(cv, el, x + 8, cy, w - 16, eh)
        boxes[el["id"]] = (x + 8, cy, w - 16, eh)
        cy += eh + 8


def collapsed_ids(scr, W):
    """Responsive rule (FR-006): below 1600 px, bottom panels and collapsible right panels become tabs."""
    if W >= 1600:
        return []
    reg = scr.get("regions", {})
    return [e["id"] for e in reg.get("bottom", [])] + [e["id"] for e in reg.get("right", []) if e.get("collapse")]


def render_svg(scr, W, H):
    cv, boxes = Canvas(), {}
    small = W < 1600
    cv.rect(0, 0, W, H, fill=BG, stroke=BG, rx=0)
    header(cv, W, scr, boxes)
    top = HEADER_H + (TABS_H if scr.get("header", "full") == "full" else 0)
    bottom_y = H - STATUS_H
    reg = scr.get("regions", {})
    left_w = (200 if small else 240) if reg.get("left") else 0
    right_w = (320 if small else 400) if reg.get("right") else 0
    bottom = reg.get("bottom", [])
    bottom_h = (36 if small else 220) if bottom else 0
    mid_h = bottom_y - top - bottom_h
    if left_w:
        cv.rect(0, top, left_w, mid_h, fill=REGION, rx=0)
        layout_region(cv, reg["left"], 0, top, left_w, mid_h, boxes)
    if right_w:
        cv.rect(W - right_w, top, right_w, mid_h, fill=REGION, rx=0)
        right = reg["right"]
        tabs = [e for e in right if e.get("collapse")] if small else []
        shown = [e for e in right if not (small and e.get("collapse"))]
        layout_region(cv, shown, W - right_w, top, right_w, mid_h, boxes, as_tabs=tabs or None)
    cx, cwid = left_w, W - left_w - right_w
    layout_region(cv, reg.get("centre", []), cx, top, cwid, mid_h, boxes)
    if bottom_h:
        cv.rect(0, top + mid_h, W, bottom_h, fill=REGION, rx=0)
        if small:
            layout_region(cv, [], 0, top + mid_h, W, bottom_h, boxes, as_tabs=bottom)
        else:
            bw = (W - 8) // len(bottom)
            for i, el in enumerate(bottom):
                layout_region(cv, [el], i * bw, top + mid_h, bw, bottom_h, boxes)
    # status strip with the conceptual label (visible)
    cv.rect(0, bottom_y, W, STATUS_H, fill=REGION, rx=0)
    cv.text(10, bottom_y + 19, f"{LABEL} · {scr['title']} · {W}x{H} · MG-311", weight="600", extra=' id="conceptual-label"')
    # callouts
    for c in scr["callouts"]:
        bx, by, bw, bh = boxes[c["target"]]
        cx0, cy0 = min(bx + bw - 14, bx + 14), by + 2
        cv.raw(f'<g class="callout" data-n="{c["n"]}" data-target="{c["target"]}">')
        cv.raw(f'<circle cx="{cx0}" cy="{cy0}" r="11" fill="{MARK}" stroke="{BG}" stroke-width="2"/>')
        cv.text(cx0, cy0 + 4, str(c["n"]), size=12, weight="700", fill=BG, anchor="middle")
        cv.raw("</g>")
    # annotation legend overlay (bottom-right, inside the centre/body)
    lw = min(560, int(W * 0.42))
    lines = []
    for c in scr["callouts"]:
        body = f'{c["n"]}. {c["action"]} → {c["result"]} [{c["capability"]}]'
        lines.append((c, wrap(body, lw - 24)))
    lh = 16 + sum(18 * len(ls) for _, ls in lines) + 24
    # place the legend in the body corner that covers the least of the annotated targets and their callouts
    def cover(x, y):
        tot = 0
        for c in scr["callouts"]:
            bx, by, bw, bh = boxes[c["target"]]
            ox = max(0, min(x + lw, bx + bw) - max(x, bx))
            oy = max(0, min(y + lh, by + bh) - max(y, by))
            tot += ox * oy
            if x - 12 <= bx + 14 <= x + lw + 12 and y - 12 <= by <= y + lh + 12:
                tot += 10 ** 7
        return tot
    cands = [(W - lw - 8, bottom_y - lh - 8), (8, bottom_y - lh - 8), (W - lw - 8, top + 8), (8, top + 8),
             ((W - lw) // 2, bottom_y - lh - 8), ((W - lw) // 2, top + 8)]
    lx, ly = min(cands, key=lambda p: (cover(*p), cands.index(p)))
    cv.raw('<g id="annotations">')
    cv.rect(lx, ly, lw, lh, fill=BG, stroke=MARK, extra=' fill-opacity="0.96"')
    cv.text(lx + 12, ly + 20, "Annotations (interactions)", weight="700")
    yy = ly + 40
    for c, ls in lines:
        cv.raw(f'<text class="annotation" data-n="{c["n"]}" data-target="{c["target"]}" data-capability="{esc(c["capability"])}"'
               f' x="{lx + 12}" y="{yy}" font-family="Segoe UI, sans-serif" font-size="12" fill="{TEXT}">')
        for i, line in enumerate(ls):
            cv.raw(f'<tspan x="{lx + 12}" dy="{0 if i == 0 else 18}">{esc(line)}</tspan>')
        cv.raw("</text>")
        yy += 18 * len(ls)
    cv.raw("</g>")
    desc = f"{scr['title']} at {W}x{H}: {scr.get('summary', '')}"
    collapsed = ",".join(collapsed_ids(scr, W))
    return (f'<svg xmlns="{SVG_NS}" width="{W}" height="{H}" viewBox="0 0 {W} {H}" role="img" data-collapsed="{collapsed}">\n'
            f"<title>{esc(LABEL)}: {esc(scr['title'])} ({W}x{H})</title>\n<desc>{esc(desc)}</desc>\n"
            + "\n".join(cv.parts) + "\n</svg>\n")


def doc_section(spec):
    out = [BEGIN, "", "| Screen | 1280x720 | 1920x1080 | Callouts |", "|---|---|---|---|"]
    for s in spec["screens"]:
        out.append(f"| {s['title']} | [{s['id']}-1280x720.svg](wireframes/{s['id']}-1280x720.svg) | "
                   f"[{s['id']}-1920x1080.svg](wireframes/{s['id']}-1920x1080.svg) | {len(s['callouts'])} |")
    for s in spec["screens"]:
        out += ["", f"### {s['title']}", "", s.get("summary", ""), "", "| # | Action | Result | Capability |", "|---|---|---|---|"]
        for c in s["callouts"]:
            out.append(f"| {c['n']} | {c['action']} | {c['result']} | `{c['capability']}` |")
    out += ["", END]
    return "\n".join(out)


def paths(root):
    ux = Path(root) / "docs" / "lab" / "engineering" / "rounds" / "round3" / "ux"
    return ux / "wireframes" / "screens.json", ux / "wireframes", ux / "wireframes.md", ux / "capability-map.md"


def rendered(spec):
    return {f"{s['id']}-{W}x{H}.svg": render_svg(s, W, H) for s in spec["screens"] for W, H in SIZES}


def render(root):
    sp, wd, doc, _ = paths(root)
    spec = json.loads(sp.read_text(encoding="utf-8"))
    for name, svg in rendered(spec).items():
        (wd / name).write_text(svg, encoding="utf-8", newline="\n")
    text = doc.read_text(encoding="utf-8")
    if BEGIN in text and END in text:
        text = text[:text.index(BEGIN)] + doc_section(spec) + text[text.index(END) + len(END):]
        doc.write_text(text, encoding="utf-8", newline="\n")
    print(f"rendered {len(spec['screens']) * len(SIZES)} SVGs")
    return 0


def all_text(el):
    return "".join(el.itertext())


def check(root):
    sp, wd, doc, cmap = paths(root)
    spec = json.loads(sp.read_text(encoding="utf-8"))
    rows, _ = parse_map(cmap.read_text(encoding="utf-8"))
    caps = {r["object"] for r in rows}
    errs, nann = [], 0
    fresh = rendered(spec)
    ids = [s["id"] for s in spec["screens"]]
    for sid in SCREENS:
        if sid not in ids:
            errs.append(f"ERROR missing {sid}: no layout specification in screens.json")
    by_id = {s["id"]: s for s in spec["screens"]}
    for sid in SCREENS:
        for W, H in SIZES:
            name = f"{sid}-{W}x{H}.svg"
            p = wd / name
            if not p.exists():
                errs.append(f"ERROR missing {name}")
                continue
            raw = p.read_text(encoding="utf-8")
            if name in fresh and raw != fresh[name]:
                errs.append(f"ERROR stale {name}: differs from a fresh render of screens.json (run render; never hand-edit)")
            try:
                root_el = ET.fromstring(raw)
            except ET.ParseError as e:
                errs.append(f"ERROR size {name}: not well-formed XML ({e})")
                continue
            if root_el.get("width") != str(W) or root_el.get("height") != str(H) or root_el.get("viewBox") != f"0 0 {W} {H}":
                errs.append(f"ERROR size {name}: width/height/viewBox must be {W}x{H} and '0 0 {W} {H}'")
            ns = {"s": SVG_NS}
            title = root_el.find("s:title", ns)
            if title is None or LABEL not in (title.text or ""):
                errs.append(f"ERROR label {name}: <title> must contain '{LABEL}'")
            vis = [t for t in root_el.iter(f"{{{SVG_NS}}}text") if t.get("id") == "conceptual-label"]
            if not vis or LABEL not in all_text(vis[0]):
                errs.append(f"ERROR label {name}: visible text#conceptual-label with '{LABEL}' missing")
            items = {g.get("data-item") for g in root_el.iter(f"{{{SVG_NS}}}g") if g.get("class") == "header-item"}
            need = HEADER_FULL if by_id.get(sid, {}).get("header", "full") == "full" else HEADER_REDUCED
            for it in need:
                if it not in items:
                    errs.append(f"ERROR header {name}: header item '{it}' missing")
            calls = [g for g in root_el.iter(f"{{{SVG_NS}}}g") if g.get("class") == "callout"]
            anns = [t for t in root_el.iter(f"{{{SVG_NS}}}text") if t.get("class") == "annotation"]
            cn = sorted(int(g.get("data-n")) for g in calls)
            an = sorted(int(t.get("data-n")) for t in anns)
            if cn != an or cn != list(range(1, len(cn) + 1)):
                errs.append(f"ERROR callout {name}: callouts {cn} and annotations {an} must match and be 1..N")
            if len(cn) < MIN_CALLOUTS:
                errs.append(f"ERROR callout {name}: {len(cn)} callouts, at least {MIN_CALLOUTS} required")
            nann += len(anns)
            for t in anns:
                cap = t.get("data-capability", "")
                if not (cap.startswith("new:") and len(cap) > 4) and cap not in caps:
                    errs.append(f"ERROR capability {name}: annotation {t.get('data-n')} references '{cap}' (not in capability map, not new:)")
            text_all = " ".join(all_text(t) for t in anns).lower()
            for kw in KEYWORDS.get(sid, []):
                if kw not in text_all:
                    errs.append(f"ERROR keyword {sid} {name}: annotations must mention '{kw}'")
            got = [x for x in (root_el.get("data-collapsed") or "").split(",") if x]
            want = collapsed_ids(by_id[sid], W) if sid in by_id else []
            if got != want:
                errs.append(f"ERROR layout {name}: collapsed panels {got} differ from the responsive rule {want}")
            if sid == "recovery" and not any(g.get("class") == "banner" for g in root_el.iter(f"{{{SVG_NS}}}g")):
                errs.append(f"ERROR keyword recovery {name}: banner (what is safe, what is not saved, what to do) missing")
            if sid in WORKSPACES:
                targets = {t.get("data-target") for t in anns}
                for tgt in ("hdr-save", "hdr-transport"):
                    if tgt not in targets:
                        errs.append(f"ERROR keyword {sid} {name}: no annotation on {tgt}")
                if "ctrl+" not in text_all:
                    errs.append(f"ERROR keyword {sid} {name}: no keyboard route (Ctrl+...) annotated")
            for el in root_el.iter():
                fs = el.get("font-size")
                if fs is not None and float(fs) < MIN_FONT:
                    errs.append(f"ERROR font {name}: font-size {fs} below {MIN_FONT}")
                for attr in ("fill", "stroke"):
                    v = el.get(attr)
                    if v and v.startswith("#"):
                        m = re.fullmatch(r"#([0-9A-Fa-f]{2})([0-9A-Fa-f]{2})([0-9A-Fa-f]{2})", v)
                        if not m or len({m.group(1).upper(), m.group(2).upper(), m.group(3).upper()}) != 1:
                            errs.append(f"ERROR colour {name}: {attr} {v} is not a neutral grey")
    errs = list(dict.fromkeys(errs))
    try:
        text = doc.read_text(encoding="utf-8")
    except OSError:
        text = ""
    if BEGIN not in text or END not in text:
        errs.append("ERROR doc wireframes.md: generated section markers missing")
    elif text[text.index(BEGIN):text.index(END) + len(END)] != doc_section(spec):
        errs.append("ERROR doc wireframes.md: generated section is stale (run render)")
    else:
        for sid in SCREENS:
            for W, H in SIZES:
                if f"{sid}-{W}x{H}.svg" not in text:
                    errs.append(f"ERROR doc wireframes.md: {sid}-{W}x{H}.svg not listed")
    return errs, nann


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("cmd", choices=["render", "check"])
    ap.add_argument("--root", type=Path, default=ROOT)
    a = ap.parse_args(argv)
    try:
        if a.cmd == "render":
            return render(a.root)
        errs, nann = check(a.root)
    except (OSError, ValueError, KeyError) as e:
        print(f"ERROR cannot read wireframe inputs: {e}")
        return 2
    for e in errs:
        print(e)
    print(f"wireframes: {len(SCREENS) * len(SIZES)} SVGs, {nann} annotations, {len(errs)} defects")
    return 1 if errs else 0


if __name__ == "__main__":
    sys.exit(main())
