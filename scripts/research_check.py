#!/usr/bin/env python3
"""MG-140: offline structural check of the research source register (docs/lab/engineering/research/register/, one file per entry; a legacy
sources.json file is still accepted with --file).

Usage: python -I scripts/research_check.py [--file PATH] [--register MD]
Checks required fields, identifiers, URLs/DOIs, feature coverage, Markdown drift and forbidden clearance
wording ("cleared for use", "does not infringe", "non-infringing") in any source field.
Exit 0 valid, 1 violations (one 'ERROR ...' line each), 2 unreadable file. Never touches the network.
"""
import argparse
import json
import re
import sys
from collections import Counter
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from source_register import load_register  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
DEFAULT = ROOT / "docs" / "lab" / "engineering" / "research"
DEFAULT_MD = ROOT / "docs" / "lab" / "engineering" / "research" / "source-register.md"
MIN_SOURCES = 40
ACTIVE = [f"MG-{n:03d}" for n in range(137, 302)]
ACTIVE_SET = set(ACTIVE)
# Round 3 (MG-302..MG-581): sources may inform these features and the feature map may list them; coverage of
# every Round 3 feature is not required here (Round 3 notes live in docs/lab/engineering/rounds/round3/research/).
ROUND3 = [f"MG-{n:03d}" for n in range(302, 582)]
# MG-582: Round 4 (MG-582..MG-610, plus the owner amendment MG-611 of 2026-12-02) is informed the same way (Round 4
# notes live in docs/lab/engineering/rounds/round4/research/).
# MG-587: Round 4 source ids may have four digits (S1000+).
ROUND4 = [f"MG-{n:03d}" for n in range(582, 612)]
# MG-613: Round 5 (MG-612..MG-643) is informed the same way (Round 5 notes live in docs/lab/engineering/rounds/round5/research/).
ROUND5 = [f"MG-{n:03d}" for n in range(612, 644)]
# MG-644: Round 6 (MG-644..MG-827, plus the Round 6 amendments of the id map: rp178 MG-828..MG-835, cpptools, ...) is
# informed the same way; its last id derives from scripts/ledger.py (round6_planned_last()).
from ledger import round6_planned_last  # noqa: E402
ROUND6 = [f"MG-{n:03d}" for n in range(644, round6_planned_last() + 1)]
ALLOWED_SET = ACTIVE_SET | set(ROUND3) | set(ROUND4) | set(ROUND5) | set(ROUND6)
REQUIRED = ("id", "category", "title", "authors", "year", "venue", "doi", "url", "access_date",
            "verification_level", "verified_via", "claim", "locator", "limitations",
            "provenance_license", "decision")
CATEGORIES = {"theory", "cognition", "rhythm", "mir-features", "evaluation", "algorithmic",
              "math-stochastic", "orchestration", "api-spec", "protocol", "format-spec",
              "legal-license", "security", "hci", "accessibility", "design-system", "daw-practice"}
LEVELS = {"full text", "abstract", "official page", "publisher page", "bibliographic record"}
FORBIDDEN = ("cleared for use", "does not infringe", "non-infringing")
RATIONALE_PREFIX = "No external source needed:"
# MG-583: the lead assigned S990..S1009, so IDs have three or four digits.
ID_RE = re.compile(r"^S\d{3,4}$")
DOI_RE = re.compile(r"^10\.\d{4,9}/\S+$")
URL_RE = re.compile(r"^https?://[A-Za-z0-9.-]+(:\d+)?(/\S*)?$")
DATE_RE = re.compile(r"^\d{4}-\d{2}-\d{2}$")
MG_RE = re.compile(r"^MG-\d{3}$")


def _text(v):
    return isinstance(v, str) and v.strip() != ""


def _forbidden(value):
    low = value.lower() if isinstance(value, str) else ""
    return [p for p in FORBIDDEN if p in low]


def check(data):
    errs = []
    if not isinstance(data, dict):
        return ["ERROR register: top level must be an object"]
    if data.get("schema_version") not in (1, 2):
        errs.append("ERROR schema_version: must be 1 (legacy sources.json) or 2 (register/ layout)")
    if not (isinstance(data.get("access_date"), str) and DATE_RE.match(data["access_date"])):
        errs.append("ERROR access_date: must be YYYY-MM-DD")
    sources = data.get("sources")
    if not isinstance(sources, list):
        return errs + ["ERROR sources: must be a list"]
    if len(sources) < MIN_SOURCES:
        errs.append(f"ERROR sources: {len(sources)} entries, minimum 40 required")

    ids, dois, informs_of = Counter(), Counter(), {}
    for i, s in enumerate(sources):
        sid = s.get("id") if isinstance(s, dict) and _text(s.get("id")) else f"sources[{i}]"
        if not isinstance(s, dict):
            errs.append(f"ERROR {sid}: entry must be an object")
            continue
        for f in REQUIRED:
            if not _text(s.get(f)):
                errs.append(f"ERROR {sid}.{f}: missing or empty")
        if _text(s.get("id")):
            ids[s["id"]] += 1
            if not ID_RE.match(s["id"]):
                errs.append(f"ERROR {sid}.id: must match S### or S#### ")
        if _text(s.get("category")) and s["category"] not in CATEGORIES:
            errs.append(f"ERROR {sid}.category: '{s['category']}' not in allowed set")
        if _text(s.get("verification_level")) and s["verification_level"] not in LEVELS:
            errs.append(f"ERROR {sid}.verification_level: '{s['verification_level']}' not in allowed set")
        doi = s.get("doi")
        if _text(doi) and doi != "none":
            if not DOI_RE.match(doi):
                errs.append(f"ERROR {sid}.doi: malformed '{doi}'")
            dois[doi.lower()] += 1
        if _text(s.get("url")) and not URL_RE.match(s["url"]):
            errs.append(f"ERROR {sid}.url: malformed '{s['url']}'")
        if _text(s.get("access_date")) and not DATE_RE.match(s["access_date"]):
            errs.append(f"ERROR {sid}.access_date: must be YYYY-MM-DD")
        inf = s.get("informs")
        if not (isinstance(inf, list) and inf):
            errs.append(f"ERROR {sid}.informs: must be a non-empty list")
            inf = []
        for fid in inf:
            if fid not in ALLOWED_SET:
                errs.append(f"ERROR {sid}.informs: unknown feature id {fid} (allowed MG-137..{ROUND6[-1]})")
        informs_of[s.get("id")] = set(inf)
        for f, v in s.items():
            for p in _forbidden(v):
                errs.append(f"ERROR {sid}.{f}: forbidden clearance phrase '{p}'")
    for k, n in ids.items():
        if n > 1:
            errs.append(f"ERROR {k}: duplicate id ({n} entries)")
    for k, n in dois.items():
        if n > 1:
            errs.append(f"ERROR {k}: duplicate doi ({n} entries)")

    fmap = data.get("feature_map")
    by_source = by_rationale = 0
    if not isinstance(fmap, dict):
        errs.append("ERROR feature_map: must be an object")
        fmap = {}
    for fid in fmap:
        if fid not in ALLOWED_SET:
            errs.append(f"ERROR feature_map.{fid}: unknown feature id (allowed MG-137..{ROUND6[-1]})")
    for fid in ACTIVE + [f for f in ROUND3 + ROUND4 + ROUND5 + ROUND6 if f in fmap]:
        e = fmap.get(fid)
        if not isinstance(e, dict):
            errs.append(f"ERROR feature_map.{fid}: not covered")
            continue
        srcs = e.get("sources") or []
        for x in srcs:
            if x not in informs_of:
                errs.append(f"ERROR feature_map.{fid}: references missing source {x}")
            elif fid not in informs_of[x]:
                errs.append(f"ERROR feature_map.{fid}: {x} listed but its informs list lacks {fid} (inconsistent)")
        active = fid in ACTIVE_SET
        if srcs:
            by_source += active
        elif isinstance(e.get("rationale"), str) and e["rationale"].startswith(RATIONALE_PREFIX) \
                and len(e["rationale"]) > len(RATIONALE_PREFIX) + 5:
            by_rationale += active
        else:
            errs.append(f"ERROR feature_map.{fid}: needs sources or a rationale starting '{RATIONALE_PREFIX}'")
    for sid, inf in informs_of.items():
        for fid in sorted(inf & ALLOWED_SET):
            e = fmap.get(fid)
            if fid not in ACTIVE_SET and not isinstance(e, dict):
                errs.append(f"ERROR {sid}.informs: {fid} has no feature_map entry (inconsistent)")
            elif isinstance(e, dict) and sid not in (e.get("sources") or []):
                errs.append(f"ERROR {sid}.informs: {fid} not listing {sid} in feature_map (inconsistent)")

    exc = data.get("excluded", [])
    if not isinstance(exc, list):
        errs.append("ERROR excluded: must be a list")
    else:
        for i, x in enumerate(exc):
            if not (isinstance(x, dict) and _text(x.get("candidate")) and _text(x.get("reason"))):
                errs.append(f"ERROR excluded[{i}]: needs candidate and reason")
    return errs, (by_source, by_rationale)


def check_register_md(data, text):
    """FR-006 drift check: the Markdown register lists exactly the JSON sources and every active feature."""
    errs = []
    known = {s.get("id") for s in data.get("sources", []) if isinstance(s, dict)}
    seen = set(re.findall(r"\*\*(S\d{3,4})\*\*", text))
    for sid in sorted(known - seen):
        errs.append(f"ERROR register.md: source {sid} missing from Markdown register")
    for sid in sorted(seen - known):
        errs.append(f"ERROR register.md: unknown source {sid} not in the JSON register")
    rows = set(re.findall(r"^\| (MG-\d{3}) \|", text, flags=re.M))
    for fid in ACTIVE:
        if fid not in rows:
            errs.append(f"ERROR register.md: feature {fid} missing from feature map table")
    return errs


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--file", type=Path, default=None)
    ap.add_argument("--register", type=Path, default=None,
                    help="Markdown register to drift-check (default: docs/lab/engineering/research/source-register.md when --file is omitted)")
    a = ap.parse_args(argv)
    if a.file is None:
        a.file = DEFAULT
        if a.register is None:
            a.register = DEFAULT_MD
    try:
        data = load_register(a.file)
    except (OSError, ValueError) as e:
        print(f"ERROR cannot read {a.file}: {e}")
        return 2
    res = check(data)
    if isinstance(res, list):
        errs, cov = res, (0, 0)
    else:
        errs, cov = res
    if a.register is not None:
        try:
            errs += check_register_md(data, a.register.read_text(encoding="utf-8"))
        except OSError as e:
            print(f"ERROR cannot read {a.register}: {e}")
            return 2
    if errs:
        print("\n".join(errs))
        print(f"FAIL: {len(errs)} violation(s)")
        return 1
    cats = Counter(s["category"] for s in data["sources"])
    levels = Counter(s["verification_level"] for s in data["sources"])
    print("categories: " + ", ".join(f"{k}={v}" for k, v in sorted(cats.items())))
    print("verification: " + ", ".join(f"{k}={v}" for k, v in sorted(levels.items())))
    print(f"excluded candidates: {len(data.get('excluded', []))}")
    print(f"OK: {len(data['sources'])} sources, {len(ACTIVE)}/{len(ACTIVE)} features covered "
          f"({cov[0]} by source, {cov[1]} by rationale)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
