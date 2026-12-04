"""MG-663 (R6-086) citation integrity check in the release: an offline, read-only recomputation of the paper's counted
sources, cached copies and manuscript identifiers against its source register.

Checks
  recount       counted links per reason from lit/C##.json and lit/review-*.json with the paper's own counting rule
                (`countable` loaded by path from docs/lab/paper/tools/integrate.py, never copied), compared with the
                sources.json summary and the SOURCES.md summary line
  cache_hashes  sha256 of every cached copy the register records, as tools/build_sources.py --offline compares them
                (that builder is never run: it rewrites the register); no cache directory -> `cache absent`, not a failure
  keys          every DOI, arXiv id and [@key] citation key in manuscript.md resolves to bibliography.bib and sources.json

No network module is imported; nothing is written under the paper directory. Exit codes (R6-061 table): 0 the check
ran (verdict in result.outcome), 1 internal error, 2 usage, 3 io, 4 parse.

usage: python -I scripts/r6/paper/citation_integrity.py [--paper-dir DIR] [--pdf-dir DIR]... [--rule-file FILE]
                                                         [--out-dir DIR] [--reference-counted N] [--json]
"""
import argparse
import glob
import hashlib
import importlib.util
import json
import os
import re
import sys
import traceback
from collections import Counter, defaultdict

SCHEMA = "mg.r6.citation_integrity/1"
REPO = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
DEFAULT_PAPER = os.path.join(REPO, "docs", "lab", "paper")
DEFAULT_PDF_DIRS = [os.path.join(REPO, "docs", "lab", "pdf"), os.path.join(REPO, "docs", "pdf")]
DEFAULT_RULE = os.path.join(DEFAULT_PAPER, "tools", "integrate.py")
DEFAULT_OUT = os.path.join(REPO, "out", "r6", "paper", "citation-integrity")
CLAIMS = [f"C{i:02d}" for i in range(1, 21)]
FAILING_ID_STATUS = ("bib-gap", "register-gap", "missing")
EXIT_OK, EXIT_INTERNAL, EXIT_USAGE, EXIT_IO, EXIT_PARSE = 0, 1, 2, 3, 4


class CheckError(Exception):
    def __init__(self, code, message):
        super().__init__(message)
        self.code = code


# ----------------------------------------------------------------------------------------------- inputs
def display(path):
    p = os.path.abspath(path)
    try:
        rel = os.path.relpath(p, REPO)
    except ValueError:  # other drive
        return p.replace(os.sep, "/")
    return p.replace(os.sep, "/") if rel.startswith("..") else rel.replace(os.sep, "/")


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


class Inputs:
    """Read-only access to the paper directory; records every file read with its sha256."""

    def __init__(self, paper):
        self.paper = paper
        self.read = {}

    def path(self, rel):
        return os.path.join(self.paper, *rel.split("/"))

    def text(self, rel):
        p = self.path(rel)
        try:
            with open(p, "rb") as f:
                data = f.read()
        except OSError as e:
            raise CheckError(EXIT_IO, f"cannot read {display(p)}: {e.strerror or e}")
        self.read[rel] = hashlib.sha256(data).hexdigest()
        try:
            return data.decode("utf-8-sig")
        except UnicodeDecodeError:
            raise CheckError(EXIT_PARSE, f"{display(p)} is not UTF-8")

    def json(self, rel):
        t = self.text(rel)
        try:
            return json.loads(t)
        except ValueError as e:
            raise CheckError(EXIT_PARSE, f"malformed JSON in {display(self.path(rel))}: {e}")

    def exists(self, rel):
        return os.path.isfile(self.path(rel))


def load_rule(rule_file):
    """Load the paper's counting rule (integrate.py) by path; its main() is guarded, so nothing runs or is written."""
    if not os.path.isfile(rule_file):
        raise CheckError(EXIT_IO, f"rule file not found: {display(rule_file)}")
    saved = sys.dont_write_bytecode
    sys.dont_write_bytecode = True  # never leave __pycache__ inside docs/lab/paper/tools
    try:
        spec = importlib.util.spec_from_file_location("mg663_paper_integrate_rule", rule_file)
        mod = importlib.util.module_from_spec(spec)
        try:
            spec.loader.exec_module(mod)
        except SyntaxError as e:
            raise CheckError(EXIT_PARSE, f"rule file does not parse: {display(rule_file)}: {e}")
    finally:
        sys.dont_write_bytecode = saved
    for name in ("countable", "norm_key", "review_order"):
        if not callable(getattr(mod, name, None)):
            raise CheckError(EXIT_PARSE, f"rule file {display(rule_file)} defines no {name}()")
    return mod


# ----------------------------------------------------------------------------------------------- recount
def load_reviews(inp, rule):
    """(reason, work key) -> review; later review rounds override earlier ones (integrate.load_reviews order)."""
    files = sorted((os.path.relpath(p, inp.paper).replace(os.sep, "/")
                    for p in glob.glob(os.path.join(inp.paper, "lit", "review-*.json"))), key=rule.review_order)
    rev = {}
    for rel in files:
        d = inp.json(rel)
        for l in (d.get("links") or []) if isinstance(d, dict) else []:
            if isinstance(l, dict):
                rev[(l.get("reason"), rule.norm_key(l.get("work_key")))] = l
    return rev


def use_verdict(rule, rv, ok):
    """Same classification as tools/build_sources.py load_links."""
    rverd = str((rv or {}).get("verdict") or "").lower()
    if ok:
        return "counted"
    if not rv:
        return "unreviewed"
    if rverd == "reject":
        return "rejected"
    if rverd in ("partial", "weak"):
        return "partial"
    if rverd == "supports":
        return "not_counted"
    return rverd or "unreviewed"


def recount(inp, rule, sources, reference):
    rev = load_reviews(inp, rule)
    uses, per_reason, linked = [], {}, set()
    gated = 0
    for cid in CLAIMS:
        rel = f"lit/{cid}.json"
        if not inp.exists(rel):
            continue
        d = inp.json(rel)
        for r in d.get("reasons", []) if isinstance(d, dict) else []:
            rid = r.get("id")
            seen, seen_gated, nth = set(), set(), Counter()
            per_reason.setdefault(rid, 0)
            for l in r.get("links", []) or []:
                k = rule.norm_key(l.get("work_key"))
                linked.add((rid, k))
                rv = rev.get((rid, k))
                ok = bool(rule.countable(rv)) and l.get("access") == "full_text" and k not in seen
                if ok:
                    seen.add(k)
                    per_reason[rid] += 1
                src = l.get("source_url") or l.get("cache_source_url")
                prov_ok = (l.get("revision") or 0) < 3 or bool(src and l.get("cache_sha256"))
                if bool(rule.countable(rv)) and l.get("access") == "full_text" and k not in seen_gated and prov_ok:
                    seen_gated.add(k)
                    gated += 1
                nth[("link", k)] += 1
                uses.append({"claim": cid, "reason": rid, "kind": "link", "work_key": k, "n": nth[("link", k)],
                             "verdict": use_verdict(rule, rv, ok)})
            for c in r.get("contrary", []) or []:
                k = rule.norm_key(c.get("work_key")) if isinstance(c, dict) else ""
                if not k:
                    continue
                nth[("contrary", k)] += 1
                uses.append({"claim": cid, "reason": rid, "kind": "contrary", "work_key": k,
                             "n": nth[("contrary", k)], "verdict": "contrary"})
    verdicts = dict(sorted(Counter(u["verdict"] for u in uses).items()))
    recomputed = {"links_total": sum(1 for u in uses if u["kind"] == "link"),
                  "contrary_entries": sum(1 for u in uses if u["kind"] == "contrary"),
                  "counted_links": verdicts.get("counted", 0), "verdicts": verdicts}
    summ = sources.get("summary") or {}
    recorded = {"links_total": summ.get("links_total"), "contrary_entries": summ.get("contrary_entries"),
                "counted_links": summ.get("counted_links"), "verdicts": dict(sorted((summ.get("verdicts") or {}).items()))}
    diffs = []
    for f in ("links_total", "contrary_entries", "counted_links"):
        if recorded[f] != recomputed[f]:
            diffs.append({"field": f, "recorded": recorded[f], "recomputed": recomputed[f]})
    for v in sorted(set(recorded["verdicts"]) | set(verdicts)):
        a, b = recorded["verdicts"].get(v, 0), verdicts.get(v, 0)
        if a != b:
            diffs.append({"field": f"verdicts.{v}", "recorded": a, "recomputed": b})
    md_counted = None
    m = re.search(r"counted links:\s*(\d+)", inp.text("SOURCES.md"))
    if m:
        md_counted = int(m.group(1))
    if md_counted != recomputed["counted_links"]:
        diffs.append({"field": "sources_md.counted_links", "recorded": md_counted,
                      "recomputed": recomputed["counted_links"]})
    ev = None
    if inp.exists("evidence-register.json"):
        ev = (inp.json("evidence-register.json") or {}).get("verifiedLinks")
    current = recorded["counted_links"]
    return {
        "status": "fail" if diffs else "pass",
        "recomputed": recomputed, "recorded": recorded, "sources_md_counted": md_counted, "differences": diffs,
        "reference": {"brief": reference, "current": current,
                      "difference": (current - reference) if isinstance(current, int) else None},
        "per_reason": dict(sorted(per_reason.items())),
        "provenance_gated": {"counted": gated, "evidence_register_verified_links": ev, "match": ev == gated},
        "orphan_reviews": [{"reason": r, "work_key": k} for r, k in sorted(set(rev) - linked, key=lambda x: (str(x[0]), x[1]))],
        "uses": sorted(uses, key=lambda u: (u["claim"], str(u["reason"]), u["kind"], u["work_key"], u["n"])),
    }


# ----------------------------------------------------------------------------------------------- cache hashes
def inside(base, rel):
    if not rel or os.path.isabs(rel) or re.match(r"^[A-Za-z]:", rel):
        return None
    p = os.path.abspath(os.path.join(base, *rel.replace("\\", "/").split("/")))
    b = os.path.abspath(base)
    return p if os.path.commonpath([p, b]) == b and p != b else None


def cache_hashes(sources, pdf_dirs):
    cache_dir = next((d for d in pdf_dirs if os.path.isdir(d)), None)
    counts = Counter()
    records = []
    for w in sorted(sources.get("works") or [], key=lambda w: str(w.get("work_key"))):
        cf = w.get("cache_file") or ""
        if not cf:
            counts["not-cached"] += 1
            continue
        rec_hashes = [h for h in (w.get("cache_sha256_all") or []) if h]
        if not rec_hashes and w.get("cache_status") == "hash-verified" and w.get("cache_sha256"):
            rec_hashes = [w["cache_sha256"]]
        base = {"work_key": w.get("work_key"), "cache_file": cf, "recorded": rec_hashes}
        if cache_dir is None:
            counts["unchecked"] += 1
            continue
        if not rec_hashes:
            counts["name-only"] += 1
            records.append({**base, "status": "name-only"})
            continue
        p = inside(cache_dir, cf)
        if p is None or not os.path.isfile(p):
            counts["file absent"] += 1
            records.append({**base, "status": "file absent"})
            continue
        got = sha256_file(p)
        if got in rec_hashes:
            counts["hash-verified"] += 1
        else:
            counts["hash-mismatch"] += 1
            records.append({**base, "status": "hash-mismatch", "recomputed": got})
    if cache_dir is None:
        status = "absent"
    else:
        status = "fail" if counts["hash-mismatch"] else "pass"
    return {"status": status, "counts": dict(sorted(counts.items())), "records": records}, cache_dir


# ----------------------------------------------------------------------------------------------- keys
DOI_RE = re.compile(r"(?:\bdoi:\s*|https?://(?:dx\.)?doi\.org/)(10\.\d{4,9}/[^\s<>\"'\]\[`,;|]+)", re.I)
ARXIV_RE = re.compile(r"(?:\barXiv:\s*|arxiv\.org/(?:abs|pdf)/)((?:\d{4}\.\d{4,5})|(?:[a-z\-]+(?:\.[A-Z]{2})?/\d{7}))"
                      r"(?:v\d+)?", re.I)
GROUP_RE = re.compile(r"\[([^\[\]]*@[^\[\]]*)\]")
KEY_RE = re.compile(r"(?:^|[\s;,])@([A-Za-z][A-Za-z0-9_:\-]*)")
CITE_RE = re.compile(r"\\cite[tp]?\{([^}]*)\}")


def norm_doi(d):
    d = (d or "").strip().lower()
    d = re.sub(r"^https?://(dx\.)?doi\.org/", "", d)
    d = d[4:] if d.startswith("doi:") else d
    while d and d[-1] in ".,;:)]>*`'\"":
        d = d[:-1]
    return d.strip()


def norm_arxiv(a):
    return re.sub(r"v\d+$", "", (a or "").strip().lower().rstrip("."))


def parse_bib(text):
    entries = []
    for m in re.finditer(r"@(\w+)\{([^,\s]+),(.*?)\n\}", text, re.S):
        fields = dict((k.lower(), v) for k, v in re.findall(r"(\w+)\s*=\s*\{(.*?)\}\s*,?\s*$", m.group(3), re.M))
        entries.append({"key": m.group(2).strip(), **fields})
    return entries


def index_ids(dois, arxivs):
    """Both identifier sets, with 10.48550/arXiv DOIs mapped to arXiv ids and back."""
    for d in list(dois):
        if d.startswith("10.48550/arxiv."):
            arxivs.add(norm_arxiv(d[len("10.48550/arxiv."):]))
    for a in list(arxivs):
        dois.add("10.48550/arxiv." + a)
    return dois, arxivs


def keys_check(inp, sources):
    bib = parse_bib(inp.text("bibliography.bib"))
    bib_keys = {b["key"] for b in bib}
    bib_dois, bib_ax = index_ids({norm_doi(b["doi"]) for b in bib if b.get("doi")},
                                 {norm_arxiv(b["eprint"]) for b in bib if b.get("eprint")})
    reg = defaultdict(list)  # ("doi"|"arxiv", id) -> register records
    for w in sources.get("works") or []:
        wk = str(w.get("work_key") or "").strip().lower()
        ids = set()
        if w.get("doi"):
            ids.add(("doi", norm_doi(w["doi"])))
        if w.get("arxiv"):
            ids.add(("arxiv", norm_arxiv(w["arxiv"])))
        if wk.startswith("doi:"):
            ids.add(("doi", norm_doi(wk[4:])))
        if wk.startswith("arxiv:"):
            ids.add(("arxiv", norm_arxiv(wk[6:])))
        for kind, i in list(ids):
            if kind == "doi" and i.startswith("10.48550/arxiv."):
                ids.add(("arxiv", norm_arxiv(i[len("10.48550/arxiv."):])))
            if kind == "arxiv":
                ids.add(("doi", "10.48550/arxiv." + i))
        for x in ids:
            reg[x].append(w)

    found = defaultdict(set)  # (kind, id) -> lines
    for n, line in enumerate(inp.text("manuscript.md").splitlines(), 1):
        for m in DOI_RE.finditer(line):
            d = norm_doi(m.group(1))
            if d:
                found[("doi", d)].add(n)
        for m in ARXIV_RE.finditer(line):
            found[("arxiv", norm_arxiv(m.group(1)))].add(n)
        for g in GROUP_RE.finditer(line):
            for k in KEY_RE.findall(g.group(1)):
                found[("key", k)].add(n)
        for g in CITE_RE.finditer(line):
            for k in g.group(1).split(","):
                if k.strip():
                    found[("key", k.strip())].add(n)

    out = []
    for (kind, i), lines in sorted(found.items()):
        item = {"kind": kind, "id": i, "lines": sorted(lines)}
        if kind == "key":
            item["status"] = "ok" if i in bib_keys else "missing"
        else:
            in_bib = i in (bib_dois if kind == "doi" else bib_ax)
            recs = reg.get((kind, i), [])
            if in_bib and recs:
                item["status"] = "ok"
            elif in_bib:
                item["status"] = "register-gap"
            elif recs:
                comp = sorted({str(r["compared_system"]) for r in recs if r.get("compared_system")})
                other = sorted({u.get("verdict") for r in recs for u in (r.get("used_in") or [])
                                if u.get("verdict") in ("contrary", "partial")})
                if comp:
                    item.update(status="exempt", reason="compared system " + ", ".join(comp))
                elif other:
                    item.update(status="exempt", reason=" and ".join(other) + " use in the register")
                else:
                    item["status"] = "bib-gap"
            else:
                item["status"] = "missing"
        out.append(item)
    counts = dict(sorted(Counter(i["status"] for i in out).items()))
    status = "fail" if any(i["status"] in FAILING_ID_STATUS for i in out) else "pass"
    return {"status": status, "counts": counts, "identifiers": out}


# ----------------------------------------------------------------------------------------------- report
def golden_view(report):
    """The report without run-specific parts (paths, input hashes): what report-golden.json pins."""
    return {k: v for k, v in report.items() if k not in ("inputs", "run")}


def write_md(rep, path):
    r = rep["result"]
    c = r["checks"]
    rc, ch, ks = c["recount"], c["cache_hashes"], c["keys"]
    L = ["# Citation integrity check (MG-663, R6-086)", "",
         "Generated by `python -I scripts/r6/paper/citation_integrity.py`: offline and read-only; the paper's counting "
         "rule is loaded from `docs/lab/paper/tools/integrate.py`. Disagreements below are for the research lead; the "
         "check edits nothing.", "",
         f"- Outcome: **{r['outcome']}** (recount {rc['status']}, cache hashes {ch['status']}, keys {ks['status']})",
         f"- Paper: `{rep['run']['paper_dir']}`; cache: `{rep['run']['pdf_dir'] or 'none'}`; rule sha256 "
         f"`{rep['run']['rule_sha256'][:16]}...`", "",
         "## Recount", "",
         f"- Counted links recomputed {rc['recomputed']['counted_links']}, recorded in sources.json "
         f"{rc['recorded']['counted_links']}, SOURCES.md {rc['sources_md_counted']}; links {rc['recomputed']['links_total']}, "
         f"contrary entries {rc['recomputed']['contrary_entries']}",
         f"- Reference value of the brief: {rc['reference']['brief']}; current recorded value {rc['reference']['current']}"
         f" (difference {rc['reference']['difference']:+d})" if isinstance(rc["reference"]["difference"], int) else
         f"- Reference value of the brief: {rc['reference']['brief']}; current recorded value missing",
         "- Verdicts recomputed: " + ", ".join(f"{k} {v}" for k, v in rc["recomputed"]["verdicts"].items()),
         f"- Provenance-gated count (integrate.py rule incl. recorded source for revision >= 3): "
         f"{rc['provenance_gated']['counted']}; evidence-register verifiedLinks "
         f"{rc['provenance_gated']['evidence_register_verified_links']} (information only)", ""]
    if rc["differences"]:
        L.append("Differences:")
        L += [f"- {d['field']}: recorded {d['recorded']}, recomputed {d['recomputed']}" for d in rc["differences"]]
    else:
        L.append("No differences.")
    if rc["orphan_reviews"]:
        L += ["", f"Review entries naming no worker link ({len(rc['orphan_reviews'])}):"]
        L += [f"- {o['reason']} {o['work_key']}" for o in rc["orphan_reviews"]]
    L += ["", "## Cache hashes", ""]
    if ch["status"] == "absent":
        L.append("cache absent: no cache directory found (not a failure); records were not hashed.")
    else:
        L.append("- Counts: " + ", ".join(f"{k} {v}" for k, v in ch["counts"].items()))
        for x in ch["records"]:
            extra = f" recorded {', '.join(h[:16] + '...' for h in x['recorded'])}" if x["recorded"] else ""
            extra += f" recomputed {x['recomputed'][:16]}..." if x.get("recomputed") else ""
            L.append(f"- {x['status']}: {x['work_key']} `{x['cache_file']}`{extra}")
    L += ["", "## Manuscript identifiers", "",
          "- Counts: " + (", ".join(f"{k} {v}" for k, v in ks["counts"].items()) or "none"), ""]
    bad = [i for i in ks["identifiers"] if i["status"] != "ok"]
    if bad:
        L.append("| Status | Kind | Identifier | Manuscript lines | Note |")
        L.append("|---|---|---|---|---|")
        for i in bad:
            L.append(f"| {i['status']} | {i['kind']} | {i['id']} | {', '.join(map(str, i['lines']))} "
                     f"| {i.get('reason', '')} |")
    else:
        L.append("All identifiers resolve.")
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(L) + "\n")


def run(a):
    paper = os.path.abspath(a.paper_dir)
    out = os.path.abspath(a.out_dir)
    if os.path.commonpath([out, paper]) == paper:
        raise CheckError(EXIT_USAGE, "--out-dir must not be inside the paper directory (it is read-only)")
    if not os.path.isdir(paper):
        raise CheckError(EXIT_IO, f"paper directory not found: {display(paper)}")
    rule = load_rule(os.path.abspath(a.rule_file))
    inp = Inputs(paper)
    for rel in ("sources.json", "SOURCES.md", "bibliography.bib", "manuscript.md"):
        if not inp.exists(rel):
            raise CheckError(EXIT_IO, f"missing input {display(inp.path(rel))}")
    sources = inp.json("sources.json")
    if not isinstance(sources, dict):
        raise CheckError(EXIT_PARSE, "sources.json is not a JSON object")
    pdf_dirs = [os.path.abspath(d) for d in (a.pdf_dir or DEFAULT_PDF_DIRS)]
    rc = recount(inp, rule, sources, a.reference_counted)
    ch, cache_dir = cache_hashes(sources, pdf_dirs)
    ks = keys_check(inp, sources)
    outcome = "fail" if "fail" in (rc["status"], ch["status"], ks["status"]) else "pass"
    rep = {"schema": SCHEMA, "ok": True,
           "result": {"outcome": outcome, "checks": {"recount": rc, "cache_hashes": ch, "keys": ks}},
           "inputs": [{"path": k, "sha256": v} for k, v in sorted(inp.read.items())],
           "run": {"paper_dir": display(paper), "pdf_dir": display(cache_dir) if cache_dir else None,
                   "pdf_dirs_searched": [display(d) for d in pdf_dirs], "rule_file": display(a.rule_file),
                   "rule_sha256": sha256_file(a.rule_file), "reference_counted": a.reference_counted}}
    try:
        os.makedirs(out, exist_ok=True)
        with open(os.path.join(out, "citation-integrity.json"), "w", encoding="utf-8", newline="\n") as f:
            json.dump(rep, f, indent=1, sort_keys=True, ensure_ascii=False)
            f.write("\n")
        write_md(rep, os.path.join(out, "citation-integrity.md"))
    except OSError as e:
        raise CheckError(EXIT_IO, f"cannot write the report to {display(out)}: {e.strerror or e}")
    if a.json:
        print(json.dumps(rep, indent=1, sort_keys=True, ensure_ascii=False))
    print(f"citation-integrity: {outcome} recount {rc['status']} cache_hashes {ch['status']} keys {ks['status']}")
    return rep


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--paper-dir", default=DEFAULT_PAPER)
    ap.add_argument("--pdf-dir", action="append", help="cache directory; repeatable, first existing is used")
    ap.add_argument("--rule-file", default=DEFAULT_RULE, help="file defining countable() (the paper's integrate.py)")
    ap.add_argument("--out-dir", default=DEFAULT_OUT)
    ap.add_argument("--reference-counted", type=int, default=366, help="the brief's counted-link value (informational)")
    ap.add_argument("--json", action="store_true", help="also print the JSON report on stdout")
    a = ap.parse_args(argv)  # usage errors exit 2
    try:
        run(a)
        return EXIT_OK
    except CheckError as e:
        print(f"citation-integrity: error: {e}", file=sys.stderr)
        return e.code
    except Exception:  # noqa: BLE001 - a bug, never a verdict
        traceback.print_exc()
        return EXIT_INTERNAL


if __name__ == "__main__":
    sys.exit(main())
