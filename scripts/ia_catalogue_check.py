#!/usr/bin/env python3
"""MG-584: check the Round 4 information-architecture catalogue against the UX inventories and render it.

Usage: python -I scripts/ia_catalogue_check.py [--root DIR] [--gui-inventory FILE] [--write-md]

The catalogue docs/lab/engineering/rounds/round4/ux/ia-catalogue.json is the single source (hand-edited). The inventory it must cover is the
union of: menus, actions, docks and dialogs of docs/lab/engineering/rounds/round3/ux/inventory.json (MG-302 enumeration); actions and docks of
the static scan scripts/ux_gui_inventory.py (both shells; --gui-inventory gives a JSON file instead); and the Studio
2.0 dock tabs read from the source tables (AI providers and AI composer merged tabs, AI composer panel tabs, Compare
tabs, Roles views). Inventory controls and local shortcuts must belong to a covered owner.

Rules (contract: specs/584-mg-584-information-architecture/contracts/ia-catalogue-format.md): orphan, owner,
duplicate, missing, home, group, view_only, help, feature, stale_md, input; MG-596 adds reachable (an item moved by a
feature listed in "built_features" must be reachable today) and prints the reachable count. Prints one line per problem and then
"ia catalogue: N items, M inventory ids covered, K orphans, D defects"; exit 1 when K + D > 0.
--write-md re-renders docs/lab/engineering/rounds/round4/ux/ia-catalogue.md before checking. Reads files only; never touches the network.
"""
import argparse
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CATALOGUE = Path("docs/lab/engineering/rounds/round4/ux/ia-catalogue.json")
RENDERED = Path("docs/lab/engineering/rounds/round4/ux/ia-catalogue.md")
INVENTORY = Path("docs/lab/engineering/rounds/round3/ux/inventory.json")
PLAN = Path("docs/lab/engineering/rounds/round4/round4-plan.md")
TAB_SOURCES = {
    "consolidation": Path("src/shell/consolidation.cpp"),
    "composer": Path("src/shell/composer_access.cpp"),
    "compare": Path("src/gui/compare_dock.cpp"),
    "roles": Path("src/gui/role_views_host.cpp"),
}

KINDS = {"dock", "tab", "page", "area", "dialog", "menu", "action", "panel"}
PANEL_KINDS = {"dock", "tab", "panel"}
SHELLS = {"studio2", "classic"}
USERS = {"new_user", "composer", "producer", "reviewer", "developer"}
FREQUENCIES = {"every_session", "sometimes", "rare"}
TASKS = {"create", "edit", "arrange", "review", "song", "ai_setup", "status", "navigate", "settings", "help"}
HOME_TYPES = {"studio", "contextual", "settings", "panels", "palette", "retire"}
CONTEXT_ANCHORS = {"header", "start"}
HELP_MAX = 200
HELP_ID_RE = re.compile(r"\b(?:dock|action|dialog|menu|tab|control|page|panel|area):|\b[a-z]+[A-Z][A-Za-z0-9]*\b")
REQUIRED_TEXT = ("name", "purpose", "current", "keys", "moved_by")


def read_json(path, problems, what):
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except FileNotFoundError:
        problems.append(f"DEFECT input {what}: {path.as_posix()} is missing")
    except (OSError, ValueError) as e:
        problems.append(f"DEFECT input {what}: {path.as_posix()} cannot be read ({e})")
    return None


def read_text(path, problems, what):
    try:
        return path.read_text(encoding="utf-8")
    except OSError as e:
        problems.append(f"DEFECT input {what}: {path.as_posix()} cannot be read ({e})")
        return None


def tab_ids(root, problems):
    """Studio 2.0 dock tabs from the source tables (literal ids only)."""
    ids = []
    texts = {k: read_text(root / p, problems, f"tabs:{k}") for k, p in TAB_SOURCES.items()}
    t = texts["consolidation"]
    if t is not None:
        found = 0
        for m in re.finditer(r'\{"(dock\w+)",\s*"[^"]*",\s*\{((?:\{"\w+",\s*"[^"]*"\},?\s*)+)\}\}', t):
            for tab in re.finditer(r'\{"(\w+)",\s*"[^"]*"\}', m.group(2)):
                ids.append(f"tab:{m.group(1)}/{tab.group(1)}")
                found += 1
        if not found:
            problems.append("DEFECT input tabs:consolidation: no merged panel tabs found")
    t = texts["composer"]
    if t is not None:
        found = [m.group(1) for m in re.finditer(r'^\s*\{"(\w+)",\s*"[^"]+",\s*(?:true|false),\s*(?:true|false)\}', t, re.M)]
        if not found:
            problems.append("DEFECT input tabs:composer: no AI composer tabs found")
        ids += [f"tab:dockComposer/{x}" for x in found]
    t = texts["compare"]
    if t is not None:
        found = [m.group(1) for m in re.finditer(r'addHost\(\s*"(\w+)"', t)]
        found += [m.group(1) for m in re.finditer(r'setProperty\("mgTab",\s*QStringLiteral\("(\w+)"\)\)', t)]
        if not found:
            problems.append("DEFECT input tabs:compare: no Compare tabs found")
        ids += [f"tab:dockCompare/{x}" for x in found]
    t = texts["roles"]
    if t is not None:
        found = [m.group(1) for m in re.finditer(r'\badd\([^\n]*?,\s*"(\w+)",\s*tr\(', t)]
        if not found:
            problems.append("DEFECT input tabs:roles: no Roles views found")
        ids += [f"tab:dockRoles/{x}" for x in found]
    return ids


def gui_ids(root, gui_inventory, problems):
    if gui_inventory is not None:
        data = read_json(gui_inventory, problems, "gui inventory")
        items = (data or {}).get("items", [])
    else:
        sys.path.insert(0, str(ROOT / "scripts"))
        try:
            import ux_gui_inventory  # noqa: E402 (read-only source scan)
        except ImportError as e:
            problems.append(f"DEFECT input gui inventory: {e}")
            return []
        items, errors = ux_gui_inventory.inventory(root)
        for e in errors:
            problems.append(f"DEFECT input gui inventory: {e}")
    return [f"{it['kind']}:{it['objectName']}" for it in items if it.get("kind") in ("action", "dock")]


def load_inventory(root, gui_inventory, problems):
    inv = read_json(root / INVENTORY, problems, "inventory") or {}
    required = []
    for key in ("menus", "actions", "docks", "dialogs"):
        required += [x["id"] for x in inv.get(key, [])]
    owners = [(c["id"], c["owner"]) for c in inv.get("controls", [])]
    owners += [(s["id"], s["owner"]) for s in inv.get("local_shortcuts", [])]
    required += gui_ids(root, gui_inventory, problems)
    required += tab_ids(root, problems)
    seen, ordered = set(), []
    for x in required:
        if x not in seen:
            seen.add(x)
            ordered.append(x)
    return ordered, owners


def plan_features(root, problems):
    t = read_text(root / PLAN, problems, "plan")
    return set(re.findall(r"^#### (MG-\d{3})\b", t or "", re.M))


def check_item(it, cat, features, defects):
    iid = it.get("id", "?")
    pages = {p["id"] for p in cat.get("studio_pages", [])}
    groups = {g["id"] for g in cat.get("panels_groups", [])}
    sections = {s["id"] for s in cat.get("settings_sections", [])}
    for f in REQUIRED_TEXT:
        if not str(it.get(f, "")).strip():
            defects.append(f"DEFECT missing {iid}: no {f}")
    if it.get("kind") not in KINDS:
        defects.append(f"DEFECT missing {iid}: kind '{it.get('kind')}' is not one of {sorted(KINDS)}")
    if not it.get("shells") or not set(it["shells"]) <= SHELLS:
        defects.append(f"DEFECT missing {iid}: shells must be a non-empty subset of {sorted(SHELLS)}")
    if not it.get("users") or not set(it["users"]) <= USERS:
        defects.append(f"DEFECT missing {iid}: users must be a non-empty subset of {sorted(USERS)}")
    if it.get("frequency") not in FREQUENCIES:
        defects.append(f"DEFECT missing {iid}: frequency '{it.get('frequency')}' invalid")
    if it.get("task") not in TASKS:
        defects.append(f"DEFECT missing {iid}: task '{it.get('task')}' invalid")
    if not isinstance(it.get("primary"), bool):
        defects.append(f"DEFECT missing {iid}: primary must be true or false")
    home = it.get("home") or {}
    htype, target = home.get("type"), str(home.get("target", "")).strip()
    if not home or not htype or not target:
        defects.append(f"DEFECT missing {iid}: no home (type and target)")
    elif htype not in HOME_TYPES:
        defects.append(f"DEFECT home {iid}: home type '{htype}' unknown")
    elif htype == "studio" and target not in pages:
        defects.append(f"DEFECT home {iid}: Studio page '{target}' unknown")
    elif htype == "contextual" and (target.split("/")[0] not in pages | CONTEXT_ANCHORS or "/" not in target):
        defects.append(f"DEFECT home {iid}: contextual target '{target}' must be <page|header|start>/<region>")
    elif htype == "settings" and target not in sections:
        defects.append(f"DEFECT home {iid}: settings section '{target}' unknown")
    elif htype == "panels" and target not in groups:
        defects.append(f"DEFECT home {iid}: Panels group '{target}' unknown")
    elif htype == "retire" and not str(home.get("reason", "")).strip():
        defects.append(f"DEFECT home {iid}: a retired item needs a reason")
    if it.get("kind") in PANEL_KINDS and it.get("panels_group") not in groups:
        defects.append(f"DEFECT group {iid}: panel needs a Panels group (got '{it.get('panels_group')}')")
    if it.get("primary") is True and (htype in ("panels", "palette", "retire") or target.startswith("View >")):
        defects.append(f"DEFECT view_only {iid}: primary item homed only in '{htype}: {target}'")
    help_text = str(it.get("help", "")).strip()
    if htype != "retire":
        if not help_text:
            defects.append(f"DEFECT help {iid}: no help text")
        elif len(help_text) > HELP_MAX:
            defects.append(f"DEFECT help {iid}: help text has {len(help_text)} characters (max {HELP_MAX})")
        elif HELP_ID_RE.search(help_text):
            defects.append(f"DEFECT help {iid}: help text names an object id ('{HELP_ID_RE.search(help_text).group(0)}')")
    if it.get("moved_by") and it["moved_by"] not in features:
        defects.append(f"DEFECT feature {iid}: '{it['moved_by']}' is not a feature of {PLAN.as_posix()}")


def md_cell(s):
    return str(s).replace("|", "\\|").replace("\n", " ")


def render(cat):
    pages = {p["id"]: p["name"] for p in cat["studio_pages"]}
    groups = {g["id"]: g["name"] for g in cat["panels_groups"]}
    sections = {s["id"]: s["name"] for s in cat["settings_sections"]}

    def home_text(h):
        t, x = h.get("type"), h.get("target", "")
        if t == "studio":
            return f"Studio > {pages.get(x, x)}"
        if t == "contextual":
            a, _, r = x.partition("/")
            return f"In {pages.get(a, a.capitalize())}: {r}"
        if t == "settings":
            return f"Settings > {sections.get(x, x)}"
        if t == "panels":
            return f"Panels > {groups.get(x, x)}"
        if t == "palette":
            return "Command palette only"
        return f"Retire ({h.get('reason', '')}); use {x}"

    out = ["# Round 4 IA catalogue (MG-584)", "",
           "Generated from [ia-catalogue.json](ia-catalogue.json) by `python -I scripts/ia_catalogue_check.py --write-md`;",
           "do not edit by hand. Design data, not built UI: homes are where Round 4 features MG-585..MG-602 move each item.",
           "Design document: [information-architecture.md](information-architecture.md). Checked by CTest `governance.ia_catalogue`.",
           "", "## Studio pages", "", "| Page | Key | Purpose |", "|---|---|---|"]
    out += [f"| {md_cell(p['name'])} | {md_cell(p['key'])} | {md_cell(p['purpose'])} |" for p in cat["studio_pages"]]
    out += ["", "## Panels tab groups", "", "| Group | Purpose | Panels |", "|---|---|---|"]
    for g in cat["panels_groups"]:
        members = [i["name"] for i in cat["items"] if i.get("panels_group") == g["id"]]
        out.append(f"| {md_cell(g['name'])} | {md_cell(g['purpose'])} | {md_cell(', '.join(members))} |")
    out += ["", "## Counts by home", "", "| Home | Items |", "|---|---|"]
    counts = {}
    for i in cat["items"]:
        h = i["home"]
        key = home_text({"type": h["type"], "target": h["target"].split("/")[0] if h["type"] == "contextual" else h["target"]})
        if h["type"] == "retire":
            key = "Retire"
        counts[key] = counts.get(key, 0) + 1
    out += [f"| {md_cell(k)} | {v} |" for k, v in sorted(counts.items())]
    order = ["page", "area", "dock", "tab", "panel", "menu", "action", "dialog"]
    titles = {"page": "Studio 2.0 pages today", "area": "Window areas", "dock": "Docks", "tab": "Dock tabs",
              "panel": "Built panels not hosted today", "menu": "Menus", "action": "Menu commands", "dialog": "Dialogs"}
    for kind in order:
        rows = [i for i in cat["items"] if i["kind"] == kind]
        if not rows:
            continue
        out += ["", f"## {titles[kind]} ({len(rows)})", "",
                "| Name | Purpose | Users | Frequency | Task | Primary | Today | Round 4 home | Panels group | Keys | Moved by | Help |",
                "|---|---|---|---|---|---|---|---|---|---|---|---|"]
        for i in rows:
            out.append("| " + " | ".join(md_cell(x) for x in (
                f"{i['name']} (`{i['id']}`)", i["purpose"], ", ".join(i["users"]), i["frequency"].replace("_", " "),
                i["task"], "yes" if i["primary"] else "no", i["current"], home_text(i["home"]),
                groups.get(i.get("panels_group") or "", "-"), i["keys"], i["moved_by"], i.get("help", ""))) + " |")
    return "\n".join(out) + "\n"


def run(root, gui_inventory=None, write_md=False):
    problems = []
    cat = read_json(root / CATALOGUE, problems, "catalogue")
    required, owners = load_inventory(root, gui_inventory, problems)
    features = plan_features(root, problems)
    if cat is None:
        for p in problems:
            print(p)
        print(f"ia catalogue: 0 items, 0 inventory ids covered, {len(required)} orphans, {len(problems)} defects")
        return 1
    items = cat.get("items", [])
    defects = list(problems)
    covered = {}
    for it in items:
        for x in [it.get("id")] + list(it.get("covers", [])):
            if x in covered:
                defects.append(f"DEFECT duplicate {x}: listed by {covered[x]} and {it.get('id')}")
            else:
                covered[x] = it.get("id")
        check_item(it, cat, features, defects)
    orphans = [x for x in required if x not in covered]
    # MG-596: features listed in "built_features" have made their moves; their items must say where they are now and be
    # reachable (retired items excepted).
    built = set(cat.get("built_features", []))
    for it in items:
        if it.get("moved_by") in built and (it.get("home") or {}).get("type") != "retire":
            if it.get("reachable_today") is not True or str(it.get("current", "")).startswith("Not built"):
                defects.append(f"DEFECT reachable {it.get('id')}: moved by built feature {it.get('moved_by')} but not reachable")
    for oid, owner in owners:
        # window-scoped shortcuts (QAction shortcuts of the main window, e.g. the MG-594 AI actions) belong to the whole
        # window, like the central widget's
        if owner not in ("central", "window") and owner not in covered:
            defects.append(f"DEFECT owner {oid}: owner '{owner}' is not catalogued")
    if all(k in cat for k in ("studio_pages", "panels_groups", "settings_sections")) and not any(d.startswith("DEFECT missing") or d.startswith("DEFECT home") for d in defects):
        text = render(cat)
        md = root / RENDERED
        if write_md:
            md.parent.mkdir(parents=True, exist_ok=True)
            md.write_text(text, encoding="utf-8", newline="\n")
        current = md.read_text(encoding="utf-8") if md.exists() else None
        if current != text:
            defects.append(f"DEFECT stale_md {RENDERED.as_posix()}: differs from the rendering (run with --write-md)")
    for o in orphans:
        print(f"ORPHAN {o}")
    for d in defects:
        print(d)
    print(f"ia catalogue: {len(items)} items, {sum(1 for x in required if x in covered)} inventory ids covered, "
          f"{len(orphans)} orphans, {len(defects)} defects, "
          f"{sum(1 for it in items if it.get('reachable_today') is True)} reachable today")
    return 1 if orphans or defects else 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--root", type=Path, default=ROOT)
    ap.add_argument("--gui-inventory", type=Path, default=None)
    ap.add_argument("--write-md", action="store_true")
    a = ap.parse_args(argv)
    return run(a.root, a.gui_inventory, a.write_md)


if __name__ == "__main__":
    sys.exit(main())
