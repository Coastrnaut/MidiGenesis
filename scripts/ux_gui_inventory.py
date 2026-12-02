#!/usr/bin/env python3
"""MG-309: static inventory of the studio's named Qt objects (actions, docks, controls) in src/gui.

Usage: python -I scripts/ux_gui_inventory.py [--root DIR] [--json]
Extraction rules: literal setObjectName("x") / setObjectName(QStringLiteral("x")) and the literal name argument of
the known naming helpers below. Any setObjectName call with a non-literal argument that is not one of the known
helper bodies fails (exit 1) so that a new naming helper can never silently hide controls from the capability map.
Never touches the network; reads source text only.
"""
import argparse
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

# (file, helper name, zero-based index of the literal objectName argument, kind)
HELPERS = [
    ("mainwindow.cpp", "dock", 2, "dock"),
    ("mainwindow.cpp", "act", 2, "action"),
    ("composer_session.cpp", "makeTable", 2, "control"),
    ("composer_session.cpp", "button", 1, "control"),
    ("generator_browser.cpp", "makeTable", 1, "control"),
    ("generator_browser.cpp", "button", 1, "control"),
    ("composer_workbench.cpp", "named", 1, "control"),
    ("instrument_preview.cpp", "named", 1, "control"),
    ("instrument_browser.cpp", "named", 1, "control"),  # MG-515
    ("provider_studio.cpp", "named", 1, "control"),
    ("mgl_editor.cpp", "button", 1, "control"),
    ("panels.cpp", "spin", 0, "control"),
    ("export_assistant_dialog.cpp", "box", 1, "control"),  # MG-524 check boxes
    ("studio_shell.cpp", "shellAction", 1, "action"),  # MG-393 Studio 2.0 shell menu commands
    ("studio_shell.cpp", "shellDock", 3, "dock"),      # MG-395 Studio 2.0 shell arrangement docks
    ("global_transport_bar.cpp", "button", 1, "control"),        # MG-396 transport buttons
    ("global_transport_bar.cpp", "readoutLabel", 1, "control"),  # MG-396 transport readouts
    ("project_header_bar.cpp", "makeLabel", 1, "control"),       # MG-397 project header labels
    ("context_inspector.cpp", "inspectorButton", 2, "control"),  # MG-398 inspector buttons
]
# Non-literal setObjectName sites that are helper bodies (or a documented dynamic family).
KNOWN_DYNAMIC = {
    ("composer_session.cpp", "t->setObjectName(name);"),
    ("composer_session.cpp", "b->setObjectName(name);"),
    ("composer_workbench.cpp", "w->setObjectName(QString::fromLatin1(objectName));"),
    ("generator_browser.cpp", "t->setObjectName(objectName);"),
    ("generator_browser.cpp", "b->setObjectName(name);"),
    ("generator_browser.cpp", 'box->setObjectName(qs("generatorParam_" + p.name));'),
    ("instrument_preview.cpp", "w->setObjectName(objectName);"),
    ("instrument_browser.cpp", "w->setObjectName(objectName);"),  # MG-515 named() helper body
    ("mainwindow.cpp", "d->setObjectName(name);"),
    ("mainwindow.cpp", "a->setObjectName(name);"),
    ("mgl_editor.cpp", "b->setObjectName(name);"),
    ("export_assistant_dialog.cpp", "b->setObjectName(name);"),  # MG-524 box() helper body
    ("panels.cpp", "sb->setObjectName(name);"),
    ("provider_studio.cpp", "w->setObjectName(objectName);"),
    ("studio_shell.cpp", "a->setObjectName(QString::fromLatin1(name));"),  # MG-393 shellAction() helper body
    ("studio_shell.cpp", "d->setObjectName(QString::fromLatin1(name));"),  # MG-395 shellDock() helper body
    ("project_header_bar.cpp", "l->setObjectName(QString::fromLatin1(objectName));"),  # MG-397 makeLabel() helper body
    ("context_inspector.cpp", "b->setObjectName(QString::fromLatin1(name));"),  # MG-398 inspectorButton() helper body
    ("global_transport_bar.cpp", "b->setObjectName(name);"),  # MG-396 button() helper body
    ("global_transport_bar.cpp", "l->setObjectName(name);"),  # MG-396 readoutLabel() helper body
    ("template_panel.cpp", 'w->setObjectName(qs("promptTemplateParam_" + p.id));'),  # MG-449 template parameter editors
    ("provider_parameters_panel.cpp", 's->setObjectName(QString("paramsEdit_%1").arg(key));'),  # MG-588 parameter editors
    ("provider_parameters_panel.cpp", 'value->setObjectName(QString("paramsRow_%1").arg(row.key));'),  # MG-588 value cells
    ("provider_parameters_panel.cpp", 'source->setObjectName(QString("paramsSource_%1").arg(row.key));'),  # MG-588 source cells
    ("review_hub.cpp", "void nameObject(QObject* o, const QString& n) { o->setObjectName(n); }"),  # MG-600 families
    ("settings_window.cpp", "void nameObject(QObject* o, const QString& n) { o->setObjectName(n); }"),  # MG-601 families
}
# Dynamic families: one map row with a trailing '*' covers every generated name.
DYNAMIC_FAMILIES = {
    "generatorParam_*": "generator_browser.cpp",
    "promptTemplateParam_*": "template_panel.cpp",
    "paramsEdit_*": "provider_parameters_panel.cpp",  # MG-588: one editor per derived parameter key
    "paramsRow_*": "provider_parameters_panel.cpp",
    "paramsSource_*": "provider_parameters_panel.cpp",
    # MG-600 Review hub: one name per section, view and action of the Qt-free review table
    "reviewPage_*": "review_hub.cpp", "reviewActions_*": "review_hub.cpp", "reviewAction_*": "review_hub.cpp",
    "reviewViews_*": "review_hub.cpp", "reviewView_*": "review_hub.cpp", "reviewPlaceholder_*": "review_hub.cpp",
    "reviewShowHere_*": "review_hub.cpp",
    # MG-601 Settings window: one name per section, entry and bound command of the Qt-free settings table
    "settingsSection_*": "settings_window.cpp", "settingsEntry_*": "settings_window.cpp",
    "settingsControl_*": "settings_window.cpp",
}

LIT = re.compile(r'^\s*(?:QStringLiteral\()?"([A-Za-z_][A-Za-z0-9_]*)"\)?\s*$')
SET_LIT = re.compile(r'setObjectName\(\s*(?:QStringLiteral\(\s*)?"([A-Za-z_][A-Za-z0-9_]*)"')


def strip_comments(text):
    """Remove // and /* */ comments while keeping string and character literals intact."""
    out, i, n = [], 0, len(text)
    while i < n:
        c = text[i]
        if c in "\"'":
            j = i + 1
            while j < n and text[j] != c:
                j += 2 if text[j] == "\\" else 1
            out.append(text[i:j + 1])
            i = j + 1
        elif text.startswith("//", i):
            j = text.find("\n", i)
            i = n if j < 0 else j
        elif text.startswith("/*", i):
            j = text.find("*/", i + 2)
            i = n if j < 0 else j + 2
        else:
            out.append(c)
            i += 1
    return "".join(out)


def call_args(text, open_idx):
    """Split the top-level arguments of the call whose '(' is at open_idx; None if unbalanced."""
    depth, i, start, args = 0, open_idx, open_idx + 1, []
    while i < len(text):
        c = text[i]
        if c in "\"'":
            j = i + 1
            while j < len(text) and text[j] != c:
                j += 2 if text[j] == "\\" else 1
            i = j
        elif c in "([{":
            depth += 1
        elif c in ")]}":
            depth -= 1
            if depth == 0:
                args.append(text[start:i])
                return args
        elif c == "," and depth == 1:
            args.append(text[start:i])
            start = i + 1
        i += 1
    return None


def inventory(root):
    gui = Path(root) / "src" / "gui"
    items, errors = {}, []
    if not gui.is_dir():
        return [], [f"ERROR {gui}: not a directory"]
    for path in sorted(gui.glob("*.cpp")):
        text = strip_comments(path.read_text(encoding="utf-8"))
        fname = path.name

        def add(name, kind):
            entry = items.setdefault(name, {"objectName": name, "kind": kind, "files": []})
            if fname not in entry["files"]:
                entry["files"].append(fname)

        for m in SET_LIT.finditer(text):
            add(m.group(1), "window" if m.group(1) == "MidiGenesisMainWindow" else "control")
        for m in re.finditer(r"setObjectName\s*\(", text):
            args = call_args(text, m.end() - 1)
            if args and len(args) == 1 and LIT.match(args[0]):
                continue
            ls = text.rfind("\n", 0, m.start()) + 1
            le = text.find("\n", m.start())
            s = text[ls:le if le >= 0 else len(text)].strip()
            if (fname, s) not in KNOWN_DYNAMIC:
                errors.append(f"ERROR {fname}: unrecognized non-literal naming site '{s}' (extend ux_gui_inventory.py)")
        for hfile, helper, idx, kind in HELPERS:
            if hfile != fname:
                continue
            found = 0
            for m in re.finditer(r"(?<![A-Za-z0-9_>.:])" + re.escape(helper) + r"\s*\(", text):
                args = call_args(text, m.end() - 1)
                if not args or len(args) <= idx:
                    continue
                lm = LIT.match(args[idx])
                if lm:
                    add(lm.group(1), kind)
                    found += 1
            if found == 0:
                errors.append(f"ERROR {fname}: helper '{helper}' produced no names (renamed? extend ux_gui_inventory.py)")
    for fam, fname in DYNAMIC_FAMILIES.items():
        if (gui / fname).exists():
            items[fam] = {"objectName": fam, "kind": "control-family", "files": [fname]}
    return [items[k] for k in sorted(items)], errors


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--root", type=Path, default=ROOT)
    ap.add_argument("--json", action="store_true")
    a = ap.parse_args(argv)
    items, errors = inventory(a.root)
    if a.json:
        print(json.dumps({"items": items, "errors": errors}, indent=1))
    else:
        for it in items:
            print(f"{it['kind']:15} {it['objectName']:40} {','.join(it['files'])}")
        for e in errors:
            print(e)
        print(f"inventory: {len(items)} named objects, {len(errors)} errors")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
