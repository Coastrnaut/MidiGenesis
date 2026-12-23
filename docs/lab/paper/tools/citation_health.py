"""RP-180 citation-health builder (research tool, standard library only).

usage (run from docs/lab/paper):
  python -I tools/citation_health.py [--no-network] [--max-vor-searches N] [--vor-budget USD]

Looks up every work of sources.json in OpenAlex through tools/oa.py (--pass review2 --who data), never directly:
batch lookups by index id and DOI (0.0001 USD per 50 works), one newest-first citing page per counted work
(0.0001 USD), and one title search (0.001 USD) per register preprint whose record shows no published location, until
--max-vor-searches or the --vor-budget spend of the shared bucket is reached. Raw results are cached in
out/rp180/health-cache.json (gitignored) so a rerun spends nothing. Writes archive/review-wave2/citation-health.json and .md
(specs/rp-180-review-wave-fact-audit, contracts/citation-health.md).
"""
import json
import os
import string
import subprocess
import sys
import time
import unicodedata

HERE = os.path.dirname(os.path.abspath(__file__))
PAPER = os.path.dirname(HERE)
ROOT = os.path.abspath(os.path.join(PAPER, "..", "..", ".."))
CACHE = os.path.join(ROOT, "out", "rp180", "health-cache.json")
OUT_JSON = os.path.join(PAPER, "archive", "review-wave2", "citation-health.json")
OUT_MD = os.path.join(PAPER, "archive", "review-wave2", "citation-health.md")
RECENT_YEAR = 2025
RECENT_MAX = 5
DOI_PREFIXES = ("https://doi.org/", "http://doi.org/", "https://dx.doi.org/", "http://dx.doi.org/", "doi:")
ARXIV_PREFIXES = ("arxiv:", "https://arxiv.org/abs/", "http://arxiv.org/abs/", "https://arxiv.org/pdf/",
                  "http://arxiv.org/pdf/")
TITLE_CHARACTERS = set(string.ascii_lowercase + string.digits)


class Refused(Exception):
    pass


def oa(*args):
    """Run tools/oa.py from docs/lab/paper and return its parsed JSON output."""
    cmd = [sys.executable, "-I", os.path.join("tools", "oa.py"), "--pass", "review2", "--who", "data"] + list(args)
    r = subprocess.run(cmd, cwd=PAPER, capture_output=True, timeout=120)
    out = r.stdout.decode("utf-8", errors="replace")
    if r.returncode == 2:
        raise Refused(out.strip()[:300])
    if r.returncode != 0:
        return {"error": out.strip()[:300] or r.stderr.decode("utf-8", errors="replace")[:300]}
    return json.loads(out)


def shared_spend():
    cmd = [sys.executable, "-I", os.path.join("tools", "oa.py"), "--pass", "review2", "budget"]
    r = subprocess.run(cmd, cwd=PAPER, capture_output=True, timeout=60)
    b = json.loads(r.stdout.decode("utf-8"))
    return b["per_caller"].get("lead+data+verifiers", 0.0), b


def without_prefix(text, prefixes):
    """The text without the first of the prefixes it starts with; at most one prefix is removed."""
    for prefix in prefixes:
        if text.startswith(prefix):
            return text[len(prefix):]
    return text


def norm_doi(d):
    return without_prefix((d or "").strip().lower(), DOI_PREFIXES)


def norm_oa(i):
    i = (i or "").strip()
    return i.rsplit("/", 1)[-1] if i else ""


def norm_arxiv(a):
    a = without_prefix((a or "").strip().lower(), ARXIV_PREFIXES).replace(".pdf", "")
    paper, v, version = a.rpartition("v")
    return paper if v and version.isdecimal() else a  # 2401.01234v2 -> 2401.01234


def norm_title(t):
    t = unicodedata.normalize("NFKD", t or "").encode("ascii", "ignore").decode().lower()
    words = "".join(c if c in TITLE_CHARACTERS else " " for c in t)
    return " ".join(words.split())


def surname(authors):
    first = (authors or "").split(";")[0].split(" and ")[0].strip()
    if "," in first:
        first = first.split(",")[0]
    parts = norm_title(first).split()
    return parts[-1] if parts else ""


def is_preprint(w):
    v = (w.get("version") or "").lower()
    return w.get("venue_type") == "preprint" or v.startswith("preprint") or v.startswith("arxiv")


def published_location(rec):
    for l in rec.get("locations") or []:
        if l.get("version") == "publishedVersion" and l.get("source_type") in ("journal", "conference"):
            return l
    return None


def citing_flags(citing, this_year):
    """What is incomplete in the citing data of one work, so that nobody reads a gap in the index as a finding."""
    flags = []
    if citing.get("count_total") and not citing["fetched"]:
        flags.append("cited %d times, but the index returned no citing work" % citing["count_total"])
    future = [r for r in citing["recent"] if (r.get("year") or 0) > this_year]
    if future:
        flags.append("%d citing works dated after %d" % (len(future), this_year))
    for field in ("venue", "doi"):
        empty = [r for r in citing["recent"] if not r.get(field)]
        if empty:
            flags.append("%d of %d recent citing works without %s" % (len(empty), len(citing["recent"]), field))
    return flags


def load_cache():
    if os.path.exists(CACHE):
        with open(CACHE, encoding="utf-8") as f:
            return json.load(f)
    return {"records": {}, "cites": {}, "vor": {}}


def save_cache(c):
    os.makedirs(os.path.dirname(CACHE), exist_ok=True)
    with open(CACHE, "w", encoding="utf-8", newline="\n") as f:
        json.dump(c, f, ensure_ascii=False, indent=1)


def main(argv):
    no_net = "--no-network" in argv
    max_vor = int(argv[argv.index("--max-vor-searches") + 1]) if "--max-vor-searches" in argv else 200
    vor_budget = float(argv[argv.index("--vor-budget") + 1]) if "--vor-budget" in argv else 0.20
    with open(os.path.join(PAPER, "sources.json"), encoding="utf-8") as f:
        works = json.load(f)["works"]
    cache = load_cache()
    recs = cache["records"]
    gaps = []
    stopped = None
    lookup_stopped = None

    def keyed(w):
        return {"openalex": norm_oa(w.get("openalex")), "doi": norm_doi(w.get("doi")), "arxiv": norm_arxiv(w.get("arxiv"))}

    # 1. batch lookups: by index id, then DOI (arXiv ids as arXiv DOIs)
    want_oa, want_doi = [], []
    for w in works:
        ids = keyed(w)
        if ids["openalex"] and ("oa:" + ids["openalex"]) not in recs:
            want_oa.append(ids["openalex"])
        elif not ids["openalex"]:
            d = ids["doi"] or ("10.48550/arxiv." + ids["arxiv"] if ids["arxiv"] else "")
            if d and ("doi:" + d) not in recs and "|" not in d and "," not in d:
                want_doi.append(d)
    if not no_net:
        try:
            for field, vals in (("openalex", sorted(set(want_oa))), ("doi", sorted(set(want_doi)))):
                for i in range(0, len(vals), 50):
                    chunk = vals[i:i + 50]
                    res = oa("batch", field, "|".join(chunk))
                    for r in res.get("results", []):
                        recs["oa:" + r["id"]] = r
                        if r.get("doi"):
                            recs["doi:" + norm_doi(r["doi"])] = r
                    for v in chunk:
                        k = ("oa:" + v) if field == "openalex" else ("doi:" + v)
                        if k not in recs:
                            # merged or redirected ids are missing from a filter result: one free single lookup
                            one = oa("get", v if field == "openalex" else "doi:" + v)
                            recs[k] = one if one.get("id") else None
                    save_cache(cache)
        except Refused as e:
            stopped = lookup_stopped = "batch lookups refused: " + str(e)

    def record_for(w):
        ids = keyed(w)
        if ids["openalex"] and recs.get("oa:" + ids["openalex"]):
            return recs["oa:" + ids["openalex"]]
        d = ids["doi"] or ("10.48550/arxiv." + ids["arxiv"] if ids["arxiv"] else "")
        if d and recs.get("doi:" + d):
            return recs["doi:" + d]
        return None

    # 2. citing works for counted works (one page each, newest first)
    counted = [w for w in works if any(u.get("verdict") == "counted" for u in w.get("used_in", []))]
    if not no_net and not stopped:
        try:
            for w in counted:
                rec = record_for(w)
                if not rec or rec["id"] in cache["cites"]:
                    continue
                res = oa("cites", rec["id"], "--per-page", "25")
                if "results" in res:
                    cache["cites"][rec["id"]] = {"count": res.get("count"), "results": res["results"]}
                    save_cache(cache)
        except Refused as e:
            stopped = "citing-work lookups refused: " + str(e)

    # 3. version-of-record search for register preprints without a published location
    searches = 0
    if not no_net and not stopped:
        try:
            for w in works:
                if not is_preprint(w) or w["work_key"] in cache["vor"]:
                    continue
                rec = record_for(w)
                if rec and published_location(rec):
                    continue
                if searches >= max_vor:
                    break
                if shared_spend()[0] + 0.001 > vor_budget:
                    stopped = "version-of-record searches stopped at the %.2f USD shared-bucket limit" % vor_budget
                    break
                q = norm_title(w.get("title"))
                if not q:
                    continue
                res = oa("search", q, "--per-page", "5",
                         "--filter", "primary_location.source.type:journal|conference")
                searches += 1
                cache["vor"][w["work_key"]] = res.get("results", [])
                save_cache(cache)
        except Refused as e:
            stopped = "version-of-record searches refused: " + str(e)

    # 4. assemble rows
    rows = []
    for w in works:
        ids = keyed(w)
        rec = record_for(w)
        claims = sorted({u.get("reason") or u.get("claim") for u in w.get("used_in", []) if u.get("verdict") == "counted"})
        row = {"work_key": w["work_key"], "title": w.get("title"), "year_register": w.get("year"), "ids": ids,
               "venue_register_type": w.get("venue_type"), "version_register": w.get("version"),
               "counted": bool(claims), "claims": claims, "looked_up": rec is not None, "not_looked_up_reason": "",
               "oa_type": None, "oa_publication_date": None, "is_retracted": None, "cited_by_count": None,
               "published_location": None, "vor_candidate": None, "citing": None}
        if not any(ids.values()):
            row["not_looked_up_reason"] = "no identifier in the register"
        elif rec is None:
            row["not_looked_up_reason"] = ("not returned by the index" if not lookup_stopped
                                           else "not covered: " + lookup_stopped)
        else:
            row.update({"oa_id": rec["id"], "oa_type": rec.get("type"), "oa_publication_date": rec.get("publication_date"),
                        "is_retracted": rec.get("is_retracted"), "cited_by_count": rec.get("cited_by")})
            pl = published_location(rec)
            if pl and is_preprint(w):
                row["published_location"] = {k: pl.get(k) for k in ("source", "source_type", "version", "url")}
            c = cache["cites"].get(rec["id"])
            if c is not None:
                recent = [r for r in c["results"] if (r.get("year") or 0) >= RECENT_YEAR][:RECENT_MAX]
                row["citing"] = {"count_total": c.get("count"), "fetched": len(c["results"]),
                                 "recent": [{k: r.get(k) for k in ("id", "doi", "title", "year", "venue", "type", "oa_url")}
                                            for r in recent]}
                row["citing"]["flags"] = citing_flags(row["citing"], time.gmtime().tm_year)
        if w["work_key"] in cache["vor"]:
            sn, tn = surname(w.get("authors")), norm_title(w.get("title"))
            best = None
            for r in cache["vor"][w["work_key"]]:
                rt = norm_title(r.get("title"))
                if not rt or r.get("type") == "preprint" or (rec and r.get("id") == rec.get("id")):
                    continue
                short, long_ = sorted((rt, tn), key=len)
                # same title, or the same title with a subtitle added or dropped (prefix covering >= 60 %)
                title_ok = rt == tn or (long_.startswith(short) and len(short) >= 0.6 * len(long_))
                near = short in long_ and len(short) > 20
                name_ok = bool(sn) and sn == surname(r.get("authors"))
                if title_ok and name_ok:
                    best = dict(r, match="accepted")
                    break
                if (title_ok or near) and best is None:
                    best = dict(r, match="needs_check")
            if best:
                row["vor_candidate"] = {k: best.get(k) for k in ("id", "doi", "title", "year", "venue", "type", "authors",
                                                                  "match")}
        rows.append(row)

    spend, budget = (0.0, {}) if no_net else shared_spend()
    retracted = [r for r in rows if r["is_retracted"]]
    vor_found = [r for r in rows if r["published_location"] or (r["vor_candidate"] or {}).get("match") == "accepted"]
    vor_check = [r for r in rows if (r["vor_candidate"] or {}).get("match") == "needs_check" and r not in vor_found]
    seeds = sorted([r for r in rows if r["citing"] and r["citing"]["recent"]],
                   key=lambda r: -len(r["citing"]["recent"]))
    not_looked = [r for r in rows if not r["looked_up"]]
    vor_not_searched = [w["work_key"] for w in works if is_preprint(w) and w["work_key"] not in cache["vor"]
                        and not (record_for(w) and published_location(record_for(w)))]
    summary = {"works": len(rows), "with_identifier": sum(1 for r in rows if any(r["ids"].values())),
               "looked_up": sum(1 for r in rows if r["looked_up"]), "not_looked_up": len(not_looked),
               "counted": len(counted), "counted_with_citing_page": sum(1 for r in rows if r["counted"] and r["citing"]),
               "retracted": [r["work_key"] for r in retracted],
               "vor_found": [r["work_key"] for r in vor_found], "vor_needs_check": [r["work_key"] for r in vor_check],
               "recent_citing_seeds": [{"work_key": r["work_key"], "claims": r["claims"], "recent": len(r["citing"]["recent"])}
                                       for r in seeds],
               "citing_incomplete": [r["work_key"] for r in rows if r["citing"] and r["citing"]["flags"]],
               "vor_not_searched": vor_not_searched, "vor_searches_this_run": searches,
               "vor_searches_total": len(cache["vor"]), "stopped": stopped,
               "pass_budget": budget, "generated": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())}
    os.makedirs(os.path.dirname(OUT_JSON), exist_ok=True)
    with open(OUT_JSON, "w", encoding="utf-8", newline="\n") as f:
        json.dump({"schema": "rp180-citation-health/1", "summary": summary, "works": rows}, f, ensure_ascii=False,
                  indent=1)
        f.write("\n")
    write_md(summary, rows, retracted, vor_found, vor_check, seeds, not_looked)
    print(json.dumps({k: (v if not isinstance(v, list) else len(v)) for k, v in summary.items() if k != "pass_budget"},
                     indent=1))
    return 0


def esc(t):
    return (t or "").replace("|", "/").replace("\n", " ")


def write_md(s, rows, retracted, vor_found, vor_check, seeds, not_looked):
    by_claim = {}
    for r in seeds:
        for c in r["claims"]:
            by_claim.setdefault(c.split("-")[0], []).append(r)
    L = ["# Citation health of the source register (RP-180)", "",
         "Generated by `tools/citation_health.py` from `sources.json` through the metered OpenAlex tool "
         "(`tools/oa.py --pass review2`). Data in `citation-health.json`. Spec: `specs/rp-180-review-wave-fact-audit`.", "",
         "## Summary", "",
         "| Measure | Value |", "|---|---|",
         "| Register works | %d |" % s["works"], "| With an identifier | %d |" % s["with_identifier"],
         "| Looked up in the index | %d |" % s["looked_up"], "| Not looked up | %d |" % s["not_looked_up"],
         "| Counted works | %d |" % s["counted"], "| Counted works with a citing page | %d |" % s["counted_with_citing_page"],
         "| Retracted | %d |" % len(retracted), "| Preprints with a version of record found | %d |" % len(vor_found),
         "| Version-of-record candidates needing a check | %d |" % len(vor_check),
         "| Counted works with citing works from %d on | %d |" % (RECENT_YEAR, len(seeds)),
         "| Register preprints without a version-of-record search | %d |" % len(s["vor_not_searched"]),
         "| Collection stopped | %s |" % (s["stopped"] or "no"), "",
         "## Retracted works", ""]
    L += ["None of the looked-up works is marked retracted by the index." ] if not retracted else \
        ["- %s: %s (claims %s). Lead action: see below." % (r["work_key"], esc(r["title"]), ", ".join(r["claims"]))
         for r in retracted]
    L += ["", "## Preprints with a version of record", "",
          "| Work | Register version | Version of record | Match |", "|---|---|---|---|"]
    for r in vor_found:
        if r["published_location"]:
            v, m = r["published_location"]["source"], "same index record"
        else:
            v, m = "%s (%s)" % (r["vor_candidate"]["venue"], r["vor_candidate"]["doi"]), "accepted (surname+title)"
        L.append("| %s %s | %s | %s | %s |" % (r["work_key"], esc(r["title"])[:70], esc(r["version_register"])[:40], esc(v), m))
    L += ["", "## Version-of-record candidates needing a manual check", "",
          "| Work | Candidate | Venue |", "|---|---|---|"]
    for r in vor_check:
        c = r["vor_candidate"]
        L.append("| %s %s | %s (%s) | %s |" % (r["work_key"], esc(r["title"])[:60], esc(c["title"])[:60], c["doi"], esc(c["venue"])))
    L += ["", "## Recent citing works by claim (referee seeds)", "",
          "Counted works whose newest citing page has works from %d on (up to %d listed per work in the JSON)." %
          (RECENT_YEAR, RECENT_MAX), ""]
    for c in sorted(by_claim):
        L.append("- **%s**: " % c + "; ".join("%s (%d)" % (r["work_key"], len(r["citing"]["recent"]))
                                               for r in by_claim[c][:12]))
    L += ["", "## Incomplete citing data", "", "| Work | What is missing |", "|---|---|"]
    for r in rows:
        if r["citing"] and r["citing"]["flags"]:
            L.append("| %s | %s |" % (r["work_key"], "; ".join(r["citing"]["flags"])))
    L += ["", "## Works not looked up", "", "| Work | Reason |", "|---|---|"]
    for r in not_looked:
        L.append("| %s %s | %s |" % (r["work_key"], esc(r["title"])[:70], r["not_looked_up_reason"]))
    b = s.get("pass_budget") or {}
    L += ["", "## Spend", "", "Pass total %s USD; shared bucket %s USD; calls %s; refused %s." %
          (b.get("pass_total_usd"), (b.get("per_caller") or {}).get("lead+data+verifiers"), b.get("calls"),
           b.get("refused")), ""]
    with open(OUT_MD, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(L))


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
