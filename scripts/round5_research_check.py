#!/usr/bin/env python3
"""MG-613: Round 5 song craft research register checker (offline, standard library only).

Usage: python -I scripts/round5_research_check.py [--root DIR] [--note PATH] [--register PATH]
       python -I scripts/round5_research_check.py --self-test

Checks docs/lab/engineering/rounds/round5/research/song-craft-register.md against docs/lab/engineering/research/register/:
  structure    required '## ' sections are present
  coverage     every Round 5 feature MG-612..MG-643 has exactly one traceability row
  row          decision, claim, limit and test cells are non-empty; feature IDs are Round 5 IDs
  evidence     every evidence item is a registered source ID or an existing repository path; every row cites at
               least one docs/lab path or one source ID
  range        every registered source in S1100..S1149 is cited by a row, informs every feature whose row cites it
               and is listed in that feature's feature_map entry; at least MIN_NEW new sources
  lab-index    every lab index path exists under docs/lab/; at least MIN_LAB rows
  limits       the Limits section has at least three bullets
  fabrication  a 'No listening or user research' section exists; no first-person listening or human-research claim
  hygiene      no user-profile paths and no key-shaped strings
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
NOTE = Path("docs") / "lab" / "engineering" / "rounds" / "round5" / "research" / "song-craft-register.md"
REGISTER = Path("docs") / "lab" / "engineering" / "research"

ROUND5 = [f"MG-{n:03d}" for n in range(612, 644)]
NEW_RANGE = (1100, 1149)
MIN_NEW = 20
MIN_LAB = 10
MIN_LIMITS = 3
HEADINGS = ("Scope and method", "No listening or user research", "Lab evidence index", "Traceability matrix",
            "Sources added", "Limits", "Conflicts and open questions")
PATH_ROOTS = ("docs/", ".autonomy/evidence/", "scripts/", "tests/", "src/")
SID_RE = re.compile(r"\bS(\d{3,4})\b")
PATH_RE = re.compile(r"`([^`\s]+)`")
FABRICATION = ("we listened", "i listened", "our listening test", "our listeners", "listeners preferred our",
               "our participants", "participants told", "users told us", "in our study", "we interviewed",
               "we surveyed", "our survey", "our usability test", "we observed users")
PROFILE_RE = re.compile(r"[A-Za-z]:[\\/]+Users[\\/]", re.I)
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
    """Rows of the first Markdown table in lines, without header and separator."""
    rows, started = [], False
    for ln in lines:
        if ln.strip().startswith("|"):
            c = cells(ln)
            if not started:
                started = True
                continue
            if all(re.fullmatch(r":?-{3,}:?", x) for x in c if x):
                continue
            rows.append(c)
        elif started:
            break
    return rows


def path_exists(root, p):
    p = p.rstrip("/")
    if not p or ".." in p.split("/"):
        return False
    return (root / p).exists()


def check(text, register, root):
    errs = []
    secs = sections(text)
    for h in HEADINGS:
        if h not in secs:
            errs.append(f"ERROR structure: missing section '## {h}'")
    sources = {s.get("id"): s for s in register.get("sources", []) if isinstance(s, dict)}
    fmap = register.get("feature_map", {}) if isinstance(register.get("feature_map"), dict) else {}

    # matrix
    rows = table(secs.get("Traceability matrix", []))
    seen, cited_by = {}, {}
    all_cited = set()
    for r in rows:
        if len(r) < 6:
            errs.append(f"ERROR row: '{r[0] if r else '?'}' has {len(r)} cells, 6 required")
            continue
        fid, decision, evidence, claim, limit, test = r[:6]
        if fid not in ROUND5:
            errs.append(f"ERROR row: feature '{fid}' is not a Round 5 ID (MG-612..MG-643)")
            continue
        seen[fid] = seen.get(fid, 0) + 1
        for name, val in (("decision", decision), ("claim", claim), ("limit", limit), ("test", test)):
            if not val or val in ("-", "n/a", "N/A"):
                errs.append(f"ERROR row: {fid} has an empty {name} cell")
        sids = {f"S{m}" for m in SID_RE.findall(evidence)}
        paths = PATH_RE.findall(evidence)
        if not sids and not paths:
            errs.append(f"ERROR evidence: {fid} cites no source ID and no repository path")
        for sid in sorted(sids):
            if sid not in sources:
                errs.append(f"ERROR evidence: {fid} cites {sid}, which is not in the source register")
            else:
                all_cited.add(sid)
                cited_by.setdefault(sid, set()).add(fid)
        lab = False
        for p in paths:
            if not p.startswith(PATH_ROOTS):
                errs.append(f"ERROR evidence: {fid} path '{p}' is outside the allowed roots")
            elif not path_exists(root, p):
                errs.append(f"ERROR evidence: {fid} path '{p}' does not exist")
            elif p.startswith("docs/lab/") and not p.startswith("docs/lab/engineering/"):  # engineering records are not research evidence
                lab = True
        if not lab and not (sids & set(sources)):
            errs.append(f"ERROR evidence: {fid} cites neither a docs/lab path nor a registered source")
    for fid in ROUND5:
        n = seen.get(fid, 0)
        if n == 0:
            errs.append(f"ERROR coverage: {fid} has no traceability row")
        elif n > 1:
            errs.append(f"ERROR coverage: {fid} has {n} traceability rows")

    # new source range
    lo, hi = NEW_RANGE
    new_ids = sorted((sid for sid in sources if sid and sid[1:].isdigit() and lo <= int(sid[1:]) <= hi),
                     key=lambda s: int(s[1:]))
    if len(new_ids) < MIN_NEW:
        errs.append(f"ERROR range: {len(new_ids)} sources in S{lo}..S{hi}, at least {MIN_NEW} required")
    for sid in new_ids:
        if sid not in cited_by:
            errs.append(f"ERROR range: {sid} is registered but cited by no traceability row")
            continue
        informs = set(sources[sid].get("informs") or [])
        for fid in sorted(cited_by[sid]):
            if fid not in informs:
                errs.append(f"ERROR range: {sid} is cited by {fid} but its informs list lacks {fid}")
            entry = fmap.get(fid)
            if not (isinstance(entry, dict) and sid in (entry.get("sources") or [])):
                errs.append(f"ERROR range: feature_map.{fid} does not list {sid}")

    # lab index
    lab_rows = table(secs.get("Lab evidence index", []))
    nlab = 0
    for r in lab_rows:
        ps = PATH_RE.findall(r[0]) if r else []
        if not ps:
            errs.append(f"ERROR lab-index: row '{r[0] if r else '?'}' names no backticked path")
            continue
        for p in ps:
            if not p.startswith("docs/lab/") or not path_exists(root, p):
                errs.append(f"ERROR lab-index: '{p}' does not exist under docs/lab/")
            else:
                nlab += 1
        if len(r) < 3 or not r[2]:
            errs.append(f"ERROR lab-index: '{ps[0]}' has no limits cell")
    if nlab < MIN_LAB:
        errs.append(f"ERROR lab-index: {nlab} lab documents indexed, at least {MIN_LAB} required")

    # limits
    bullets = [ln for ln in secs.get("Limits", []) if ln.lstrip().startswith("- ")]
    if len(bullets) < MIN_LIMITS:
        errs.append(f"ERROR limits: {len(bullets)} bullets in '## Limits', at least {MIN_LIMITS} required")

    # fabrication and hygiene
    low = text.lower()
    for p in FABRICATION:
        if p in low:
            errs.append(f"ERROR fabrication: phrase '{p}' claims listening or human research by this project")
    if PROFILE_RE.search(text):
        errs.append("ERROR hygiene: user-profile path found")
    if KEY_RE.search(text):
        errs.append("ERROR hygiene: key-shaped string found")
    stats = {"rows": len(rows), "features": sum(1 for f in ROUND5 if seen.get(f) == 1),
             "new_cited": sum(1 for s in new_ids if s in cited_by), "cited": len(all_cited), "lab": nlab}
    return errs, stats


def load(root, note, reg):
    text = (root / note).read_text(encoding="utf-8")
    register = load_register(root / reg)
    return text, register


def _drop_row(text, fid):
    return "\n".join(ln for ln in text.split("\n") if not ln.startswith(f"| {fid} |"))


def _row(text, fid):
    return next(ln for ln in text.split("\n") if ln.startswith(f"| {fid} |"))


def _set_cell(text, fid, idx, value):
    ln = _row(text, fid)
    c = cells(ln)
    c[idx] = value
    return text.replace(ln, "| " + " | ".join(c) + " |")


def _strip_bullets(text, heading):
    out, inside = [], False
    for ln in text.split("\n"):
        if ln.startswith("## "):
            inside = ln.strip() == f"## {heading}"
        if inside and ln.lstrip().startswith("- "):
            continue
        out.append(ln)
    return "\n".join(out)


def self_test(root, note, reg):
    text, register = load(root, note, reg)
    base, _ = check(text, register, root)
    if base:
        print("\n".join(base))
        print("round5 research negative: baseline is not clean, 0 mutations run, 1 failures")
        return 1
    new_cited = None
    for s in register["sources"]:
        if s["id"].startswith("S11") and s["id"][1:].isdigit() and 1100 <= int(s["id"][1:]) <= 1149:
            new_cited = s["id"]
            break
    row612 = _row(text, "MG-612")

    def reg_without_informs(r):
        r = json.loads(json.dumps(r))
        for s in r["sources"]:
            if s["id"] == new_cited:
                s["informs"] = ["MG-643"] if "MG-643" not in s["informs"] else ["MG-612"]
        return r

    def reg_without_fmap(r):
        r = json.loads(json.dumps(r))
        for fid, e in r["feature_map"].items():
            if isinstance(e, dict) and new_cited in (e.get("sources") or []):
                e["sources"] = [x for x in e["sources"] if x != new_cited]
        return r

    def reg_extra_uncited(r):
        r = json.loads(json.dumps(r))
        extra = json.loads(json.dumps(r["sources"][-1]))
        extra["id"] = "S1149"
        extra["informs"] = ["MG-643"]
        r["sources"].append(extra)
        return r

    def reg_few(r):
        r = json.loads(json.dumps(r))
        r["sources"] = [s for s in r["sources"] if not (s["id"][1:].isdigit() and 1100 <= int(s["id"][1:]) <= 1149)]
        return r

    mutations = [
        ("coverage", "drop MG-620 row", _drop_row(text, "MG-620"), register),
        ("coverage", "duplicate MG-612 row", text.replace(row612, row612 + "\n" + row612), register),
        ("row", "empty limit", _set_cell(text, "MG-625", 4, ""), register),
        ("row", "empty test", _set_cell(text, "MG-630", 5, "-"), register),
        ("row", "non-Round-5 feature", text.replace(row612, row612 + "\n" + row612.replace("MG-612", "MG-611")),
         register),
        ("evidence", "unregistered source", _set_cell(text, "MG-631", 2, "S1148"), register),
        ("evidence", "missing path", _set_cell(text, "MG-616", 2, "`docs/lab/no-such-file.md`"), register),
        ("evidence", "no evidence", _set_cell(text, "MG-617", 2, "lab notes"), register),
        ("evidence", "plan path only", _set_cell(text, "MG-641", 2, "`docs/lab/engineering/rounds/round5/round5-plan.md`"), register),
        ("range", "informs mismatch", text, reg_without_informs(register)),
        ("range", "feature map missing", text, reg_without_fmap(register)),
        ("range", "uncited new source", text, reg_extra_uncited(register)),
        ("range", "too few new sources", text, reg_few(register)),
        ("lab-index", "stale lab path", text.replace("| `docs/lab/mcp-trial.md` |", "| `docs/lab/mcp-trial-old.md` |"),
         register),
        ("limits", "limits removed", _strip_bullets(text, "Limits"), register),
        ("structure", "no-listening section dropped", text.replace("## No listening or user research",
                                                                    "## Listening"), register),
        ("fabrication", "listening claim", text + "\nWe listened to every song and preferred H.\n", register),
        ("fabrication", "participants claim", text + "\nOur participants rated the hooks.\n", register),
        ("hygiene", "profile path", text + "\nSee " + "C:" + "\\Users\\someone\\x.txt\n", register),
        ("hygiene", "key string", text + "\n" + "sk-" + "ant-" + "abcdefghijklmnop\n", register),
    ]
    failures = 0
    for rule, name, t, r in mutations:
        errs, _ = check(t, r, root)
        if not any(e.startswith(f"ERROR {rule}:") for e in errs):
            failures += 1
            print(f"NOT REJECTED: {name} (expected rule '{rule}'); got: {errs[:3]}")
    print(f"round5 research negative: {len(mutations) - failures}/{len(mutations)} mutations rejected, "
          f"{failures} failures")
    return 0 if failures == 0 else 1


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--root", type=Path, default=ROOT)
    ap.add_argument("--note", type=Path, default=NOTE)
    ap.add_argument("--register", type=Path, default=REGISTER)
    ap.add_argument("--self-test", action="store_true")
    a = ap.parse_args(argv)
    try:
        text, register = load(a.root, a.note, a.register)
    except (OSError, ValueError) as e:
        print(f"ERROR cannot read input: {e}")
        return 2
    if a.self_test:
        return self_test(a.root, a.note, a.register)
    errs, st = check(text, register, a.root)
    if errs:
        print("\n".join(errs))
        print(f"FAIL: {len(errs)} defect(s)")
        return 1
    print(f"round5 research MG-613: {st['features']}/{len(ROUND5)} features, {st['rows']} rows, "
          f"{st['new_cited']} new sources cited, {st['cited']} sources cited, {st['lab']} lab documents, 0 defects")
    return 0


if __name__ == "__main__":
    sys.exit(main())
