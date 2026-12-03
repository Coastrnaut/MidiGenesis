#!/usr/bin/env python3
"""MG-302 baseline UX inventory: merge the live studio enumeration with a source scan, render and drift-check it.

Usage:
  python -I scripts/ux_inventory.py generate    --tool PATH/ux_inventory.exe [--program NAME] [--models-dir DIR]
  python -I scripts/ux_inventory.py check       --tool PATH/ux_inventory.exe [--program NAME] [--models-dir DIR]
  python -I scripts/ux_inventory.py screenshots --tool PATH/ux_inventory.exe [--program NAME] [--models-dir DIR]

generate writes docs/round3/ux/inventory.json and inventory.md. check regenerates both in memory and exits 1 with
"DRIFT ..." lines when they differ from the committed files, "UNRESOLVED <id>" for review references
(docs/round3/ux/baseline-review.md, docs/round3/ux/task-analysis.md when present) that are not inventory ids, and
"ORACLE ..." when the menus/actions/docks declared in src/gui/mainwindow.cpp differ from the live enumeration.
screenshots runs the tool under the windows platform by default (--platforms windows,offscreen adds offscreen
captures, whose text is unreadable on Windows hosts because offscreen has no system fonts); PNGs of at most 200 KB go to
docs/round3/ux/screenshots/, larger ones to .autonomy/evidence/MG-302/screenshots/ (manifest lists both).
The Qt tool needs the Qt bin directory on PATH. Never touches the network.
"""
import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
UX_DIR = ROOT / "docs" / "round3" / "ux"
SHOT_DIR = UX_DIR / "screenshots"
EVIDENCE_SHOTS = ROOT / ".autonomy" / "evidence" / "MG-302" / "screenshots"
REVIEW_FILES = ("baseline-review.md", "task-analysis.md")
SHOT_LIMIT = 200 * 1024
PREFIXES = ("menu", "action", "dock", "control", "dialog", "shortcut")
REF_RE = re.compile(r"`((?:%s):[^`\n]+)`" % "|".join(PREFIXES))
LEAK_RE = re.compile(r"(?<![A-Za-z])[A-Za-z]:[\\/]|\\\\[A-Za-z0-9]|(?:^|[\s\"'(])/(?:home|Users|tmp|var|mnt)/|\\Users\\", re.I)
STD_DIALOG_RE = re.compile(r"\b(QFileDialog|QMessageBox|QInputDialog)::(\w+)\(\s*[^,()]+,\s*tr\(\"((?:[^\"\\]|\\.)*)\"\)")
EXEC_RE = re.compile(r"\b(\w+)(?:\.|->)exec\(\)")
FUNC_RE = re.compile(r"^(?:[\w:<>,\s\*&]*?[\s\*&])?(\w+)::(~?\w+)\s*\(")
FREE_FUNC_RE = re.compile(r"^(?:[\w:<>,\s\*&]*?[\s\*&])?(\w+)\s*\(")
ACTION_LIT_RE = re.compile(r"\"(action\w+)\"")
ROLE_WORDS = ("button", "check box", "checkbox", "combo box", "edit", "list", "table", "slider", "spin box", "tab")
SPECIAL_ENTRY = {"Unsaved changes": "close", "Recover": "startup"}


def short(cls):
    return cls.rsplit("::", 1)[-1]


def dumps(obj):
    return json.dumps(obj, indent=2, ensure_ascii=False) + "\n"


# ---------------------------------------------------------------------------------------------- source scan
def _enclosing(lines, i):
    for j in range(i, -1, -1):
        ln = lines[j]
        if not ln or ln[0] in " \t}#/":
            continue
        m = FUNC_RE.match(ln)
        if m:
            return m.group(1), m.group(2), j
        m = FREE_FUNC_RE.match(ln)
        if m and not ln.startswith(("namespace", "using", "class", "struct", "return")):
            return None, m.group(1), j
    return None, None, 0


def _entry(lines, i, cls, fn, start, title, dock_by_class):
    if title in SPECIAL_ENTRY:
        return SPECIAL_ENTRY[title]
    if cls == "MainWindow" and fn == "buildMenus":
        for j in range(i, start - 1, -1):
            m = ACTION_LIT_RE.findall(lines[j])
            if m:
                return "action:" + m[-1]
    if cls and cls in dock_by_class:
        return dock_by_class[cls]
    if cls:
        return f"function:{cls}::{fn}"
    return f"function:{fn}" if fn else "unknown"


def source_dialogs(src_root, dock_by_class=None):
    """Static and modal dialog sites in src/gui/*.cpp -> list of {id, class, title, entry, file}."""
    dock_by_class = dock_by_class or {}
    out = []
    gui = Path(src_root) / "src" / "gui"
    for path in sorted(gui.glob("*.cpp")):
        if path.name == "main.cpp":
            continue
        lines = path.read_text(encoding="utf-8").splitlines()
        rel = path.relative_to(src_root).as_posix()
        for i, ln in enumerate(lines):
            for m in STD_DIALOG_RE.finditer(ln):
                cls, fn, start = _enclosing(lines, i)
                title = m.group(3)
                out.append({"id": f"dialog:{m.group(1)}:{title}", "class": m.group(1), "call": f"{m.group(1)}::{m.group(2)}",
                            "title": title, "entry": _entry(lines, i, cls, fn, start, title, dock_by_class), "file": rel})
            for m in EXEC_RE.finditer(ln):
                var = m.group(1)
                dcls = None
                for j in range(i, max(-1, i - 40), -1):
                    d = re.search(r"\b([A-Z]\w+)\s+" + re.escape(var) + r"\s*[\(\{;]", lines[j])
                    if d:
                        dcls = d.group(1)
                        break
                if not dcls:
                    continue
                cls, fn, start = _enclosing(lines, i)
                out.append({"id": f"dialog:{dcls}", "class": dcls, "call": f"{var}.exec()", "title": "",
                            "entry": _entry(lines, i, cls, fn, start, "", dock_by_class), "file": rel})
    return out


def source_counts(src_root):
    """Independent oracle: menus, actions and docks declared in src/gui/mainwindow.cpp."""
    text = (Path(src_root) / "src" / "gui" / "mainwindow.cpp").read_text(encoding="utf-8")
    # MG-535: the View > Text size submenu is built in src/gui/text_scale.cpp with literal action names.
    ts = Path(src_root) / "src" / "gui" / "text_scale.cpp"
    text_size = re.findall(r'setObjectName\(QStringLiteral\("(action\w+)"\)', ts.read_text(encoding="utf-8")) if ts.exists() else []
    return {
        "menus": [m.replace("&", "") for m in re.findall(r"menuBar\(\)->addMenu\(tr\(\"([^\"]*)\"\)", text)],
        "actions": re.findall(r"\bact\(\w+,\s*tr\(\"[^\"]*\"\),\s*\"(\w+)\"", text) + text_size,
        "docks": re.findall(r"\bdock\([^;]*?,\s*\"(\w+)\",\s*Qt::\w+DockWidgetArea\)", text),
    }


# ---------------------------------------------------------------------------------------------- build
def build(live, src_root):
    inv = {"schema_version": 1, "generator": "tests/tools/ux_inventory.cpp + scripts/ux_inventory.py",
           "platform": live.get("platform", ""), "qt_version": live.get("qt_version", ""),
           "dialog_discovery": live.get("dialog_discovery", ""),
           "window": live["window"]}
    dock_title = {d["title"]: "dock:" + d["objectName"] for d in live["docks"]}
    dock_by_class = {short(d["panel_type"]): "dock:" + d["objectName"] for d in live["docks"] if d.get("panel_type")}

    inv["menus"] = [{"id": "menu:" + m["title"], "title": m["title"], "mnemonic": m.get("mnemonic", ""),
                     "actions": ["action:" + a for a in m["actions"]]} for m in live["menus"]]
    actions = []
    for a in live["actions"]:
        # View and its submenus (View/Panels, MG-527) hold the commands that reopen docks.
        shows = dock_title.get(a["text"], "") if a["menu"] == "View" or a["menu"].startswith("View/") else ""
        actions.append({"id": "action:" + a["objectName"], "menu": "menu:" + a["menu"], "text": a["text"],
                        "objectName": a["objectName"], "mnemonic": a.get("mnemonic", ""), "shortcut": a.get("shortcut", ""),
                        "shortcut_native": a.get("shortcut_native", ""), "checkable": a.get("checkable", False),
                        "status_tip": a.get("status_tip", ""), "shows_dock": shows})
    inv["actions"] = actions
    shown_by = {a["shows_dock"]: a["id"] for a in actions if a["shows_dock"]}

    def owner_id(owner):
        if owner == "central":
            return "central"
        if any(d["objectName"] == owner for d in live["docks"]):
            return "dock:" + owner
        return "dialog:" + owner

    controls = []
    for c in live["controls"]:
        controls.append({"id": f"control:{c['owner']}/{c['key']}", "owner": owner_id(c["owner"]), **{
            k: c.get(k) for k in ("type", "kind", "text", "tool_tip", "accessible_name", "spoken_name", "has_object_name",
                                  "has_accessible_name", "enabled", "hidden", "focusable") if k in c}})

    docks = []
    for d in live["docks"]:
        did = "dock:" + d["objectName"]
        docks.append({"id": did, "title": d["title"], "objectName": d["objectName"], "area": d.get("area", ""),
                      "tab_group": ["dock:" + t for t in d.get("tab_group", [])], "visible": d.get("visible", True),
                      "raised": d.get("raised", False), "panel_type": d.get("panel_type", ""),
                      "accessible_name": d.get("accessible_name", ""), "closable": d.get("closable", True),
                      "floatable": d.get("floatable", True), "menu_action": shown_by.get(did, ""),
                      "controls": [c["id"] for c in controls if c["owner"] == did]})
    inv["docks"] = docks

    dialogs = {}
    for d in live.get("dialogs", []):
        did = "dialog:" + d["name"]
        rec = dialogs.setdefault(did, {"id": did, "kind": "live", "class": d["class"], "title": d.get("title", ""),
                                       "modal": d.get("modal", False), "entries": [], "files": [], "controls": []})
        if d.get("entry") and d["entry"] not in rec["entries"]:
            rec["entries"].append(d["entry"])
        for c in d.get("controls", []):
            cid = f"control:{c['owner']}/{c['key']}"
            if cid not in rec["controls"]:
                rec["controls"].append(cid)
                controls.append({"id": cid, "owner": did, **{
                    k: c.get(k) for k in ("type", "kind", "text", "tool_tip", "accessible_name", "spoken_name", "has_object_name",
                                          "has_accessible_name", "enabled", "hidden", "focusable") if k in c}})
    for s in source_dialogs(src_root, dock_by_class):
        rec = dialogs.get(s["id"])
        if rec is None:
            rec = dialogs[s["id"]] = {"id": s["id"], "kind": "source-scan", "class": s["class"], "title": s["title"],
                                      "modal": True, "entries": [], "files": [], "controls": []}
        if s["entry"] not in rec["entries"]:
            rec["entries"].append(s["entry"])
        if s["file"] not in rec["files"]:
            rec["files"].append(s["file"])
    for rec in dialogs.values():
        rec["entries"].sort()
        rec["files"].sort()
    inv["dialogs"] = sorted(dialogs.values(), key=lambda r: r["id"])
    inv["controls"] = controls

    seqs = {}
    for a in actions:
        for s in filter(None, (x.strip() for x in a["shortcut"].split(","))):
            seqs.setdefault(s, []).append(a["id"])
    local = []
    for s in live.get("local_shortcuts", []):
        sid = f"shortcut:{s['owner']}/{s['sequence']}"
        local.append({"id": sid, "owner": s["owner"], "kind": s.get("kind", ""), "sequence": s["sequence"],
                      "sequence_native": s.get("sequence_native", ""), "context": s.get("context", "")})
        for x in filter(None, (y.strip() for y in s["sequence"].split(","))):
            seqs.setdefault(x, []).append(sid)
    inv["local_shortcuts"] = local
    inv["shortcuts"] = [{"sequence": k, "ids": v} for k, v in sorted(seqs.items())]

    def dup_mnemonics(scope, items):
        by = {}
        for i, mn in items:
            if mn:
                by.setdefault(mn.upper(), []).append(i)
        return [{"scope": scope, "mnemonic": k, "ids": v} for k, v in sorted(by.items()) if len(v) > 1]
    mnemonic_dups = dup_mnemonics("menubar", [(m["id"], m["mnemonic"]) for m in inv["menus"] if "/" not in m["title"]])  # menu bar only; submenus below
    for m in inv["menus"]:
        mnemonic_dups += dup_mnemonics(m["id"], [(a["id"], a["mnemonic"]) for a in actions if a["menu"] == m["id"]])

    def weak_spoken_name(c):  # MG-529: the name Qt exposes must be actionable (FR-001 subset: missing, weak, role)
        n = (c.get("spoken_name") or "").strip()
        low = n.lower()
        return (not n or len(n) < 2 or not any(ch.isalpha() for ch in n)
                or any(low == r or low.endswith(" " + r) for r in ROLE_WORDS))
    def needs_name(c):
        return not c.get("has_accessible_name") and not c.get("text")
    inv["gaps"] = {
        "docks_without_menu_action": [d["id"] for d in docks if not d["menu_action"]],
        "actions_without_shortcut": [a["id"] for a in actions if not a["shortcut"]],
        "controls_without_accessible_name": [c["id"] for c in controls if needs_name(c)],
        "controls_without_actionable_name": [c["id"] for c in controls if "spoken_name" in c and weak_spoken_name(c)],
        "controls_without_object_name": [c["id"] for c in controls if not c.get("has_object_name")],
        "duplicate_shortcuts": [{"sequence": k, "ids": v} for k, v in sorted(seqs.items()) if len(v) > 1],
        "duplicate_mnemonics": mnemonic_dups,
        "local_shortcuts_shadowing_menu_mnemonics": [
            {"sequence": s["sequence"], "id": s["id"], "menu": m["id"]} for s in local for m in inv["menus"] if "/" not in m["title"]
            if m["mnemonic"] and s["sequence"].upper() == "ALT+" + m["mnemonic"].upper()],
        "modal_dialog_sites": [d["id"] for d in inv["dialogs"] if d["kind"] == "source-scan"],
    }
    inv["counts"] = {"menus": len(inv["menus"]), "actions": len(actions), "docks": len(docks),
                     "controls": len(controls), "dialogs": len(inv["dialogs"])}
    return inv


def all_ids(inv):
    ids = [m["id"] for m in inv["menus"]] + [a["id"] for a in inv["actions"]] + [d["id"] for d in inv["docks"]]
    ids += [c["id"] for c in inv["controls"]] + [d["id"] for d in inv["dialogs"]]
    ids += [s["id"] for s in inv.get("local_shortcuts", [])]
    return ids


def refs_in(text):
    seen = []
    for r in REF_RE.findall(text):
        if r not in seen:
            seen.append(r)
    return seen


def check_refs(inv, text):
    known = set(all_ids(inv))
    return [r for r in refs_in(text) if r not in known]


def find_path_leaks(obj, where="$"):
    out = []
    if isinstance(obj, dict):
        for k, v in obj.items():
            out += find_path_leaks(v, f"{where}.{k}")
    elif isinstance(obj, list):
        for i, v in enumerate(obj):
            out += find_path_leaks(v, f"{where}[{i}]")
    elif isinstance(obj, str) and LEAK_RE.search(obj):
        out.append(where)
    return out


def diff_inventories(old, new):
    out = []
    for sec in ("menus", "actions", "docks", "controls", "dialogs", "local_shortcuts"):
        a = {x["id"]: x for x in old.get(sec, [])}
        b = {x["id"]: x for x in new.get(sec, [])}
        out += [f"DRIFT removed {i}" for i in a if i not in b]
        out += [f"DRIFT added {i}" for i in b if i not in a]
        out += [f"DRIFT changed {i}" for i in a if i in b and a[i] != b[i]]
        if not out and list(a) != list(b):
            out.append(f"DRIFT order {sec}")
    for k in sorted(set(old) | set(new)):
        if k in ("menus", "actions", "docks", "controls", "dialogs", "local_shortcuts"):
            continue
        if old.get(k) != new.get(k):
            out.append(f"DRIFT changed {k}")
    return out


# ---------------------------------------------------------------------------------------------- markdown
def _c(v):
    s = "" if v is None else str(v)
    return s.replace("|", "\\|").replace("\n", " ")


def _yn(v):
    return "yes" if v else "no"


def render_md(inv):
    o = ["# MG-302 Baseline UX inventory (generated)", "",
         "Generated by `python -I scripts/ux_inventory.py generate` from the live studio window "
         f"(platform `{inv['platform']}`; dialogs: {inv['dialog_discovery'] or 'n/a'}) plus a source scan of "
         "`src/gui/*.cpp`. Do not edit by hand: CTest `ux.inventory_drift` regenerates this file and fails on any "
         "difference. Curated workflows, duplicates and gaps: [baseline-review.md](baseline-review.md).", "",
         "## Counts", "", "| Menus | Actions | Docks | Controls | Dialogs |", "|---:|---:|---:|---:|---:|",
         "| {menus} | {actions} | {docks} | {controls} | {dialogs} |".format(**inv["counts"]), "",
         "## Menus and actions", "", "| Id | Menu | Text | Mnemonic | Shortcut (portable) | Checkable | Shows dock | Status tip |",
         "|---|---|---|---|---|---|---|---|"]
    for a in inv["actions"]:
        o.append(f"| `{a['id']}` | {_c(a['menu'][5:])} | {_c(a['text'])} | {_c(a['mnemonic'])} | {_c(a['shortcut'])} | "
                 f"{_yn(a['checkable'])} | {('`' + a['shows_dock'] + '`') if a['shows_dock'] else ''} | {_c(a['status_tip'])} |")
    o += ["", "## Docks", "", "| Id | Title | Area | Tab group | Open | Front tab | Panel | Menu action | Controls |",
          "|---|---|---|---|---|---|---|---|---:|"]
    for d in inv["docks"]:
        tg = ", ".join(t[5:] for t in d["tab_group"])
        o.append(f"| `{d['id']}` | {_c(d['title'])} | {d['area']} | {_c(tg)} | {_yn(d['visible'])} | {_yn(d['raised'])} | "
                 f"{_c(short(d['panel_type']))} | {('`' + d['menu_action'] + '`') if d['menu_action'] else 'none'} | {len(d['controls'])} |")
    o += ["", "## Central area", "", "Splitter (vertical): " + ", ".join(inv["window"].get("central", [])) + ".", ""]
    o += ["## Dialogs", "", "| Id | Found | Modal | Entry points | Source files | Controls |", "|---|---|---|---|---|---:|"]
    for d in inv["dialogs"]:
        o.append(f"| `{d['id']}` | {d['kind']} | {_yn(d['modal'])} | {_c(', '.join(d['entries']))} | "
                 f"{_c(', '.join(d['files']))} | {len(d['controls'])} |")
    o += ["", "## Keyboard paths", "", "Menu mnemonics: " + ", ".join(
        f"{m['title']} (Alt+{m['mnemonic']})" for m in inv["menus"] if m["mnemonic"]) + ".", "",
        "| Sequence | Bound to |", "|---|---|"]
    for s in inv["shortcuts"]:
        o.append(f"| {_c(s['sequence'])} | {', '.join('`' + i + '`' for i in s['ids'])} |")
    o += ["", "## Computed gaps", ""]
    g = inv["gaps"]
    for k in ("docks_without_menu_action", "actions_without_shortcut", "modal_dialog_sites"):
        o.append(f"- **{k.replace('_', ' ')}** ({len(g[k])}): " + (", ".join(f"`{x}`" for x in g[k]) or "none"))
    o.append("- **duplicate shortcuts** (%d): " % len(g["duplicate_shortcuts"]) + (
        "; ".join(f"{d['sequence']} -> " + ", ".join(f"`{i}`" for i in d["ids"]) for d in g["duplicate_shortcuts"]) or "none"))
    o.append("- **duplicate mnemonics** (%d): " % len(g["duplicate_mnemonics"]) + (
        "; ".join(f"Alt+{d['mnemonic']} in {d['scope']} -> " + ", ".join(f"`{i}`" for i in d["ids"]) for d in g["duplicate_mnemonics"]) or "none"))
    o.append("- **local shortcuts shadowing a menu mnemonic** (%d): " % len(g["local_shortcuts_shadowing_menu_mnemonics"]) + (
        "; ".join(f"`{d['id']}` vs `{d['menu']}`" for d in g["local_shortcuts_shadowing_menu_mnemonics"]) or "none"))
    o.append(f"- **controls without accessible name and without visible text**: {len(g['controls_without_accessible_name'])} "
             f"of {inv['counts']['controls']} (listed per owner below)")
    o.append(f"- **controls without an actionable spoken name** (MG-529): {len(g.get('controls_without_actionable_name', []))} "
             f"of {inv['counts']['controls']}" + "".join(f" `{x}`" for x in g.get("controls_without_actionable_name", [])))
    o.append(f"- **controls without internal object name**: {len(g['controls_without_object_name'])} of {inv['counts']['controls']}")
    o += ["", "## Controls by owner", ""]
    owners = []
    for c in inv["controls"]:
        if c["owner"] not in owners:
            owners.append(c["owner"])
    for ow in owners:
        o += [f"### {ow}", "", "| Id | Type | Text / tabs | Accessible name | Object name | Hidden |", "|---|---|---|---|---|---|"]
        for c in inv["controls"]:
            if c["owner"] != ow:
                continue
            o.append(f"| `{c['id']}` | {_c(short(c.get('type', '')))} | {_c(c.get('text', ''))} | "
                     f"{_c(c.get('accessible_name', '')) or ('**missing**' if not c.get('text') else '')} | "
                     f"{_yn(c.get('has_object_name'))} | {_yn(c.get('hidden'))} |")
        o.append("")
    return "\n".join(o).rstrip("\n") + "\n"


# ---------------------------------------------------------------------------------------------- tool runs
def run_tool(tool, models_dir, platform, json_out=None, shots=None, triggers=True, program=None):
    env = dict(os.environ)
    env["QT_QPA_PLATFORM"] = platform
    env.pop("MIDIGENESIS_DEV_ANTHROPIC_API_KEY", None)
    cmd = [str(tool)]
    if program:
        cmd.append(program)
    if json_out:
        cmd += ["--json", str(json_out)]
    if shots:
        cmd += ["--screenshots", str(shots)]
    if models_dir:
        cmd += ["--models-dir", str(models_dir)]
    if not triggers:
        cmd.append("--no-triggers")
    r = subprocess.run(cmd, env=env, capture_output=True, text=True, timeout=300)
    if r.returncode != 0:
        raise RuntimeError(f"ux_inventory exit {r.returncode}: {r.stderr.strip() or r.stdout.strip()}")
    return r.stdout.strip()


def generate(tool, models_dir, program=None):
    # Live dialog discovery depends on event-loop timing (a dialog opened by an action is occasionally not caught),
    # so the tool runs three times and the live dialog lists are united; everything else comes from the first run.
    live = None
    with tempfile.TemporaryDirectory(prefix="mg_ux_") as t:
        for i in range(3):
            out = Path(t) / f"live{i}.json"
            run_tool(tool, models_dir, "offscreen", json_out=out, program=program)
            run = json.loads(out.read_text(encoding="utf-8"))
            if live is None:
                live = run
                continue
            seen = {json.dumps(d, sort_keys=True) for d in live.get("dialogs", [])}
            for d in run.get("dialogs", []):
                if json.dumps(d, sort_keys=True) not in seen and not any(
                        x.get("name") == d.get("name") and x.get("entry") == d.get("entry") for x in live["dialogs"]):
                    live["dialogs"].append(d)
    inv = build(live, ROOT)
    leaks = find_path_leaks(inv)
    if leaks:
        raise RuntimeError("path-like text in inventory at " + ", ".join(leaks[:5]))
    return inv


def oracle(inv):
    src = source_counts(ROOT)
    errs = []
    live_actions = [a["objectName"] for a in inv["actions"]]
    live_docks = [d["objectName"] for d in inv["docks"]]
    live_menus = [m["title"] for m in inv["menus"] if "/" not in m["title"]]  # submenus are not menu-bar menus
    if sorted(src["actions"]) != sorted(live_actions):
        errs.append(f"ORACLE actions differ: source-only {sorted(set(src['actions']) - set(live_actions))}, "
                    f"live-only {sorted(set(live_actions) - set(src['actions']))}")
    if sorted(src["docks"]) != sorted(live_docks):
        errs.append(f"ORACLE docks differ: source {sorted(src['docks'])} live {sorted(live_docks)}")
    if src["menus"] != live_menus:
        errs.append(f"ORACLE menus differ: source {src['menus']} live {live_menus}")
    return errs


def cmd_generate(a):
    inv = generate(a.tool, a.models_dir, a.program)
    UX_DIR.mkdir(parents=True, exist_ok=True)
    (UX_DIR / "inventory.json").write_text(dumps(inv), encoding="utf-8", newline="\n")
    (UX_DIR / "inventory.md").write_text(render_md(inv), encoding="utf-8", newline="\n")
    for e in oracle(inv):
        print(e)
    print("generated: " + ", ".join(f"{k}={v}" for k, v in inv["counts"].items()))
    return 0


def qt_minor(v):
    return ".".join(str(v).split(".")[:2])


def strip_shortcuts(inv):
    """Copy of an inventory without Qt-release-dependent shortcut text (used only across Qt versions)."""
    out = json.loads(json.dumps(inv))
    for sec in ("actions", "controls", "menus"):
        for a in out.get(sec, []):
            for k in [k for k in a if "shortcut" in k.lower() or k == "mnemonic"]:
                a.pop(k)
    for k in ("shortcuts", "gaps", "local_shortcuts", "qt_version", "counts"):
        out.pop(k, None)
    return out


def cmd_check(a):
    inv = generate(a.tool, a.models_dir, a.program)
    errs = oracle(inv)
    jpath, mpath = UX_DIR / "inventory.json", UX_DIR / "inventory.md"
    try:
        committed = json.loads(jpath.read_text(encoding="utf-8"))
    except (OSError, ValueError) as e:
        print(f"DRIFT cannot read {jpath.relative_to(ROOT).as_posix()}: {e}")
        return 1
    if qt_minor(committed.get("qt_version", "")) != qt_minor(inv.get("qt_version", "")):
        # Standard key sequences (e.g. Quit) and the derived conflict list depend on the Qt release, so a build
        # against another Qt compares everything except shortcut text; the committed files stay authoritative.
        print(f"NOTE: Qt {inv.get('qt_version') or '?'} differs from the recorded Qt "
              f"{committed.get('qt_version') or '?'}; shortcut texts and shortcut-derived gaps are not compared")
        errs += diff_inventories(strip_shortcuts(committed), strip_shortcuts(inv))
    else:
        errs += diff_inventories(committed, inv)
        if jpath.read_text(encoding="utf-8").replace("\r\n", "\n") != dumps(inv):
            errs.append("DRIFT file docs/round3/ux/inventory.json differs from the regenerated inventory")
        if not mpath.exists() or mpath.read_text(encoding="utf-8").replace("\r\n", "\n") != render_md(inv):
            errs.append("DRIFT file docs/round3/ux/inventory.md differs from the regenerated rendering")
    for name in REVIEW_FILES:
        p = UX_DIR / name
        if p.exists():
            errs += [f"UNRESOLVED {r} (in {name})" for r in check_refs(inv, p.read_text(encoding="utf-8"))]
    if errs:
        print("\n".join(errs))
        print(f"FAIL: {len(errs)} problem(s); if the UI change is intended run: python -I scripts/ux_inventory.py generate --tool <ux_inventory>")
        return 1
    print("OK: inventory matches the live studio (" + ", ".join(f"{k}={v}" for k, v in inv["counts"].items()) + ")")
    return 0


def cmd_screenshots(a):
    manifest, staged = [], []
    with tempfile.TemporaryDirectory(prefix="mg_ux_shots_") as stage:
        # Capture every platform first; committed files are replaced only when all runs succeeded (FR-013).
        for platform in a.platforms.split(","):
            out = Path(stage) / platform
            out.mkdir()
            run_tool(a.tool, a.models_dir, platform, shots=out, triggers=False, program=a.program)
            for m in json.loads((out / "manifest.json").read_text(encoding="utf-8")):
                src = out / m["file"]
                data = src.read_bytes()
                if hashlib.sha256(data).hexdigest() != m["sha256"]:
                    raise RuntimeError(f"hash mismatch for {m['file']}")
                dest_dir = SHOT_DIR if len(data) <= SHOT_LIMIT else EVIDENCE_SHOTS
                m["location"] = dest_dir.relative_to(ROOT).as_posix()
                manifest.append(m)
                staged.append((src, dest_dir))
        SHOT_DIR.mkdir(parents=True, exist_ok=True)
        for old in SHOT_DIR.glob("*.png"):
            old.unlink()
        if EVIDENCE_SHOTS.exists():
            shutil.rmtree(EVIDENCE_SHOTS)
        for src, dest_dir in staged:
            dest_dir.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(src, dest_dir / src.name)
    (SHOT_DIR / "manifest.json").write_text(dumps(manifest), encoding="utf-8", newline="\n")
    small = sum(1 for m in manifest if m["location"].startswith("docs/"))
    print(f"screenshots: {len(manifest)} captured, {small} committed (<= 200 KB), {len(manifest) - small} kept in evidence")
    return 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("command", choices=("generate", "check", "screenshots"))
    ap.add_argument("--tool", type=Path, required=True)
    ap.add_argument("--program", default=None)
    ap.add_argument("--models-dir", type=Path, default=ROOT / "models" / "manifests")
    ap.add_argument("--platforms", default="windows",
                    help="screenshots: comma-separated QPA platforms (default windows; offscreen has no system fonts on Windows hosts)")
    a = ap.parse_args(argv)
    try:
        return {"generate": cmd_generate, "check": cmd_check, "screenshots": cmd_screenshots}[a.command](a)
    except (RuntimeError, OSError, subprocess.TimeoutExpired) as e:
        print(f"ERROR {e}")
        return 2


if __name__ == "__main__":
    sys.exit(main())
