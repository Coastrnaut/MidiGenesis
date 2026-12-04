#!/usr/bin/env python3
"""MG-583: Round 4 research note checker (offline, standard library only).

Usage: python -I scripts/round4_research_check.py --feature MG-583 [--root DIR] [--register PATH]

Checks one Round 4 research note against docs/lab/engineering/research/register/:
  structure       required '## ' headings present (topic sections T1..Tn, decision table, limits, ...)
  decision        decision table rows R4-Dnn: unique ID, sources, decision text, verification of a known kind
                  ('test:', 'checker:', 'inspection:', 'owner-review:' plus an artefact), owners in the Round 4
                  range, topic tags, owner-decision tag (OD-R4-n or '-'); minimum decision count
  source          every source ID cited anywhere in the note is registered
  range           every registered source in the feature's new-ID range is cited by a decision, informs the
                  feature and every owner of the decisions citing it; at least the minimum number cited
  topic           every topic has at least one decision
  owner-decision  every owner decision has at least one decision
  limits          the limits section has at least three bullet points
  fabrication     a 'No user research' statement exists and no sentence claims this project observed people
  hygiene         no user-profile paths and no key-shaped strings
Exit 0 ok, 1 violations (one 'ERROR <rule>: ...' line each), 2 unreadable input. Never touches the network.
"""
import argparse
import json
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from source_register import load_register  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
REGISTER = Path("docs") / "lab" / "engineering" / "research" / "register"

FEATURES = {
    "MG-583": {
        "doc": Path("docs") / "lab" / "engineering" / "rounds" / "round4" / "research" / "onboarding-and-ia.md",
        "topics": {
            "T1": "First-run onboarding",
            "T2": "AI connection from key to model",
            "T3": "Tabbed and workspace layouts",
            "T4": "Command palette",
            "T5": "Panel discoverability and progressive disclosure",
            "T6": "Guided empty states",
            "T7": "AI fallback and error states",
        },
        "headings": ("Scope and method", "No user research", "Owner decisions", "Decision table",
                     "Conflicts and open questions", "Limits"),
        "owner_decisions": ("OD-R4-1", "OD-R4-2", "OD-R4-3", "OD-R4-4", "OD-R4-5"),
        "new_range": (990, 1009),
        "owner_range": (584, 610),
        "min_decisions": 15,
        "min_new_cited": 15,
    },
}

VERIFY_KINDS = ("test", "checker", "inspection", "owner-review")
SID_RE = re.compile(r"\bS(\d{3,4})\b")
MG_RE = re.compile(r"\bMG-(\d{3})\b")
DID_RE = re.compile(r"^R4-D\d{2}$")
OD_RE = re.compile(r"\bOD-R4-\d\b")
TOPIC_RE = re.compile(r"\bT\d\b")
FABRICATION = ("our participants", "participants told", "users told us", "in our study", "we interviewed",
               "our interviews", "usability test showed", "our usability test", "users preferred", "we observed users",
               "our survey")
PROFILE_RE = re.compile(r"[A-Za-z]:\\Users\\", re.I)
KEY_RE = re.compile(r"sk-ant-[A-Za-z0-9_-]{8,}")


def cells(line):
    return [c.strip() for c in line.strip().strip("|").split("|")]


def sections(text):
    lines = text.replace("\r\n", "\n").split("\n")
    heads = [(i, m.group(1).strip()) for i, ln in enumerate(lines) for m in [re.match(r"^## (.+?)\s*$", ln)] if m]
    out = {}
    for k, (i, name) in enumerate(heads):
        end = heads[k + 1][0] if k + 1 < len(heads) else len(lines)
        out[name] = lines[i + 1:end]
    return out


def table(lines):
    rows, started = [], False
    for ln in lines:
        if ln.startswith("|"):
            started = True
            rows.append(cells(ln))
        elif started:
            break
    return rows[2:] if len(rows) >= 2 else []


def check(spec, fid, text, register):
    errs = []
    srcs = {s["id"]: s for s in register.get("sources", []) if isinstance(s, dict) and isinstance(s.get("id"), str)}
    lo, hi = spec["new_range"]
    olo, ohi = spec["owner_range"]
    sec = sections(text)

    # structure
    topic_heads = {}
    for t, name in spec["topics"].items():
        h = f"{t} {name}"
        topic_heads[t] = h
        if h not in sec:
            errs.append(f"ERROR structure: heading '## {h}' missing")
        elif not any(ln.strip() for ln in sec[h]):
            errs.append(f"ERROR structure: section '{h}' is empty")
    for h in spec["headings"]:
        if h not in sec:
            errs.append(f"ERROR structure: heading '## {h}' missing")

    # decision
    rows = [r for r in table(sec.get("Decision table", [])) if r and r[0]]
    seen, topics_hit, ods_hit, cited_new = set(), set(), set(), {}
    for r in rows:
        did = r[0]
        if not DID_RE.match(did):
            errs.append(f"ERROR decision: bad id '{did}'")
            continue
        if did in seen:
            errs.append(f"ERROR decision: duplicate {did}")
        seen.add(did)
        if len(r) < 7:
            errs.append(f"ERROR decision: {did} needs sources, decision, verification, owners, topic, owner decision")
            continue
        _, src, stmt, how, own, top, od = r[:7]
        sids = ["S" + x for x in SID_RE.findall(src)]
        if not sids:
            errs.append(f"ERROR decision: {did} has no source")
        if len(stmt) < 15:
            errs.append(f"ERROR decision: {did} decision text missing")
        kind = how.split(":", 1)[0].strip().lower() if ":" in how else ""
        if kind not in VERIFY_KINDS or len(how.split(":", 1)[1].strip()) < 5:
            errs.append(f"ERROR decision: {did} verification must be one of {'/'.join(VERIFY_KINDS)} ':' artefact")
        owners = [int(x) for x in MG_RE.findall(own)]
        if not owners:
            errs.append(f"ERROR decision: {did} has no owning feature")
        for o in owners:
            if not olo <= o <= ohi:
                errs.append(f"ERROR decision: {did} owner MG-{o:03d} outside MG-{olo:03d}..MG-{ohi:03d}")
        tags = TOPIC_RE.findall(top)
        if not tags:
            errs.append(f"ERROR decision: {did} has no topic tag")
        for t in tags:
            if t not in spec["topics"]:
                errs.append(f"ERROR decision: {did} unknown topic {t}")
            topics_hit.add(t)
        odt = OD_RE.findall(od)
        if not odt and od.strip() != "-":
            errs.append(f"ERROR decision: {did} owner-decision column must name OD-R4-n or '-'")
        for o in odt:
            if o not in spec["owner_decisions"]:
                errs.append(f"ERROR decision: {did} unknown owner decision {o}")
            ods_hit.add(o)
        for s in sids:
            if s in srcs and lo <= int(s[1:]) <= hi:
                cited_new.setdefault(s, set()).update(f"MG-{o:03d}" for o in owners if olo <= o <= ohi)
    if len(seen) < spec["min_decisions"]:
        errs.append(f"ERROR decision: {len(seen)} decisions, minimum {spec['min_decisions']}")

    # source
    all_cited = sorted({"S" + x for x in SID_RE.findall(text)})
    for s in all_cited:
        if s not in srcs:
            errs.append(f"ERROR source: {s} cited but not in {REGISTER.as_posix()}")

    # range
    for s, entry in sorted(srcs.items()):
        n = int(s[1:]) if re.fullmatch(r"S\d{3,4}", s) else -1
        if not lo <= n <= hi:
            continue
        informs = set(entry.get("informs") or [])
        if s not in cited_new:
            if fid in informs:
                errs.append(f"ERROR range: {s} informs {fid} but no decision cites it")
            continue
        if fid not in informs:
            errs.append(f"ERROR range: {s} does not list {fid} in informs")
        for o in sorted(cited_new[s] - informs):
            errs.append(f"ERROR range: {s} cited by a decision owned by {o} but its informs lacks {o}")
    if len(cited_new) < spec["min_new_cited"]:
        errs.append(f"ERROR range: {len(cited_new)} new sources S{lo}..S{hi} cited, minimum {spec['min_new_cited']}")

    # topic / owner-decision
    for t in spec["topics"]:
        if t not in topics_hit:
            errs.append(f"ERROR topic: no decision for {t} ({spec['topics'][t]})")
    for o in spec["owner_decisions"]:
        if o not in ods_hit:
            errs.append(f"ERROR owner-decision: no decision for {o}")

    # limits
    bullets = [ln for ln in sec.get("Limits", []) if ln.lstrip().startswith("- ")]
    if len(bullets) < 3:
        errs.append(f"ERROR limits: {len(bullets)} bullet points in '## Limits', minimum 3")

    # fabrication
    nur = " ".join(sec.get("No user research", [])).lower()
    if "no user research" not in nur:
        errs.append("ERROR fabrication: '## No user research' must state that no user research was done")
    low = text.lower()
    for p in FABRICATION:
        if p in low:
            errs.append(f"ERROR fabrication: note contains '{p}'")

    # hygiene
    if PROFILE_RE.search(text):
        errs.append("ERROR hygiene: user-profile path in note")
    for m in KEY_RE.finditer(text):
        if "fake" not in m.group(0).lower():
            errs.append("ERROR hygiene: key-shaped string in note")

    summary = (f"round4 research {fid}: {len(seen)} decisions, {len(cited_new)} new sources cited, "
               f"{len(all_cited)} sources cited, {len(topics_hit & set(spec['topics']))}/{len(spec['topics'])} topics, "
               f"{len(ods_hit & set(spec['owner_decisions']))}/{len(spec['owner_decisions'])} owner decisions, "
               f"{len(errs)} defects")
    return errs, summary


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--feature", required=True, choices=sorted(FEATURES))
    ap.add_argument("--root", type=Path, default=ROOT)
    ap.add_argument("--register", type=Path, default=None)
    a = ap.parse_args(argv)
    spec = FEATURES[a.feature]
    try:
        text = (a.root / spec["doc"]).read_text(encoding="utf-8")
        register = load_register(a.register or (a.root / REGISTER.parent))
    except (OSError, ValueError) as e:
        print(f"ERROR input: {e}")
        return 2
    errs, summary = check(spec, a.feature, text, register)
    for e in errs:
        print(e)
    print(summary)
    return 1 if errs else 0


if __name__ == "__main__":
    sys.exit(main())
