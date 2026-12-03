#!/usr/bin/env python3
"""MG-309: capability map checker (no orphaned studio feature).

Usage: python -I scripts/ux_capability_check.py [--root DIR] [--map FILE] [--ia FILE]
Extracts every named action, dock and control from src/gui (scripts/ux_gui_inventory.py), parses
docs/lab/engineering/rounds/round3/ux/capability-map.md and fails on orphans (extracted but unmapped), stale rows (mapped but not in source),
duplicates, invalid fields and Professional-only rows without an AI-first route. Also requires the information
architecture document to define the five workspaces, both levels and every global header element, and
cross-checks an MG-302 inventory JSON (docs/lab/engineering/rounds/round3/ux/*inventory*.json) when one exists.
Exit 0 ok, 1 defects (one 'ERROR <class> <object>: <reason>' line each), 2 unreadable input. No network.
"""
import argparse
import json
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import ux_gui_inventory  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
HEADER = ["Object", "Kind", "Current location", "Workspace", "Level", "Discovery path", "Steps", "Notes"]
KINDS = {"action", "dock", "control", "control-family", "window", "dialog", "menu"}
NAMED_KINDS = {"action", "dock", "control", "control-family", "window"}
WORKSPACES = ["Compose", "Edit", "Arrange", "Analyze", "History"]
WORKSPACE_VALUES = set(WORKSPACES) | {"Global"}
LEVELS = {"AI-first", "Professional", "Both"}
ROUTES = ("view", "menu", "level switch", "command search", "ctrl+")
HEADER_ELEMENTS = ["Song and version", "Durable revision", "Save state", "Draft or accepted", "Provider and task status",
                   "Transport", "Tempo, key and meter"]
LEVEL_NAMES = ["AI-first level", "Professional level"]
# FR-012: provider, credential and budget surfaces are reachable but never shown in the default AI-first view.
SENSITIVE_LOCATIONS = ("Models dock", "Provider studio", "Right dock 'Models'", "Right dock 'Provider studio'")
ROW = re.compile(r"^\|\s*`([^`]+)`\s*\|")
UNNAMED = re.compile(r"^(dialog|menu):[a-z][a-z0-9-]*$")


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


def find_inventory(root):
    d = Path(root) / "docs" / "lab" / "engineering" / "rounds" / "round3" / "ux"
    return sorted(p for p in d.glob("*inventory*.json")) if d.is_dir() else []


def inventory_names(obj, out):
    if isinstance(obj, dict):
        for k, v in obj.items():
            if k == "objectName" and isinstance(v, str) and v:
                out.add(v)
            else:
                inventory_names(v, out)
    elif isinstance(obj, list):
        for v in obj:
            inventory_names(v, out)
    return out


def check_ia(text):
    errs = []
    for w in WORKSPACES:
        if not re.search(rf"^###\s+{w} workspace\b", text, flags=re.M):
            errs.append(f"ERROR ia {w}: missing '### {w} workspace' section")
    for lv in LEVEL_NAMES:
        if not re.search(rf"^###\s+{re.escape(lv)}\b", text, flags=re.M):
            errs.append(f"ERROR ia {lv}: missing '### {lv}' section")
    for h in HEADER_ELEMENTS:
        if not re.search(rf"^\|\s*{re.escape(h)}\s*\|", text, flags=re.M):
            errs.append(f"ERROR ia header: global header element '{h}' not defined")
    if not re.search(r"\bS38\d\b|\bS39\d\b", text):
        errs.append("ERROR ia sources: no Round 3 source (S380..S399) cited")
    return errs


def check(root, map_text, ia_text):
    errs = []
    items, ext_errs = ux_gui_inventory.inventory(root)
    errs += [e.replace("ERROR ", "ERROR extractor ", 1) for e in ext_errs]
    extracted = {i["objectName"]: i for i in items}
    rows, perrs = parse_map(map_text)
    errs += perrs
    seen = {}
    for r in rows:
        o = r["object"]
        if o in seen:
            errs.append(f"ERROR duplicate {o}: rows at lines {seen[o]} and {r['line']}")
            continue
        seen[o] = r["line"]
        if r["kind"] not in KINDS:
            errs.append(f"ERROR field {o}: kind '{r['kind']}' not in {sorted(KINDS)}")
        elif r["kind"] in NAMED_KINDS and o not in extracted:
            errs.append(f"ERROR stale {o}: mapped but not found in src/gui")
        elif r["kind"] not in NAMED_KINDS and not UNNAMED.match(o):
            errs.append(f"ERROR field {o}: {r['kind']} rows must be named 'dialog:<id>' or 'menu:<id>'")
        elif o in extracted and extracted[o]["kind"] != r["kind"]:
            errs.append(f"ERROR field {o}: kind '{r['kind']}' but source kind is '{extracted[o]['kind']}'")
        if r["workspace"] not in WORKSPACE_VALUES:
            errs.append(f"ERROR field {o}: workspace '{r['workspace']}' not in {sorted(WORKSPACE_VALUES)}")
        if r["level"] not in LEVELS:
            errs.append(f"ERROR field {o}: level '{r['level']}' not in {sorted(LEVELS)}")
        if not r["current"]:
            errs.append(f"ERROR field {o}: empty current location")
        if not r["path"]:
            errs.append(f"ERROR field {o}: empty discovery path")
        if not re.fullmatch(r"[0-3]", r["steps"]):
            errs.append(f"ERROR field {o}: steps '{r['steps']}' must be an integer 0..3")
        if r["level"] == "Professional" and not any(k in r["path"].lower() for k in ROUTES):
            errs.append(f"ERROR reach {o}: Professional-only row needs an AI-first route ({', '.join(ROUTES)}) in its path")
        if r["steps"] == "0" and r["current"].startswith(SENSITIVE_LOCATIONS):
            errs.append(f"ERROR reach {o}: provider/credential/budget surface must not be visible by default (steps >= 1, FR-012)")
        alias = re.search(r"alias of `([^`]+)`", r["notes"])
        if alias and alias.group(1) not in {x["object"] for x in rows}:
            errs.append(f"ERROR field {o}: alias target {alias.group(1)} has no row")
    for name in sorted(set(extracted) - set(seen)):
        errs.append(f"ERROR orphan {name}: {extracted[name]['kind']} in {','.join(extracted[name]['files'])} has no capability row")
    inv_note = "MG-302 cross-check: skipped (no inventory JSON under docs/lab/engineering/rounds/round3/ux/)"
    inv = find_inventory(root)
    if inv:
        names = set()
        for p in inv:
            try:
                inventory_names(json.loads(p.read_text(encoding="utf-8")), names)
            except (OSError, ValueError) as e:
                errs.append(f"ERROR inventory {p.name}: unreadable ({e})")
        for n in sorted(names - set(seen)):
            if not any(f.endswith("*") and n.startswith(f[:-1]) for f in seen):
                errs.append(f"ERROR inventory {n}: named in {', '.join(p.name for p in inv)} but has no capability row")
        inv_note = f"MG-302 cross-check: {len(names)} inventory names checked from {', '.join(p.name for p in inv)}"
    errs += check_ia(ia_text)
    return errs, len(rows), len(extracted), inv_note


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--root", type=Path, default=ROOT)
    ap.add_argument("--map", type=Path, default=None)
    ap.add_argument("--ia", type=Path, default=None)
    a = ap.parse_args(argv)
    mp = a.map or a.root / "docs" / "lab" / "engineering" / "rounds" / "round3" / "ux" / "capability-map.md"
    ia = a.ia or a.root / "docs" / "lab" / "engineering" / "rounds" / "round3" / "ux" / "information-architecture.md"
    try:
        map_text = mp.read_text(encoding="utf-8")
        ia_text = ia.read_text(encoding="utf-8")
    except OSError as e:
        print(f"ERROR cannot read input: {e}")
        return 2
    errs, nrows, next_, inv_note = check(a.root, map_text, ia_text)
    for e in errs:
        print(e)
    print(inv_note)
    orphans = sum(1 for e in errs if e.startswith("ERROR orphan"))
    stale = sum(1 for e in errs if e.startswith("ERROR stale"))
    print(f"capability map: {nrows} mapped, {next_} extracted, {orphans} orphans, {stale} stale, {len(errs)} defects")
    return 1 if errs else 0


if __name__ == "__main__":
    sys.exit(main())
