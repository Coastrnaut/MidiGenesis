"""Integration (lead only): merge worker files evidence/literature/C##.json with independent reviews evidence/literature/review-*.json into the
master artifacts. A link counts only if its reviewer recorded identity ok, locator checked, finding accurate and
verdict 'supports'. Unreviewed links never count.

Writes (under docs/lab/paper/): evidence-register.json, claim-evidence-matrix.csv, bibliography.bib,
search-log.jsonl, screening.csv, counterarguments.md, validation-report.md, assertionoutline.md (regenerated),
redteam-register.md and redteam-register.json (red-team side per claim: contrary entries, a/b/c/d answer tallies,
unanswered findings, wording_log counts; report only, it never changes what counts).
usage: python -I tools/integrate.py [selftest]   (run from docs/lab/paper; selftest writes no files)
"""
import csv
import glob
import io
import itertools
import json
import os
import re
import sys
from collections import defaultdict

CLAIMS = [f"C{i:02d}" for i in range(1, 21)]



def review_order(path):
    """Later review rounds override earlier ones: sort round numbers numerically (round10 after round9)."""
    return re.sub(r"round(\d+)", lambda m: "round%04d" % int(m.group(1)), path.replace("\\", "/"))

def norm_key(k):
    return (k or "").strip().lower()


def load_reviews():
    rev = {}
    claims = {}
    missed = defaultdict(list)
    for f in sorted(glob.glob("evidence/literature/review-*.json"), key=review_order):
        d = json.load(open(f, encoding="utf-8"))
        who = d.get("reviewer", os.path.basename(f))
        for l in d.get("links", []):
            rev[(l.get("reason"), norm_key(l.get("work_key")))] = {**l, "reviewer": who}
        for c in d.get("claims", []):
            claims[c.get("id")] = c.get("comment", "")
        for m in d.get("missed_contrary", []):
            cid = ""
            if isinstance(m, dict):
                cid = (m.get("claim") or m.get("reason") or "")[:3]
            missed[cid].append(m)
    return rev, claims, missed


# --- Red-team side (RP-120 T050): report only; never feeds the counting rule or the matrix. ---------------------
CODE_RE = re.compile(r"^\s*([abcd](?:\s*\+\s*[abcd])*)\s*$")
LEAD_CODE_RE = re.compile(r"^\s*([abcd])\s+-\s")  # e.g. "c - conceded (...)" in a claim-level summary string
REASON_PTR_RE = re.compile(r"^(C\d\d-)?R\d+$")
SCOPE_RE = re.compile(r"(C\d\d-R\d+)")
RESPONSE_KEY_RE = re.compile(r"^(redteam_response|review_response|round\d+_review_response)$")
META_STR = {"source", "rp", "verdict", "claim_verdict", "applied_by", "date", "merged", "response", "answer",
            "previous_response", "must_answer", "revised_in", "round", "action", "id", "evidence", "superseded_response",
            "round4", "round4_completion", "round5", "round6", "round7", "round8", "finding", "answer_type", "question",
            "review", "proposed_claim_wording_note"}
LEGEND_KEYS = {"answer_codes"}
LEAD_KEYS = {"unread_leads", "evidence"}  # lists of plain strings (leads, evidence ids); not response items
POINTER_KEYS = {"per_reason"}


def load_contrary_reviews():
    """(scope, work_key) -> sorted review files whose contrary_reviews/contrary_review entries name that contrary entry.
    scope is a reason id (C03-R2) or '<claim>:claim' for claim-level entries."""
    out = defaultdict(set)
    for f in sorted(glob.glob("evidence/literature/review-*.json"), key=review_order):
        try:
            d = json.load(open(f, encoding="utf-8"))
        except (OSError, ValueError):
            continue
        base = os.path.basename(f)
        file_claims = re.findall(r"C\d\d", base)
        for key in ("contrary_reviews", "contrary_review"):
            items = d.get(key) or []
            if not isinstance(items, list):
                continue
            for x in items:
                if not isinstance(x, dict):
                    continue
                wk = norm_key(x.get("work_key"))
                reason = str(x.get("reason") or "")
                m = SCOPE_RE.search(reason)
                if m:
                    out[(m.group(1), wk)].add(base)
                    continue
                cl = str(x.get("claim") or "")
                cids = re.findall(r"C\d\d", cl) or (file_claims if len(file_claims) == 1 else [])
                for cid in cids:
                    out[(f"{cid}:claim", wk)].add(base)
    return {k: sorted(v) for k, v in out.items()}


def code_letters(x):
    """Answer type letters of a response item, or (None, raw) when absent/unparsable."""
    for k in ("answer_type", "answer"):
        v = x.get(k)
        if isinstance(v, str) and CODE_RE.match(v):
            return sorted(set(re.findall(r"[abcd]", v))), v.strip()
    raw = x.get("answer_type")
    return None, (raw if raw is not None else None)


def collect_responses(node, ctx, items, unknown, path):
    """Walk one red-team or review response structure; append response items and list shapes it does not know."""
    if isinstance(node, dict):
        if any(k in node for k in ("finding", "answer_type", "question")) or (
                isinstance(node.get("answer"), str) and CODE_RE.match(node["answer"])):
            letters, raw = code_letters(node)
            if letters is None and raw is not None:
                unknown.append(f"{path}: answer_type value {str(raw)[:40]!r}")
            items.append({**ctx, "id": str(node.get("id") or path.rsplit(".", 1)[-1]),
                          "finding": str(node.get("finding") or node.get("question") or node.get("response") or ""),
                          "letters": letters, "raw": raw})
        for k, v in node.items():
            p = f"{path}.{k}"
            if k in LEGEND_KEYS or k in LEAD_KEYS or k in POINTER_KEYS or REASON_PTR_RE.match(k):
                continue
            if isinstance(v, (list, dict)):
                collect_responses(v, ctx, items, unknown, p)
            elif isinstance(v, str):
                if k in META_STR:
                    continue
                m = LEAD_CODE_RE.match(v)
                if m:
                    items.append({**ctx, "id": k, "finding": v, "letters": [m.group(1)], "raw": m.group(1)})
                else:
                    unknown.append(f"{p}: string {v[:50]!r}")
            elif v is not None and not isinstance(v, (bool, int, float)):
                unknown.append(f"{p}: {type(v).__name__}")
    elif isinstance(node, list):
        for i, x in enumerate(node):
            if isinstance(x, (dict, list)):
                collect_responses(x, ctx, items, unknown, f"{path}[{i}]")
            else:
                unknown.append(f"{path}[{i}]: {type(x).__name__} {str(x)[:50]!r}")
    elif node is not None:
        unknown.append(f"{path}: {type(node).__name__} {str(node)[:50]!r}")


def redteam_side(cid, d, crev):
    """Per-claim red-team summary: contrary entries, answer tallies, unanswered findings, wording_log count."""
    contrary, items, unknown = [], [], []

    def add_contrary(level, scope, x, review_scope):
        if not isinstance(x, dict):
            unknown.append(f"{scope} contrary entry: {type(x).__name__}")
            return
        wk = norm_key(x.get("work_key"))
        contrary.append({"level": level, "scope": scope, "work_key": wk,
                         "title": str(x.get("title") or x.get("work_key") or ""),
                         "stance": x.get("stance"), "review_status": x.get("review_status"),
                         "reviewed_by": crev.get((review_scope, wk), [])})

    cc = d.get("claim_contrary")
    if cc is not None and not isinstance(cc, list):
        unknown.append(f"claim_contrary: {type(cc).__name__}")
    for x in cc if isinstance(cc, list) else []:
        add_contrary("claim", cid, x, f"{cid}:claim")
    if "contrary" in d:  # claim-level 'contrary' (not seen so far; handled if it appears)
        for x in d["contrary"] if isinstance(d["contrary"], list) else []:
            add_contrary("claim", cid, x, f"{cid}:claim")
    removed = 0
    for group, level in (("reasons", "reason"), ("displaced_reasons", "displaced")):
        for i, r in enumerate(d.get(group) or []):
            if not isinstance(r, dict):
                unknown.append(f"{group}[{i}]: {type(r).__name__}")
                continue
            rid = str(r.get("id") or f"{cid}-{group}[{i}]")
            scope_m = SCOPE_RE.search(rid)
            rscope = scope_m.group(1) if scope_m else rid
            con = r.get("contrary") or []
            if not isinstance(con, list):
                unknown.append(f"{rid} contrary: {type(con).__name__}")
                con = []
            for x in con:
                add_contrary(level, rid, x, rscope)
            rc = r.get("removed_contrary")
            removed += len(rc) if isinstance(rc, list) else 0
            for k, v in r.items():
                if RESPONSE_KEY_RE.match(k):
                    kind = "redteam" if k == "redteam_response" else "review"
                    collect_responses(v, {"level": level, "scope": rid, "kind": kind, "source": k}, items, unknown,
                                      f"{rid}.{k}")
    for k, v in d.items():
        if RESPONSE_KEY_RE.match(k):
            kind = "redteam" if k == "redteam_response" else "review"
            collect_responses(v, {"level": "claim", "scope": cid, "kind": kind, "source": k}, items, unknown,
                              f"{cid}.{k}")

    def tally(sel):
        t = {"a": 0, "b": 0, "c": 0, "d": 0, "combined": 0, "none": 0, "items": 0}
        for it in sel:
            t["items"] += 1
            if not it["letters"]:
                t["none"] += 1
                continue
            if len(it["letters"]) > 1:
                t["combined"] += 1
            for ch in it["letters"]:
                t[ch] += 1
        return t

    wl = d.get("wording_log")
    wording = len(wl) if isinstance(wl, list) else 0
    if wl is not None and not isinstance(wl, list):
        unknown.append(f"wording_log: {type(wl).__name__}")
    for r in d.get("reasons") or []:
        if isinstance(r, dict) and isinstance(r.get("wording_log"), list):
            wording += len(r["wording_log"])
    return {"claim": cid, "contrary": contrary, "removed_contrary": removed,
            "redteam": tally([i for i in items if i["kind"] == "redteam"]),
            "review": tally([i for i in items if i["kind"] == "review"]),
            "claim_level_CL": tally([i for i in items if i["id"].startswith("CL-")]),
            "unanswered": [i for i in items if not i["letters"]],
            "wording_log": wording, "unknown_shapes": unknown}


def write_redteam_outputs(sides):
    """redteam-register.md (full per-claim detail), redteam-register.json, and the text of the summary section
    appended to counterarguments.md."""
    def fmt(t):
        return (f"a {t['a']}, b {t['b']}, c {t['c']}, d {t['d']}" + (f" (combined {t['combined']})" if t["combined"]
                                                                    else "") + f"; no answer_type {t['none']}")
    def cell(text):  # whole text on one table line
        return " ".join(str(text).replace("|", "/").split())

    md = ["# Red-team register (generated by tools/integrate.py; report only, never counted)", "",
          "Per claim: contrary entries (claim_contrary, reasons[].contrary, displaced_reasons[].contrary) with stance, "
          "review_status and the review files whose contrary_reviews name the entry; answer-type tallies "
          "(a rebuttal with verified evidence, b narrower wording, c stated concession, d drop or replace) over "
          "redteam_response and review-response structures, claim-level CL- items separately; findings without an "
          "answer type; wording_log entries; and any response shape the tool does not recognise.", ""]
    summary = ["", "## Red-team side (per claim; generated, report only, see redteam-register.md)", "",
               "| Claim | Contrary (claim/reason/displaced) | Reviewed by a review file | Red-team a/b/c/d/none "
               "| Review a/b/c/d/none | CL- a/b/c/d/none | Wording log |",
               "|---|---|---|---|---|---|---|"]
    for s in sides:
        con = s["contrary"]
        lv = defaultdict(int)
        for x in con:
            lv[x["level"]] += 1
        rv = sum(1 for x in con if x["reviewed_by"])

        def abcd(t):
            return f"{t['a']}/{t['b']}/{t['c']}/{t['d']}/{t['none']}"
        summary.append(f"| {s['claim']} | {len(con)} ({lv['claim']}/{lv['reason']}/{lv['displaced']}) | {rv} "
                       f"| {abcd(s['redteam'])} | {abcd(s['review'])} | {abcd(s['claim_level_CL'])} "
                       f"| {s['wording_log']} |")
        md += [f"## {s['claim']}", "",
               f"- Contrary entries: {len(con)} (claim {lv['claim']}, reason {lv['reason']}, displaced "
               f"{lv['displaced']}); named in a review file: {rv}; removed_contrary: {s['removed_contrary']}",
               f"- Red-team answers ({s['redteam']['items']} items): {fmt(s['redteam'])}",
               f"- Review-response answers ({s['review']['items']} items): {fmt(s['review'])}",
               f"- Claim-level CL- items ({s['claim_level_CL']['items']}): {fmt(s['claim_level_CL'])}",
               f"- wording_log entries: {s['wording_log']}", ""]
        if con:
            md += ["| Level | Scope | Work | Stance | review_status | Reviewed by |", "|---|---|---|---|---|---|"]
            for x in con:
                md.append(f"| {x['level']} | {x['scope']} | {cell(x['title'])} ({x['work_key']}) "
                          f"| {x['stance'] or '-'} | {cell(x['review_status'] or '-')} "
                          f"| {', '.join(x['reviewed_by']) or 'none'} |")
            md.append("")
        if s["unanswered"]:
            md.append("Findings without an answer type:")
            for u in s["unanswered"]:
                md.append(f"- {u['source']} {u['scope']} {u['id']}: {' '.join(u['finding'].split())}")
            md.append("")
        if s["unknown_shapes"]:
            md.append("Unrecognised shapes (listed, not counted):")
            md += [f"- {u}" for u in s["unknown_shapes"]]
            md.append("")
    open("redteam-register.md", "w", encoding="utf-8").write("\n".join(md))
    json.dump({"schema": "midigenesis.paper.redteam.v1", "note": "report only; not part of the counting rule",
               "claims": sides}, open("redteam-register.json", "w", encoding="utf-8"), indent=1, ensure_ascii=False)
    return summary


def countable(r):
    if not r:
        return False
    ident = str(r.get("identity", "")).lower()
    return (ident.startswith("ok") and str(r.get("locator_checked", "")).lower().startswith("yes")
            and str(r.get("finding_accurate", "")).lower().startswith("yes")
            and str(r.get("verdict", "")).lower() == "supports")


def bibkey(w):
    first = re.sub(r"[^A-Za-z]", "", (w.get("authors") or "Anon").split(";")[0].split(",")[0].split(" ")[-1]) or "Anon"
    word = re.sub(r"[^A-Za-z]", "", (w.get("title") or "x").split(" ")[0]).lower()
    return f"{first}{w.get('year', '')}{word}"


def bibtex(w, key):
    typ = "article"
    venue = w.get("venue") or ""
    if w.get("version") == "preprint" or "arxiv" in venue.lower():
        typ = "misc"
    elif any(s in venue.lower() for s in ("proc", "conference", "ismir", "acl", "neurips", "icml", "iclr", "symposium",
                                           "workshop", "chi", "emnlp", "naacl")):
        typ = "inproceedings"
    authors = " and ".join(a.strip() for a in (w.get("authors") or "").split(";") if a.strip())
    fields = {"title": w.get("title"), "author": authors, "year": w.get("year")}
    if typ == "article":
        fields["journal"] = venue
    elif typ == "inproceedings":
        fields["booktitle"] = venue
    else:
        fields["howpublished"] = venue or "preprint"
    if w.get("doi"):
        fields["doi"] = w["doi"]
    if w.get("arxiv"):
        fields["eprint"] = w["arxiv"]
        fields["archivePrefix"] = "arXiv"
    if w.get("url"):
        fields["url"] = w["url"]
    body = ",\n".join(f"  {k} = {{{v}}}" for k, v in fields.items() if v)
    return f"@{typ}{{{key},\n{body}\n}}\n"


def link_problems(link):
    """Fields of one source link that a reader must be able to rely on (RP-735). An empty list means no problem."""
    problems = []
    if not isinstance(link.get("music_domain"), bool):
        problems.append("music_domain is not true or false")
    version = str(link.get("version") or "").strip().lower()
    source = str(link.get("cache_source_url") or link.get("source_url") or "").lower()
    if not version:
        problems.append("no version stated")
    elif "arxiv" in source and "arxiv" not in version and not version.startswith("preprint"):
        problems.append("read in an arXiv copy, but the version does not say so")
    return problems


def author_names(text):
    """Author names for comparison: lower case, without "et al." """
    return {a.strip().lower() for a in (text or "").replace(" and ", ";").split(";") if a.strip()} - {"et al.", "et al"}


def shared_authors(counted, works):
    """Pairs of different counted works of one reason that share an author's exact name: (reason, work, work, names)."""
    pairs = []
    for a, b in itertools.combinations(sorted(counted, key=lambda l: (l["reason"], l["work_key"])), 2):
        if a["reason"] == b["reason"] and a["work_key"] != b["work_key"]:
            both = author_names(works[a["work_key"]].get("authors")) & author_names(works[b["work_key"]].get("authors"))
            if both:
                pairs.append((a["reason"], a["work_key"], b["work_key"], sorted(both)))
    return pairs


def main():
    rev, rclaims, missed = load_reviews()
    field_problems = []
    crev = load_contrary_reviews()
    sides = []
    works, links, reasons_out, claims_out = {}, [], [], []
    for cid in CLAIMS:
        f = f"evidence/literature/{cid}.json"
        if not os.path.exists(f):
            claims_out.append({"id": cid, "missing": True})
            continue
        d = json.load(open(f, encoding="utf-8"))
        sides.append(redteam_side(cid, d, crev))
        c = {"id": cid, "claim_text": d.get("claim_text"), "revised_claim": d.get("revised_claim"),
             "counterargument": d.get("counterargument"), "closest_work": d.get("closest_work", []),
             "gaps": d.get("gaps"), "review_comment": rclaims.get(cid, ""), "reasons": []}
        for r in d.get("reasons", []):
            rr = {"id": r["id"], "text": r.get("text"), "revised_text": r.get("revised_text"), "status": r.get("status"),
                  "note": r.get("note", ""),
                  "argument_note": r.get("argument_note", ""),
                  "no_direct_search": r.get("no_direct_search", ""), "contrary": r.get("contrary", []), "links": []}
            seen = set()
            for l in r.get("links", []):
                k = norm_key(l.get("work_key"))
                field_problems += [f"{r['id']} {k}: {p}" for p in link_problems(l)]
                w = works.setdefault(k, {kk: l.get(kk) for kk in ("work_key", "title", "authors", "year", "venue", "doi",
                                                                   "arxiv", "openalex", "url", "version")})
                rv = rev.get((r["id"], k))
                src = l.get("source_url") or l.get("cache_source_url")
                # Round-2 links (revision >= 3) count only with a recorded PDF source and cache hash.
                prov_ok = (l.get("revision") or 0) < 3 or bool(src and l.get("cache_sha256"))
                ok = countable(rv) and l.get("access") == "full_text" and k not in seen and prov_ok
                if ok:
                    seen.add(k)
                link = {"claim": cid, "reason": r["id"], "work_key": k, "locator": l.get("locator"),
                        "finding": l.get("finding"), "entailment": l.get("entailment"), "context": l.get("context"),
                        "limitations": l.get("limitations"), "directness_worker": l.get("directness"),
                        "counterevidence": l.get("counterevidence"), "access": l.get("access"),
                        "cache_sha256": l.get("cache_sha256"), "source_url": src,
                        "revision": l.get("revision"), "provenance_ok": prov_ok,
                        "review": {x: (rv or {}).get(x) for x in ("reviewer", "identity", "locator_checked",
                                                                   "finding_accurate", "verdict", "directness", "notes")},
                        "counted": ok}
                links.append(link)
                rr["links"].append(link)
            rr["countable"] = sum(1 for l in rr["links"] if l["counted"])
            rr["gate"] = "ok" if rr["countable"] >= 2 else "blocked"
            c["reasons"].append(rr)
            reasons_out.append(rr)
        claims_out.append(c)

    used = {l["work_key"] for l in links if l["counted"]}
    keys = {}
    for k in sorted(used):
        b = bibkey(works[k])
        while b in keys.values():
            b += "x"
        keys[k] = b
    reg = {"schema": "midigenesis.paper.evidence.v1", "status": "integrated", "works": [
        {**works[k], "bibkey": keys.get(k), "cited_by_counted_link": k in used} for k in sorted(works)],
        "links": links,
        "verifiedLinks": sum(1 for l in links if l["counted"]),
        "target": {"claims": 20, "reasonsPerClaim": [3, 5], "worksPerReason": [2, 3]}}
    json.dump(reg, open("evidence-register.json", "w", encoding="utf-8"), indent=1, ensure_ascii=False)

    with open("claim-evidence-matrix.csv", "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        w.writerow(["claim", "reason", "work_key", "bibkey", "locator", "directness", "reviewer", "verdict", "counted"])
        for l in links:
            w.writerow([l["claim"], l["reason"], l["work_key"], keys.get(l["work_key"], ""), l["locator"],
                        l["review"].get("directness") or l["directness_worker"], l["review"].get("reviewer"),
                        l["review"].get("verdict"), l["counted"]])

    with open("bibliography.bib", "w", encoding="utf-8") as f:
        for k in sorted(used, key=lambda k: keys[k]):
            f.write(bibtex(works[k], keys[k]) + "\n")

    with open("search-log.jsonl", "w", encoding="utf-8") as out:
        for p in sorted(glob.glob("evidence/literature/search-log-C*.jsonl")):
            for line in open(p, encoding="utf-8"):
                if line.strip():
                    rec = json.loads(line)
                    rec["file"] = os.path.basename(p)
                    out.write(json.dumps(rec, ensure_ascii=False) + "\n")
    rows, header = [], None
    for p in sorted(glob.glob("evidence/literature/screening-C*.csv")):
        rd = list(csv.reader(io.open(p, encoding="utf-8")))
        if rd:
            header = header or rd[0] + ["file"]
            rows += [r + [os.path.basename(p)] for r in rd[1:]]
    with open("screening.csv", "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        if header:
            w.writerow(header)
        w.writerows(rows)

    # Counterargument register
    lines = ["# Counterargument register (integrated from workers and independent reviews)", ""]
    for c in claims_out:
        if c.get("missing"):
            continue
        lines += [f"## {c['id']}", f"- **Strongest counterargument:** {c['counterargument']}"]
        if c["review_comment"]:
            lines.append(f"- **Reviewer:** {c['review_comment']}")
        for r in c["reasons"]:
            for x in r["contrary"]:
                lines.append(f"- {r['id']} contrary: {x.get('title') or x.get('work_key')} ({x.get('locator', '')}): "
                             f"{x.get('finding', '')} Bearing: {x.get('bearing', '')}")
        for m in missed.get(c["id"], []):
            lines.append(f"- Missed by worker (reviewer): {json.dumps(m, ensure_ascii=False)[:400]}")
        lines.append("")
    lines += write_redteam_outputs(sides)
    open("counterarguments.md", "w", encoding="utf-8").write("\n".join(lines))

    # Regenerated assertion outline
    o = ["# Assertion outline (integrated)", "",
         "Generated by tools/integrate.py from evidence/literature/C##.json and the independent reviews. A reason's evidence lists only "
         "links an independent reviewer verified (identity, locator, accurate finding, supports). Reasons with fewer "
         "than 2 such links are marked BLOCKED. Original hypothesis texts are kept where a reason was narrowed or "
         "replaced. Repository experiments never appear here (see experiments.md).", ""]
    for c in claims_out:
        if c.get("missing"):
            o += [f"## {c['id']}", "", "MISSING worker output.", ""]
            continue
        o += [f"## {c['id']}", "", f"**Claim (revised):** {c['revised_claim'] or c['claim_text']}", "",
              f"*Original:* {c['claim_text']}", ""]
        for r in c["reasons"]:
            txt = r["revised_text"] if r["revised_text"] and r["revised_text"] != "same" else r["text"]
            o.append(f"### {r['id']} ({r['status']}; {r['countable']} verified; {r['gate'].upper()})")
            o.append(f"{txt}")
            if r["revised_text"] and r["revised_text"] not in ("same", r["text"]):
                o.append(f"*Original:* {r['text']}")
            n = 0
            for l in r["links"]:
                if l["counted"]:
                    n += 1
                    o.append(f"- E{n}: [{keys[l['work_key']]}] {l['locator']}: {l['finding']} "
                             f"({l['review'].get('directness') or l['directness_worker']})")
            for l in r["links"]:
                if not l["counted"]:
                    why = "" if l["provenance_ok"] else "no recorded PDF source/hash; "
                    o.append(f"- not counted: {l['work_key']} ({why}review: {l['review'].get('verdict') or 'none'}; "
                             f"{(l['review'].get('notes') or '')[:160]})")
            if r.get("argument_note"):
                o.append(f"*Argument:* {r['argument_note']}")
            if r.get("no_direct_search"):
                o.append(f"*No direct study found after:* {r['no_direct_search']}")
            o.append("")
        o += [f"Counterargument: {c['counterargument']}", ""]
    open("assertionoutline.md", "w", encoding="utf-8").write("\n".join(o))

    # Validation report
    nr = len(reasons_out)
    ok_r = sum(1 for r in reasons_out if r["gate"] == "ok")
    counted = [l for l in links if l["counted"]]
    per_reason_dupes = 0
    v = ["# Validation report (RP-027 evidence audit, generated)", "",
         f"- Claims with worker output: {sum(1 for c in claims_out if not c.get('missing'))} of 20",
         f"- Reasons: {nr} (target 80; bounds 60-100); per claim: "
         + ", ".join(f"{c['id']} {len(c.get('reasons', []))}" for c in claims_out),
         f"- Reasons with >=2 verified links: {ok_r}; blocked: {nr - ok_r}",
         f"- Links proposed: {len(links)}; verified and counted: {len(counted)} (target 240; bounds 120-300)",
         f"- Unique works cited by counted links: {len(used)}",
         f"- Links without any review: {sum(1 for l in links if not l['review'].get('verdict'))}",
         f"- Indirect counted links: {sum(1 for l in counted if (l['review'].get('directness') or l['directness_worker']) == 'indirect')}",
         f"- Duplicate study within a reason (counted twice): {per_reason_dupes}", "",
         "## Blocked reasons", ""]
    for r in reasons_out:
        if r["gate"] != "ok":
            v.append(f"- {r['id']}: {r['countable']} verified")
    v += ["", f"## Link fields that are missing or not usable ({len(field_problems)})", ""]
    v += [f"- {p}" for p in field_problems]
    pairs = shared_authors(counted, works)
    v += ["", f"## Counted works of one reason that share an author ({len(pairs)} pairs in "
          f"{len({p[0] for p in pairs})} reasons)", "",
          "Exact names only: a spelling variant is missed, and two people may have the same name. Report only.", ""]
    v += [f"- {reason}: {keys[a]}, {keys[b]} ({', '.join(names)})" for reason, a, b, names in pairs]
    v += ["", "## Reused works (cited under more than one reason)", ""]
    use = defaultdict(set)
    for l in counted:
        use[l["work_key"]].add(l["reason"])
    for k, rs in sorted(use.items(), key=lambda x: -len(x[1])):
        if len(rs) > 1:
            v.append(f"- {keys[k]}: {', '.join(sorted(rs))}")
    open("validation-report.md", "w", encoding="utf-8").write("\n".join(v) + "\n")
    print("\n".join(v[:12]))
    if any("music_domain" in p for p in field_problems):
        sys.exit("integrate: a music_domain value is not true or false, see validation-report.md")


def selftest():
    """One planted case per field fault of RP-735 (findings 4, 5a and 7); writes no files."""
    good = {"music_domain": False, "version": "published"}
    copy = {**good, "cache_source_url": "https://arxiv.org/pdf/1"}
    label, unnamed_copy = "music_domain is not true or false", "read in an arXiv copy, but the version does not say so"
    works = {"a": {"authors": "Ann Lee; Bo Li"}, "b": {"authors": "bo li; Cy Ma"}, "c": {"authors": "Di Wu"}}
    links = [{"reason": "C99-R1", "work_key": k} for k in "abc"] + [{"reason": "C99-R2", "work_key": "b"}]
    cases = [
        ("good link", link_problems(good), []),
        ("music label missing", link_problems({**good, "music_domain": None}), [label]),
        ("music label is a word", link_problems({**good, "music_domain": "symbolic"}), [label]),
        ("music label is a number", link_problems({**good, "music_domain": 1}), [label]),
        ("no version", link_problems({**good, "version": " "}), ["no version stated"]),
        ("arXiv copy not named", link_problems(copy), [unnamed_copy]),
        ("arXiv copy named", link_problems({**copy, "version": "published (arXiv v1 read)"}), []),
        ("two works of one reason share an author", shared_authors(links, works), [("C99-R1", "a", "b", ["bo li"])]),
    ]
    for name, got, want in cases:
        print("PASS" if got == want else "FAIL", name, "->", got)
    return 0 if all(got == want for _, got, want in cases) else 1


if __name__ == "__main__":
    sys.exit(selftest() if sys.argv[1:] == ["selftest"] else main())
