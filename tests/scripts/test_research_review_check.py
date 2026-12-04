#!/usr/bin/env python3
"""MG-316 negative suite for scripts/research_review_check.py.

Runs the checker on the committed register, review and plan (must pass), then on in-memory mutations; each mutation
must be rejected with an ERROR line naming the expected rule. Offline, standard library only.
"""
import copy
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "scripts"))
import research_review_check as rrc  # noqa: E402

from source_register import load_register  # noqa: E402

SOURCES = load_register(ROOT / "docs/lab/engineering/research")
REVIEW = (ROOT / "docs/lab/engineering/rounds/round3/research/research-review.md").read_text(encoding="utf-8")
PLAN = (ROOT / "docs" / "lab" / "engineering" / "rounds" / "archive" / "autocreator-round3.md").read_text(encoding="utf-8")


def r3(data):
    return [s for s in data["sources"] if int(s["id"][1:]) >= 300]


def mut_sources(fn):
    d = copy.deepcopy(SOURCES)
    fn(d)
    return d, REVIEW, PLAN


def drop_limit(d):
    r3(d)[0]["limitations"] = ""


def bad_date(d):
    r3(d)[0]["access_date"] = "30/11/2026"


def few_verified(d):
    for s in r3(d)[39:]:
        s["verification_level"] = "bibliographic record"


def duplicate_urls(d):
    # All entries stay verified, but only 30 distinct URLs remain.
    for s in r3(d)[30:]:
        s["url"] = r3(d)[0]["url"]


def remove_dpapi(d):
    d["sources"] = [s for s in d["sources"] if "cryptprotectdata" not in s.get("url", "")]


def clearance(d):
    r3(d)[0]["claim"] += " This asset is cleared for use."


def cocreation_level(d):
    next(s for s in d["sources"] if s["id"] == "S326")["verification_level"] = "bibliographic record"


def review_edit(old, new, count=1):
    assert old in REVIEW, old[:60]
    return SOURCES, REVIEW.replace(old, new, count), PLAN


def drop_rows(*prefixes):
    lines = REVIEW.split("\n")
    kept = [ln for ln in lines if not ln.startswith(prefixes)]
    assert len(kept) < len(lines), prefixes
    return SOURCES, "\n".join(kept), PLAN


CASES = [
    ("limit missing", mut_sources(drop_limit), "fields"),
    ("access date malformed", mut_sources(bad_date), "fields"),
    ("fewer than 40 verified", mut_sources(few_verified), "count"),
    ("duplicate URLs inflate count", mut_sources(duplicate_urls), "count"),
    ("plan source removed (DPAPI)", mut_sources(remove_dpapi), "plan-source"),
    ("clearance wording in a source", mut_sources(clearance), "clearance"),
    ("co-creation study only bibliographic", mut_sources(cocreation_level), "cocreation"),
    ("decision row D-306 missing", drop_rows("| D-306 |"), "decision"),
    ("no section-6 decision", drop_rows("| D-6"), "decision"),
    ("decision cites unknown source", review_edit("| S310, S311, S312 | Start, revise", "| S310, S9999 | Start, revise"),
     "decision"),
    ("decision owner out of range", review_edit("| MG-304, MG-459, MG-486 |", "| MG-120 |"), "decision"),
    ("decision without hypothesis", review_edit(
        "| S453, S465 | The piano roll builds and runs on the Qt 6.5 baseline without QRhi headers; the render ADR lists "
        "the supported Qt matrix |", "| S453, S465 | tbd |"), "decision"),
    ("inventory row missing", drop_rows("| S450 | QPainter"), "inventory"),
    ("inventory level differs", review_edit("Music Var... | full text |", "Music Var... | abstract |"), "inventory"),
    ("too few co-creation rows", drop_rows("| S326 | Post-contest", "| S327 | Needfinding", "| S328 | Qualitative",
                                           "| S329 | Iterative", "| S330 | Exploratory"), "cocreation"),
    ("equivalence removed", drop_rows("| (https://research.google/"), "plan-source"),
    ("heading missing", review_edit("## Contradicting evidence", "## Other evidence"), "sections"),
    ("review finding with bad severity", review_edit("| Windows contrast-themes page registered twice | low |",
                                                     "| Windows contrast-themes page registered twice | trivial |"), "sections"),
    ("no review findings", drop_rows("| R-"), "sections"),
    ("clearance wording in review", review_edit("## Limitations\n", "## Limitations\n\nAll assets are non-infringing.\n"),
     "clearance"),
]


def main():
    errs, summary = rrc.check(SOURCES, REVIEW, PLAN)
    failures = []
    if errs:
        failures.append("committed inputs fail: " + "; ".join(errs[:3]))
    for name, (s, r, p), rule in CASES:
        e, _ = rrc.check(s, r, p)
        if not any(x.startswith(f"ERROR {rule}") for x in e):
            failures.append(f"{name}: expected ERROR {rule}, got {e[:2]}")
    for f in failures:
        print("FAIL", f)
    rejected = len(CASES) - sum(1 for f in failures if not f.startswith("committed"))
    print(f"research review negative: {rejected}/{len(CASES)} mutations rejected, {len(failures)} failures")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
