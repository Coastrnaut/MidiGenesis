#!/usr/bin/env python3
"""MG-316: Round 3 research review gate.

Usage: python -I scripts/research_review_check.py [--sources PATH] [--review PATH] [--plan PATH]

Checks the Round 3 part of docs/lab/engineering/research/register/ (IDs S300 and above, three or four digits since MG-583) against
docs/lab/engineering/research/../round3/research/research-review.md and the section-3 evidence table of the Round 3 plan
(docs/lab/engineering/rounds/archive/autocreator-round3.md since the Round 4 activation, MG-582):
  count       >= 40 Round 3 sources whose verification level is not "bibliographic record", and >= 40 distinct
              URLs among them (duplicate registrations do not count twice)
  fields      every Round 3 source has url, access_date (YYYY-MM-DD), locator, verification_level, limitations
  inventory   the review's source inventory lists exactly the Round 3 IDs with their verification levels
  cocreation  >= 5 primary music co-creation studies, each an existing verified Round 3 source
  plan-source every URL in the plan's section-3 table equals a Round 3 source url, https://doi.org/<doi>, or a
              row of the review's URL equivalences table pointing at an existing Round 3 source
  decision    decision rows D-<section><nn> (sections 3-6) with existing sources, a hypothesis and owners in
              MG-302..MG-581; each of sections 3-6 present; D-301..D-313 (one per section-3 table row) present
  sections    required review headings present; independent review has at least one finding row
  clearance   no legal-clearance wording in the review or Round 3 sources
Exit 0 ok, 1 violations (one 'ERROR <rule>: ...' line each), 2 unreadable input. Standard library only, offline.
"""
import argparse
import json
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from source_register import load_register  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
SOURCES = ROOT / "docs" / "lab" / "engineering" / "research"
REVIEW = ROOT / "docs" / "lab" / "engineering" / "rounds" / "round3" / "research" / "research-review.md"
PLAN = ROOT / "docs" / "lab" / "engineering" / "rounds" / "archive" / "autocreator-round3.md"  # MG-582: the Round 3 plan is archived
MIN_VERIFIED = 40
MIN_COCREATION = 5
UNVERIFIED = "bibliographic record"
COCREATION_LEVELS = {"full text", "abstract", "publisher page"}
PLAN_ROWS = 13
REQUIRED_HEADINGS = ("Scope and method", "Source inventory", "URL equivalences", "Primary music co-creation studies",
                     "Decision map", "Limitations", "Contradicting evidence", "Independent review findings")
FORBIDDEN = ("cleared for use", "does not infringe", "non-infringing", "legally cleared", "royalty-free guarantee")
DATE_RE = re.compile(r"^\d{4}-\d{2}-\d{2}$")
SID_RE = re.compile(r"\bS(\d{3,4})\b")
MG_RE = re.compile(r"\bMG-(\d{3})\b")
DEC_RE = re.compile(r"^D-([3-6])(\d{2})$")
URL_RE = re.compile(r"\((https?://[^)\s]+)\)")


def norm_url(u):
    u = u.strip().split("#", 1)[0]
    u = re.sub(r"^https?://", "", u, flags=re.I)
    u = re.sub(r"^www\.", "", u, flags=re.I)
    return u.rstrip("/").lower()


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
    """Rows of the first Markdown table in lines (header and separator removed)."""
    rows, started = [], False
    for ln in lines:
        if ln.startswith("|"):
            started = True
            rows.append(cells(ln))
        elif started:
            break
    return rows[2:] if len(rows) >= 2 else []


def plan_urls(plan_text):
    """URLs of the section-3 evidence table (rows between the table header and the next heading)."""
    sec = sections(plan_text)
    body = next((v for k, v in sec.items() if k.startswith("3.")), None)
    if body is None:
        return None
    rows = table(body)
    return [(i + 1, URL_RE.findall(r[0])) for i, r in enumerate(rows)]


def check(sources_data, review_text, plan_text):
    errs = []
    srcs = sources_data.get("sources", []) if isinstance(sources_data, dict) else []
    r3 = {s["id"]: s for s in srcs if isinstance(s, dict) and isinstance(s.get("id"), str)
          and re.match(r"^S\d{3,4}$", s["id"]) and int(s["id"][1:]) >= 300}
    verified = {k for k, s in r3.items() if s.get("verification_level") != UNVERIFIED}

    # fields
    for k, s in sorted(r3.items()):
        for f in ("url", "access_date", "locator", "verification_level", "limitations"):
            if not (isinstance(s.get(f), str) and s[f].strip()):
                errs.append(f"ERROR fields: {k}.{f} missing or empty")
        if isinstance(s.get("access_date"), str) and not DATE_RE.match(s["access_date"]):
            errs.append(f"ERROR fields: {k}.access_date not YYYY-MM-DD")
    # count
    if len(verified) < MIN_VERIFIED:
        errs.append(f"ERROR count: {len(verified)} verified Round 3 sources, minimum {MIN_VERIFIED}")
    # Duplicate registrations of one URL under several IDs must not inflate the count.
    unique = {norm_url(r3[k]["url"]) for k in verified if isinstance(r3[k].get("url"), str)}
    if len(unique) < MIN_VERIFIED:
        errs.append(f"ERROR count: {len(unique)} distinct verified Round 3 URLs, minimum {MIN_VERIFIED}")

    sec = sections(review_text)
    for h in REQUIRED_HEADINGS:
        if h not in sec:
            errs.append(f"ERROR sections: heading '## {h}' missing")

    # inventory
    inv = {}
    for r in table(sec.get("Source inventory", [])):
        m = re.fullmatch(r"S\d{3,4}", r[0]) if r else None
        if m and len(r) >= 3:
            inv[r[0]] = r[2]
    for k in sorted(set(r3) - set(inv)):
        errs.append(f"ERROR inventory: {k} not listed in the review inventory")
    for k in sorted(set(inv) - set(r3)):
        errs.append(f"ERROR inventory: {k} listed but not a Round 3 source")
    for k in sorted(set(inv) & set(r3)):
        if inv[k] != r3[k].get("verification_level"):
            errs.append(f"ERROR inventory: {k} level '{inv[k]}' differs from register '{r3[k].get('verification_level')}'")

    # cocreation
    co = []
    for r in table(sec.get("Primary music co-creation studies", [])):
        if not r or not re.fullmatch(r"S\d{3,4}", r[0]):
            continue
        sid = r[0]
        if sid not in r3:
            errs.append(f"ERROR cocreation: {sid} is not a Round 3 source")
        elif r3[sid].get("verification_level") not in COCREATION_LEVELS:
            errs.append(f"ERROR cocreation: {sid} level '{r3[sid].get('verification_level')}' not full text/abstract/publisher page")
        elif len(r) < 4 or not all(c for c in r[1:4]):
            errs.append(f"ERROR cocreation: {sid} needs design, population and support columns")
        else:
            co.append(sid)
    if len(set(co)) < MIN_COCREATION:
        errs.append(f"ERROR cocreation: {len(set(co))} primary co-creation studies, minimum {MIN_COCREATION}")

    # plan-source
    known = {}
    for k, s in r3.items():
        if isinstance(s.get("url"), str):
            known[norm_url(s["url"])] = k
        doi = s.get("doi")
        if isinstance(doi, str) and doi.startswith("10."):
            known[norm_url("https://doi.org/" + doi)] = k
    for r in table(sec.get("URL equivalences", [])):
        if len(r) >= 3:
            u = URL_RE.findall(r[0]) or [r[0].strip("<>` ")]
            sid = r[1]
            if sid not in r3:
                errs.append(f"ERROR plan-source: equivalence for {u[0]} points at unknown {sid}")
            elif not r[2]:
                errs.append(f"ERROR plan-source: equivalence for {u[0]} has no reason")
            else:
                known[norm_url(u[0])] = sid
    rows = plan_urls(plan_text)
    matched = 0
    if rows is None or len(rows) != PLAN_ROWS:
        errs.append(f"ERROR plan-source: section-3 table not found or not {PLAN_ROWS} rows in the plan")
        rows = rows or []
    for n, urls in rows:
        miss = [u for u in urls if norm_url(u) not in known]
        for u in miss:
            errs.append(f"ERROR plan-source: row {n} source {u} not in the Round 3 register")
        matched += not miss and bool(urls)

    # decision
    seen, secs = set(), set()
    for r in table(sec.get("Decision map", [])):
        if not r or not r[0].startswith("D-"):
            continue
        did = r[0]
        m = DEC_RE.match(did)
        if not m:
            errs.append(f"ERROR decision: bad id '{did}'")
            continue
        if did in seen:
            errs.append(f"ERROR decision: duplicate {did}")
        seen.add(did)
        secs.add(m.group(1))
        if len(r) < 5:
            errs.append(f"ERROR decision: {did} needs decision, sources, hypothesis, owners")
            continue
        _, stmt, src, hyp, own = r[:5]
        sids = ["S" + x for x in SID_RE.findall(src)]
        if not stmt:
            errs.append(f"ERROR decision: {did} empty decision")
        if not sids:
            errs.append(f"ERROR decision: {did} has no source")
        for x in sids:
            if x not in r3:
                errs.append(f"ERROR decision: {did} cites {x}, not a Round 3 source")
        if len(hyp) < 15:
            errs.append(f"ERROR decision: {did} test hypothesis missing")
        owners = [int(x) for x in MG_RE.findall(own)]
        if not owners:
            errs.append(f"ERROR decision: {did} has no owning feature")
        for o in owners:
            if not 302 <= o <= 581:
                errs.append(f"ERROR decision: {did} owner MG-{o:03d} outside MG-302..MG-581")
    for s in "3456":
        if s not in secs:
            errs.append(f"ERROR decision: no decision for plan section {s}")
    for n in range(1, PLAN_ROWS + 1):
        if f"D-3{n:02d}" not in seen:
            errs.append(f"ERROR decision: D-3{n:02d} (section-3 table row {n}) missing")

    # independent review
    findings = [r for r in table(sec.get("Independent review findings", [])) if r and re.fullmatch(r"R-\d{2}", r[0])]
    if not findings:
        errs.append("ERROR sections: independent review has no R-nn finding rows")
    for r in findings:
        if len(r) < 5 or not all(r[1:5]):
            errs.append(f"ERROR sections: finding {r[0]} needs sources, issue, severity, resolution")
        elif r[3].lower() not in ("high", "medium", "low"):
            errs.append(f"ERROR sections: finding {r[0]} severity '{r[3]}' not high/medium/low")

    # clearance
    low = review_text.lower()
    for p in FORBIDDEN:
        if p in low:
            errs.append(f"ERROR clearance: review contains '{p}'")
    for k, s in sorted(r3.items()):
        blob = json.dumps(s, ensure_ascii=False).lower()
        for p in FORBIDDEN:
            if p in blob:
                errs.append(f"ERROR clearance: {k} contains '{p}'")

    summary = (f"research review: {len(verified)} verified Round 3 sources ({len(unique)} distinct URLs, >={MIN_VERIFIED}), "
               f"{len(set(co))} co-creation studies (>={MIN_COCREATION}), {matched}/{PLAN_ROWS} plan sources, "
               f"{len(seen)} decisions mapped, {len(findings)} review findings, {len(errs)} defects")
    return errs, summary


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--sources", default=str(SOURCES))
    ap.add_argument("--review", default=str(REVIEW))
    ap.add_argument("--plan", default=str(PLAN))
    a = ap.parse_args(argv)
    try:
        data = load_register(a.sources)
        review = Path(a.review).read_text(encoding="utf-8")
        plan = Path(a.plan).read_text(encoding="utf-8")
    except (OSError, ValueError) as e:
        print(f"ERROR input: {e}")
        return 2
    errs, summary = check(data, review, plan)
    for e in errs:
        print(e)
    print(summary)
    return 1 if errs else 0


if __name__ == "__main__":
    sys.exit(main())
