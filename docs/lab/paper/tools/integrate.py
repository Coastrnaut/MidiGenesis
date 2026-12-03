"""Integration (lead only): merge worker files lit/C##.json with independent reviews lit/review-*.json into the
master artifacts. A link counts only if its reviewer recorded identity ok, locator checked, finding accurate and
verdict 'supports'. Unreviewed links never count.

Writes (under docs/lab/paper/): evidence-register.json, claim-evidence-matrix.csv, bibliography.bib,
search-log.jsonl, screening.csv, counterarguments.md, validation-report.md, assertionoutline.md (regenerated).
usage: python -I tools/integrate.py   (run from docs/lab/paper)
"""
import csv
import glob
import io
import json
import os
import re
from collections import defaultdict

CLAIMS = [f"C{i:02d}" for i in range(1, 21)]


def norm_key(k):
    return (k or "").strip().lower()


def load_reviews():
    rev = {}
    claims = {}
    missed = defaultdict(list)
    for f in sorted(glob.glob("lit/review-*.json")):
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


def main():
    rev, rclaims, missed = load_reviews()
    works, links, reasons_out, claims_out = {}, [], [], []
    for cid in CLAIMS:
        f = f"lit/{cid}.json"
        if not os.path.exists(f):
            claims_out.append({"id": cid, "missing": True})
            continue
        d = json.load(open(f, encoding="utf-8"))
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
        for p in sorted(glob.glob("lit/search-log-C*.jsonl")):
            for line in open(p, encoding="utf-8"):
                if line.strip():
                    rec = json.loads(line)
                    rec["file"] = os.path.basename(p)
                    out.write(json.dumps(rec, ensure_ascii=False) + "\n")
    rows, header = [], None
    for p in sorted(glob.glob("lit/screening-C*.csv")):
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
    open("counterarguments.md", "w", encoding="utf-8").write("\n".join(lines))

    # Regenerated assertion outline
    o = ["# Assertion outline (integrated)", "",
         "Generated by tools/integrate.py from lit/C##.json and the independent reviews. A reason's evidence lists only "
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
    v += ["", "## Reused works (cited under more than one reason)", ""]
    use = defaultdict(set)
    for l in counted:
        use[l["work_key"]].add(l["reason"])
    for k, rs in sorted(use.items(), key=lambda x: -len(x[1])):
        if len(rs) > 1:
            v.append(f"- {keys[k]}: {', '.join(sorted(rs))}")
    open("validation-report.md", "w", encoding="utf-8").write("\n".join(v) + "\n")
    print("\n".join(v[:12]))


if __name__ == "__main__":
    main()
