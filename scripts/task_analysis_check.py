#!/usr/bin/env python3
"""MG-303: check docs/lab/engineering/rounds/round3/ux/task-analysis.md against the committed MG-302 UX inventory.

Usage: python -I scripts/task_analysis_check.py [--doc PATH] [--inventory PATH]
Checks: the six journeys J1..J6 exist with goal, preconditions, "Completable today", one Mermaid diagram, novice,
experienced and failure tables; step ids are consecutive, every step and failure references at least one
backticked id that exists in the inventory; methods, primary flags, who-values and "addressed by" feature ids
are valid; diagram node ids N*/E*/F* equal the table ids; the summary and Round 3 targets tables match the
recomputed counts and verdicts; novices and experienced users are each affected by at least one failure point.
Exit 0 ok, 1 violations (one 'ERROR ...' line each), 2 unreadable input. Standard library only, no network.
"""
import argparse
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DOC = ROOT / "docs" / "lab" / "engineering" / "rounds" / "round3" / "ux" / "task-analysis.md"
INVENTORY = ROOT / "docs" / "lab" / "engineering" / "rounds" / "round3" / "ux" / "inventory.json"
JOURNEYS = {1: "First song", 2: "Edit", 3: "Revise", 4: "Pause and resume", 5: "Recover", 6: "Export"}
METHODS = {"menu", "button", "shortcut", "typing", "dialog", "selection", "view"}
WHO = {"novice", "experienced", "both"}
REF_RE = re.compile(r"`((?:menu|action|dock|control|dialog|shortcut):[^`\n]+)`")
NODE_RE = re.compile(r"(?<![\w-])([NEFC]\d+)\s*(?:\[|\(|\{)")
FEATURE_RE = re.compile(r"MG-(\d{3})")


def inventory_ids(inv):
    ids = set()
    for sec in ("menus", "actions", "docks", "controls", "dialogs", "local_shortcuts"):
        ids |= {x["id"] for x in inv.get(sec, [])}
    return ids


def _cells(line):
    return [c.strip() for c in line.strip().strip("|").split("|")]


def _table_after(lines, start):
    """Rows (as cell lists) of the first Markdown table at or after line index start, header/separator removed."""
    i = start
    while i < len(lines) and not lines[i].startswith("|"):
        if lines[i].startswith("#") and i > start:
            return []
        i += 1
    rows = []
    while i < len(lines) and lines[i].startswith("|"):
        rows.append(_cells(lines[i]))
        i += 1
    return [r for r in rows[2:]] if len(rows) >= 2 else []


def parse(text):
    lines = text.replace("\r\n", "\n").split("\n")
    heads = [(i, m) for i, ln in enumerate(lines) for m in [re.match(r"^## (.+?)\s*$", ln)] if m]
    sections = {}
    for k, (i, m) in enumerate(heads):
        end = heads[k + 1][0] if k + 1 < len(heads) else len(lines)
        sections[m.group(1)] = (i, end)
    doc = {"journeys": {}, "summary": [], "targets": [], "titles": list(sections)}
    for title, (s, e) in sections.items():
        jm = re.match(r"^J(\d) (.+)$", title)
        body = lines[s:e]
        if jm:
            j = {"name": jm.group(2), "goal": "", "pre": "", "completable": "", "diagrams": [], "novice": [],
                 "experienced": [], "failures": []}
            text_body = "\n".join(body)
            for key, label in (("goal", "Goal"), ("pre", "Preconditions"), ("completable", "Completable today")):
                mm = re.search(r"\*\*" + label + r":\*\*\s*(.+)", text_body)
                j[key] = mm.group(1).strip() if mm else ""
            j["diagrams"] = re.findall(r"```mermaid\n(.*?)```", text_body, flags=re.S)
            for idx, ln in enumerate(body):
                if ln.startswith("### Novice plan"):
                    j["novice"] = _table_after(body, idx)
                elif ln.startswith("### Experienced plan"):
                    j["experienced"] = _table_after(body, idx)
                elif ln.startswith("### Failure points"):
                    j["failures"] = _table_after(body, idx)
            doc["journeys"][int(jm.group(1))] = j
        elif title.startswith("Summary"):
            doc["summary"] = _table_after(body, 0)
        elif title.startswith("Round 3 targets"):
            doc["targets"] = _table_after(body, 0)
    return doc


def check(doc, ids):
    errs = []
    counts = {}
    who_seen = set()
    for n, name in JOURNEYS.items():
        j = doc["journeys"].get(n)
        tag = f"J{n}"
        if j is None:
            errs.append(f"ERROR {tag}: journey '## {tag} {name}' missing")
            continue
        if j["name"] != name:
            errs.append(f"ERROR {tag}: name '{j['name']}' should be '{name}'")
        for key, label in (("goal", "Goal"), ("pre", "Preconditions")):
            if not j[key]:
                errs.append(f"ERROR {tag}: **{label}:** missing")
        if j["completable"] not in ("yes", "no"):
            errs.append(f"ERROR {tag}: **Completable today:** must be yes or no")
        table_ids = set()
        for level, prefix in (("novice", "N"), ("experienced", "E")):
            rows = j[level]
            if not rows:
                errs.append(f"ERROR {tag}: {level} plan table missing or empty")
            primary = 0
            for k, r in enumerate(rows, 1):
                if len(r) != 5:
                    errs.append(f"ERROR {tag} {level} row {k}: expected 5 cells (Step, Action, References, Method, Primary)")
                    continue
                sid, _action, refs, method, prim = r
                if sid != f"{prefix}{k}":
                    errs.append(f"ERROR {tag} {sid}: step ids must be consecutive {prefix}1..{prefix}{len(rows)} (expected {prefix}{k})")
                table_ids.add(sid)
                found = REF_RE.findall(refs)
                if not found:
                    errs.append(f"ERROR {tag} {sid}: step has no inventory reference")
                for ref in found:
                    if ref not in ids:
                        errs.append(f"ERROR {tag} {sid}: unknown reference {ref}")
                if method not in METHODS:
                    errs.append(f"ERROR {tag} {sid}: method '{method}' not in {sorted(METHODS)}")
                if prim not in ("yes", "no"):
                    errs.append(f"ERROR {tag} {sid}: primary must be yes or no")
                primary += prim == "yes"
            counts[(n, level)] = len(rows)
            counts[(n, level + "_primary")] = primary
        fails = j["failures"]
        if not fails:
            errs.append(f"ERROR {tag}: at least one failure point required")
        for k, r in enumerate(fails, 1):
            if len(r) != 6:
                errs.append(f"ERROR {tag} failure row {k}: expected 6 cells (Id, Reference, Failure, Who, Current recovery, Addressed by)")
                continue
            fid, refs, desc, who, recovery, addressed = r
            if fid != f"F{k}":
                errs.append(f"ERROR {tag} {fid}: failure ids must be consecutive F1..F{len(fails)} (expected F{k})")
            table_ids.add(fid)
            found = REF_RE.findall(refs)
            if not found:
                errs.append(f"ERROR {tag} {fid}: failure has no inventory reference")
            for ref in found:
                if ref not in ids:
                    errs.append(f"ERROR {tag} {fid}: unknown reference {ref}")
            if who not in WHO:
                errs.append(f"ERROR {tag} {fid}: who '{who}' not in {sorted(WHO)}")
            else:
                who_seen.add(who)
            if not desc or not recovery:
                errs.append(f"ERROR {tag} {fid}: failure and current recovery must be described")
            feats = [int(x) for x in FEATURE_RE.findall(addressed)]
            if not feats or any(not 302 <= x <= 581 for x in feats):
                errs.append(f"ERROR {tag} {fid}: addressed by must list Round 3 features MG-302..MG-581")
        counts[(n, "failures")] = len(fails)
        if len(j["diagrams"]) != 1:
            errs.append(f"ERROR {tag}: exactly one mermaid diagram required (found {len(j['diagrams'])})")
        else:
            nodes = {x for x in NODE_RE.findall(j["diagrams"][0]) if not x.startswith("C")}
            for x in sorted(table_ids - nodes):
                errs.append(f"ERROR {tag} {x}: missing from diagram")
            for x in sorted(nodes - table_ids):
                errs.append(f"ERROR {tag} {x}: diagram node without a table row")
    if not who_seen & {"novice", "both"}:
        errs.append("ERROR global: no failure point affects novice users")
    if not who_seen & {"experienced", "both"}:
        errs.append("ERROR global: no failure point affects experienced users")

    seen = set()
    for r in doc["summary"]:
        if len(r) != 6 or not re.match(r"^J\d$", r[0]):
            errs.append(f"ERROR summary: malformed row {r}")
            continue
        n = int(r[0][1])
        seen.add(n)
        want = [counts.get((n, "novice")), counts.get((n, "experienced")), counts.get((n, "novice_primary")),
                counts.get((n, "experienced_primary")), counts.get((n, "failures"))]
        got = [int(x) if x.isdigit() else x for x in r[1:]]
        if got != want:
            errs.append(f"ERROR summary J{n}: stated {got} but tables give {want}")
    for n in JOURNEYS:
        if n not in seen:
            errs.append(f"ERROR summary: row J{n} missing")

    if not doc["targets"]:
        errs.append("ERROR targets: '## Round 3 targets' table missing")
    for r in doc["targets"]:
        if len(r) != 5:
            errs.append(f"ERROR targets: malformed row {r}")
            continue
        target, scope, limit, baseline, verdict = r
        m = re.match(r"^J(\d)\s*(.*)$", scope)
        if not m or int(m.group(1)) not in doc["journeys"] or not limit.isdigit():
            errs.append(f"ERROR targets '{target}': scope must be 'J<n> [E-steps]' and limit a number")
            continue
        j = doc["journeys"][int(m.group(1))]
        steps = set(re.findall(r"E\d+", m.group(2)))
        rows = [x for x in j["experienced"] if len(x) == 5 and (not steps or x[0] in steps)]
        prim = sum(1 for x in rows if x[4] == "yes")
        if baseline != str(prim):
            errs.append(f"ERROR targets '{target}': baseline {baseline} but experienced primary actions give {prim}")
        want = "not possible today" if j["completable"] == "no" else ("met" if prim <= int(limit) else "not met")
        if verdict != want:
            errs.append(f"ERROR targets '{target}': verdict '{verdict}' should be '{want}'")
    return errs


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--doc", type=Path, default=DOC)
    ap.add_argument("--inventory", type=Path, default=INVENTORY)
    a = ap.parse_args(argv)
    try:
        text = a.doc.read_text(encoding="utf-8")
        inv = json.loads(a.inventory.read_text(encoding="utf-8"))
    except (OSError, ValueError) as e:
        print(f"ERROR cannot read input: {e}")
        return 2
    doc = parse(text)
    errs = check(doc, inventory_ids(inv))
    if errs:
        print("\n".join(errs))
        print(f"FAIL: {len(errs)} problem(s)")
        return 1
    steps = sum(len(j["novice"]) + len(j["experienced"]) for j in doc["journeys"].values())
    fails = sum(len(j["failures"]) for j in doc["journeys"].values())
    print(f"OK: 6 journeys, {steps} steps, {fails} failure points, all references resolve to the MG-302 inventory")
    return 0


if __name__ == "__main__":
    sys.exit(main())
