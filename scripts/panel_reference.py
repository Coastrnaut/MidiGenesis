#!/usr/bin/env python3
"""MG-605: generate and check the panel reference from the Round 4 IA catalogue.

Usage: python -I scripts/panel_reference.py [--root DIR] [--write]

The MG-584 catalogue docs/lab/engineering/rounds/round4/ux/ia-catalogue.json is the single source. Every item of kind page, area, dock, tab,
panel or dialog gets exactly one entry in docs/lab/engineering/rounds/round4/panel-reference.md: what it does, when you need it, where it lives
on the Studio tab pages and in the Panels tab, its keys, the studio help line, its state today and the Round 4 feature
that moves it. Entries carry an explicit anchor "ref-" + the id lower-cased with every run of characters outside a-z
and 0-9 replaced by "-" (the MG-599 help buttons link to it).

Default: check the committed reference. --write renders it first (refused while the catalogue has input defects).
Defect classes (contract: specs/605-mg-605-panel-reference/contracts/panel-reference-format.md): undocumented, extra,
duplicate_anchor, field, stale, input. Prints one line per problem and then
"panel reference: N entries, G groups, D defects"; exit 1 when D > 0. Reads files only; never touches the network.
"""
import argparse
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CATALOGUE = Path("docs/lab/engineering/rounds/round4/ux/ia-catalogue.json")
REFERENCE = Path("docs/lab/engineering/rounds/round4/panel-reference.md")

KINDS = ("page", "area", "dock", "tab", "panel", "dialog")
KIND_WORDS = {"page": "page", "area": "window area", "dock": "panel (dock)", "tab": "panel (tab inside a dock)",
              "panel": "panel", "dialog": "window or dialog"}
FREQUENCY_WORDS = {"every_session": "Every session", "sometimes": "Sometimes", "rare": "Rarely"}
HOME_TYPES = {"studio", "contextual", "settings", "panels", "palette", "retire"}
CONTEXT_PLACES = {"start": "Start", "header": "Header"}
TEXT_FIELDS = ("id", "name", "purpose", "task", "current", "keys", "help", "moved_by")
LABELS = ("Id", "What it does", "When you need it", "On the Studio tab", "In the Panels tab", "Keys", "Help line",
          "Today", "Moved by")
NOT_ANCHORED = "Not anchored in the Panels tab"
ANCHOR_LINE_RE = re.compile(r'^<a id="(ref-[a-z0-9-]+)"></a>$')


def anchor(item_id):
    return "ref-" + re.sub(r"[^a-z0-9]+", "-", item_id.lower()).strip("-")


def esc(text):
    return " ".join(str(text).split()).replace("|", "\\|")


class Catalogue:
    def __init__(self, data):
        self.pages = data["studio_pages"]
        self.groups = data["panels_groups"]
        self.sections = data["settings_sections"]
        self.page_by_id = {p["id"]: p for p in self.pages}
        self.group_by_id = {g["id"]: g for g in self.groups}
        self.section_by_id = {s["id"]: s for s in self.sections}
        self.items = [i for i in data["items"] if i.get("kind") in KINDS]


def load(root, problems):
    path = root / CATALOGUE
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except FileNotFoundError:
        problems.append(f"DEFECT input catalogue: {CATALOGUE.as_posix()} is missing")
        return None
    except (OSError, ValueError) as e:
        problems.append(f"DEFECT input catalogue: {CATALOGUE.as_posix()} cannot be read ({e})")
        return None
    try:
        cat = Catalogue(data)
    except (KeyError, TypeError) as e:
        problems.append(f"DEFECT input catalogue: missing list {e}")
        return None
    for it in cat.items:
        validate(cat, it, problems)
    return cat


def validate(cat, it, problems):
    iid = it.get("id") if isinstance(it.get("id"), str) and it.get("id") else "<no id>"

    def bad(msg):
        problems.append(f"DEFECT input {iid}: {msg}")

    for f in TEXT_FIELDS:
        if not isinstance(it.get(f), str) or not it[f].strip():
            bad(f"field '{f}' must be non-empty text")
    users = it.get("users")
    if not isinstance(users, list) or not users or not all(isinstance(u, str) and u for u in users):
        bad("field 'users' must be a non-empty list of names")
    if it.get("frequency") not in FREQUENCY_WORDS:
        bad(f"unknown frequency {it.get('frequency')!r}")
    if not isinstance(it.get("primary"), bool):
        bad("field 'primary' must be true or false")
    group = it.get("panels_group")
    if group is not None and group not in cat.group_by_id:
        bad(f"unknown panels group {group!r}")
    home = it.get("home")
    if not isinstance(home, dict) or home.get("type") not in HOME_TYPES or not isinstance(home.get("target"), str):
        bad("home must have a known type and a target")
        return
    t, target = home["type"], home["target"]
    if t == "studio" and target not in cat.page_by_id:
        bad(f"unknown studio page {target!r}")
    elif t == "contextual":
        place = target.split("/", 1)[0]
        if place not in cat.page_by_id and place not in CONTEXT_PLACES:
            bad(f"unknown contextual place {place!r}")
    elif t == "settings" and target not in cat.section_by_id:
        bad(f"unknown settings section {target!r}")
    elif t == "panels" and target not in cat.group_by_id:
        bad(f"unknown panels group {target!r}")
    elif t == "retire" and not str(home.get("reason", "")).strip():
        bad("a retired item needs a reason")


def section_of(cat, it):
    t, target = it["home"]["type"], it["home"]["target"]
    if t == "studio":
        return cat.page_by_id[target]["name"]
    if t == "contextual":
        place = target.split("/", 1)[0]
        return CONTEXT_PLACES.get(place) or cat.page_by_id[place]["name"]
    return {"panels": "Panels tab only", "settings": "Settings window", "palette": "Command palette only",
            "retire": "Retired"}[t]


def section_order(cat):
    return ["Start"] + [p["name"] for p in cat.pages] + ["Header", "Panels tab only", "Settings window",
                                                         "Command palette only", "Retired"]


def studio_words(cat, it):
    home = it["home"]
    t, target = home["type"], home["target"]
    if t == "studio":
        p = cat.page_by_id[target]
        return f"The {p['name']} page ({p['key']})"
    if t == "contextual":
        place, _, region = target.partition("/")
        if place == "start":
            where = "The start screen"
        elif place == "header":
            where = "The studio header, on every page"
        else:
            p = cat.page_by_id[place]
            where = f"The {p['name']} page ({p['key']})"
        return f"{where}; region: {region}" if region else where
    if t == "settings":
        return f"Not on a Studio page: the Settings window, section {cat.section_by_id[target]['name']}"
    if t == "panels":
        return f"Not on a Studio page: open it from the Panels tab, group {cat.group_by_id[target]['name']}"
    if t == "palette":
        return "Not on a Studio page: find it with the command palette or its menu"
    return f"Retired ({home['reason']}); use instead: {target}"


def panels_words(cat, it):
    group = it.get("panels_group")
    if group is None and it["home"]["type"] == "panels":
        group = it["home"]["target"]
    if group is None:
        return NOT_ANCHORED
    return f"Group {cat.group_by_id[group]['name']}"


def when_words(it):
    users = ", ".join(u.replace("_", " ") for u in it["users"])
    text = f"{FREQUENCY_WORDS[it['frequency']]}; task: {it['task']}; for {users}"
    return text + "; a primary task" if it["primary"] else text


def entry(cat, it):
    lines = [f'<a id="{anchor(it["id"])}"></a>', f"### {esc(it['name'])}", ""]
    values = (f"`{esc(it['id'])}` ({KIND_WORDS[it['kind']]})", esc(it["purpose"]), esc(when_words(it)),
              esc(studio_words(cat, it)), esc(panels_words(cat, it)), esc(it["keys"]), esc(it["help"]),
              esc(it["current"]), esc(it["moved_by"]))
    lines += [f"- **{label}:** {value}" for label, value in zip(LABELS, values)]
    return lines


def render(cat):
    out = ["# Panel reference (MG-605)", "",
           "Generated from [ia-catalogue.json](ux/ia-catalogue.json) by `python -I scripts/panel_reference.py --write`;",
           "do not edit by hand. CTest `docs.panel_reference` fails when an entry is missing, extra or out of date.",
           "One entry for every page, window area, panel (dock or dock tab) and window of the studio: what it does, when",
           "you need it, where it lives on the Studio tab pages and in the Panels tab, and its keys. \"Today\" is the state",
           "the catalogue records; \"Moved by\" names the Round 4 feature that places it. Design:",
           "[information-architecture.md](ux/information-architecture.md).", "",
           "## Studio pages", "", "| Page | Key | Purpose |", "|---|---|---|"]
    out += [f"| {esc(p['name'])} | {esc(p['key'])} | {esc(p['purpose'])} |" for p in cat.pages]
    out += ["", "## Panels tab", "", "Every panel has one anchor group in the Panels tab.", "",
            "| Group | Purpose | Panels |", "|---|---|---|"]
    for g in cat.groups:
        members = [it for it in cat.items if it.get("panels_group") == g["id"]]
        links = ", ".join(f"[{esc(it['name'])}](#{anchor(it['id'])})" for it in members) or "None"
        out.append(f"| {esc(g['name'])} | {esc(g['purpose'])} | {links} |")
    by_section = {}
    for it in cat.items:
        by_section.setdefault(section_of(cat, it), []).append(it)
    for name in section_order(cat):
        out += ["", f"## {name}", ""]
        items = by_section.get(name, [])
        if not items:
            out.append("None.")
            continue
        for n, it in enumerate(items):
            if n:
                out.append("")
            out += entry(cat, it)
    return "\n".join(out) + "\n"


def check(cat, root, problems):
    expected = render(cat)
    produced = {}
    for it in cat.items:
        a = anchor(it["id"])
        if a in produced:
            problems.append(f"DEFECT duplicate_anchor {a}: {produced[a]} and {it['id']}")
        produced.setdefault(a, it["id"])
    path = root / REFERENCE
    try:
        raw = path.read_bytes()
    except FileNotFoundError:
        raw = None
        problems.append(f"DEFECT stale {REFERENCE.as_posix()}: missing; run with --write")
    text = raw.decode("utf-8", errors="replace") if raw is not None else ""
    lines = text.replace("\r\n", "\n").split("\n")
    seen, blocks, current = {}, {}, None
    for line in lines:
        m = ANCHOR_LINE_RE.match(line)
        if m:
            current = m.group(1)
            seen[current] = seen.get(current, 0) + 1
            blocks.setdefault(current, [])
            continue
        if line.startswith("## "):
            current = None
        elif current is not None:
            blocks[current].append(line)
    for a, n in seen.items():
        if n > 1:
            problems.append(f"DEFECT duplicate_anchor {a}: appears {n} times in {REFERENCE.as_posix()}")
    for a, iid in produced.items():
        if a not in seen:
            problems.append(f"DEFECT undocumented {iid}: no entry with anchor {a}")
    for a in seen:
        if a not in produced:
            problems.append(f"DEFECT extra {a}: no catalogue item renders to this anchor")
    for a, body in blocks.items():
        for label in LABELS:
            if not any(b.startswith(f"- **{label}:**") for b in body):
                problems.append(f"DEFECT field {a}: missing '{label}'")
    for link in re.findall(r"\]\(#(ref-[a-z0-9-]+)\)", text):
        if link not in seen:
            problems.append(f"DEFECT undocumented {link}: Panels tab link without an entry")
    if raw is not None and raw != expected.encode("utf-8"):
        exp = expected.split("\n")
        got = text.split("\n")
        n = next((k for k in range(min(len(exp), len(got))) if exp[k] != got[k]), min(len(exp), len(got)))
        problems.append(f"DEFECT stale {REFERENCE.as_posix()}: differs from the catalogue render at line {n + 1}; "
                        "run with --write")


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--root", default=str(ROOT))
    ap.add_argument("--write", action="store_true")
    args = ap.parse_args(argv)
    root = Path(args.root)
    problems = []
    cat = load(root, problems)
    if cat is not None and not problems:
        if args.write:
            (root / REFERENCE).parent.mkdir(parents=True, exist_ok=True)
            (root / REFERENCE).write_bytes(render(cat).encode("utf-8"))
        check(cat, root, problems)
    for p in problems:
        print(p)
    entries = len(cat.items) if cat else 0
    groups = len(cat.groups) if cat else 0
    print(f"panel reference: {entries} entries, {groups} groups, {len(problems)} defects")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
