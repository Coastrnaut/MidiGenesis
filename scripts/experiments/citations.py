"""Citation integrity check of the paper (MG-663, R6-086): offline and read-only.

  recount       counted links per reason from evidence/literature/C##.json and evidence/literature/review-*.json with the paper's own counting rule
                (`countable` of docs/lab/paper/tools/integrate.py, loaded by path), against the sources.json summary
                and the SOURCES.md summary line
  cache_hashes  sha256 of every cached copy the register records; no cache directory gives `cache absent`, not a failure
  keys          every DOI, arXiv id and [@key] citation in manuscript.md resolves to bibliography.bib and sources.json

  python -I scripts/experiments/citations.py [--paper-dir DIR] [--pdf-dir DIR]... [--rule-file FILE] [--out-dir DIR]
                                             [--reference-counted N] [--json]
The run block names the source commit (HEAD of the tree the inputs were read from, C41); `evidence.py release pins`
verifies the pinned input sha256 values against a candidate tree.
Exit 0 the check ran (verdict in result.outcome), 1 internal error, 2 usage, 3 io, 4 parse. Nothing is written under
the paper directory and no network module is imported.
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
REPO = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
DEFAULT_PAPER = os.path.join(REPO, "docs", "lab", "paper")
DEFAULT_PDF_DIRS = [os.path.join(REPO, "docs", "lab", "pdf"), os.path.join(REPO, "docs", "pdf")]
DEFAULT_RULE = os.path.join(DEFAULT_PAPER, "tools", "integrate.py")
DEFAULT_OUT = os.path.join(REPO, "out", "r6", "paper", "citation-integrity")
CLAIMS = [f"C{i:02d}" for i in range(1, 21)]
FAILING_ID_STATUS = ("bib-gap", "register-gap", "missing")
EXIT_OK, EXIT_INTERNAL, EXIT_USAGE, EXIT_IO, EXIT_PARSE = 0, 1, 2, 3, 4
ARXIV_DOI = "10.48550/arxiv."


class CheckError(Exception):
    def __init__(self, code, message):
        super().__init__(message)
        self.code = code


def display(path):
    """A path relative to the repository when inside it, with forward slashes."""
    p = os.path.abspath(path)
    try:
        rel = os.path.relpath(p, REPO)
    except ValueError:  # other drive
        return p.replace(os.sep, "/")
    return p.replace(os.sep, "/") if rel.startswith("..") else rel.replace(os.sep, "/")


def sha256_file(path):
    with open(path, "rb") as f:
        return hashlib.sha256(f.read()).hexdigest()


def source_commit(path):
    """`git rev-parse HEAD` of the work tree holding path, read from .git (no subprocess); None outside a repository."""
    d = os.path.abspath(path)
    while not os.path.exists(os.path.join(d, ".git")):
        if os.path.dirname(d) == d:
            return None
        d = os.path.dirname(d)

    def read(*parts):
        with open(os.path.join(*parts), encoding="utf-8") as f:
            return f.read().strip()
    try:
        git = os.path.join(d, ".git")
        if os.path.isfile(git):  # a linked worktree: "gitdir: <dir>"
            git = os.path.join(d, read(git).split("gitdir:", 1)[1].strip())
        common = os.path.join(git, read(git, "commondir")) if os.path.isfile(os.path.join(git, "commondir")) else git
        head = read(git, "HEAD")
        if not head.startswith("ref:"):
            return head
        ref = head[4:].strip()
        for base in (git, common):
            if os.path.isfile(os.path.join(base, *ref.split("/"))):
                return read(base, *ref.split("/"))
        return next((ln.split()[0] for ln in read(common, "packed-refs").splitlines() if ln.endswith(" " + ref)), None)
    except (OSError, IndexError):
        return None


class Inputs:
    """Read-only access to the paper directory; remembers the sha256 of every file read."""

    def __init__(self, paper):
        self.paper, self.read = paper, {}

    def path(self, rel):
        return os.path.join(self.paper, *rel.split("/"))

    def exists(self, rel):
        return os.path.isfile(self.path(rel))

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
        try:
            return json.loads(self.text(rel))
        except ValueError as e:
            raise CheckError(EXIT_PARSE, f"malformed JSON in {display(self.path(rel))}: {e}")


def load_rule(rule_file):
    """The paper's counting rule (integrate.py), loaded by path; its main() is guarded, so nothing runs."""
    if not os.path.isfile(rule_file):
        raise CheckError(EXIT_IO, f"rule file not found: {display(rule_file)}")
    saved, sys.dont_write_bytecode = sys.dont_write_bytecode, True  # no __pycache__ inside docs/lab/paper/tools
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


# ---------------------------------------------------------------------------------------------------------- recount
def load_reviews(inp, rule):
    """(reason, work key) -> review; later review rounds override earlier ones."""
    files = sorted((os.path.relpath(p, inp.paper).replace(os.sep, "/")
                    for p in glob.glob(os.path.join(inp.paper, "evidence", "literature", "review-*.json"))), key=rule.review_order)
    rev = {}
    for rel in files:
        d = inp.json(rel)
        for link in (d.get("links") or []) if isinstance(d, dict) else []:
            if isinstance(link, dict):
                rev[(link.get("reason"), rule.norm_key(link.get("work_key")))] = link
    return rev


def use_verdict(review, counted):
    """Same classification as the paper's tools/build_sources.py."""
    verdict = str((review or {}).get("verdict") or "").lower()
    if counted:
        return "counted"
    if not review:
        return "unreviewed"
    return {"reject": "rejected", "partial": "partial", "weak": "partial",
            "supports": "not_counted"}.get(verdict, verdict or "unreviewed")


def recount(inp, rule, sources, reference):
    rev = load_reviews(inp, rule)
    uses, per_reason, linked, gated = [], {}, set(), 0
    for cid in CLAIMS:
        if not inp.exists(f"evidence/literature/{cid}.json"):
            continue
        d = inp.json(f"evidence/literature/{cid}.json")
        for r in d.get("reasons", []) if isinstance(d, dict) else []:
            rid = r.get("id")
            seen, seen_gated, nth = set(), set(), Counter()
            per_reason.setdefault(rid, 0)
            for link in r.get("links", []) or []:
                k = rule.norm_key(link.get("work_key"))
                linked.add((rid, k))
                review = rev.get((rid, k))
                countable = bool(rule.countable(review)) and link.get("access") == "full_text"
                ok = countable and k not in seen
                if ok:
                    seen.add(k)
                    per_reason[rid] += 1
                src = link.get("source_url") or link.get("cache_source_url")
                provenance_ok = (link.get("revision") or 0) < 3 or bool(src and link.get("cache_sha256"))
                if countable and k not in seen_gated and provenance_ok:
                    seen_gated.add(k)
                    gated += 1
                nth[("link", k)] += 1
                uses.append({"claim": cid, "reason": rid, "kind": "link", "work_key": k, "n": nth[("link", k)],
                             "verdict": use_verdict(review, ok)})
            for c in r.get("contrary", []) or []:
                k = rule.norm_key(c.get("work_key")) if isinstance(c, dict) else ""
                if k:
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
    diffs = [{"field": f, "recorded": recorded[f], "recomputed": recomputed[f]}
             for f in ("links_total", "contrary_entries", "counted_links") if recorded[f] != recomputed[f]]
    for v in sorted(set(recorded["verdicts"]) | set(verdicts)):
        a, b = recorded["verdicts"].get(v, 0), verdicts.get(v, 0)
        if a != b:
            diffs.append({"field": f"verdicts.{v}", "recorded": a, "recomputed": b})
    m = re.search(r"counted links:\s*(\d+)", inp.text("SOURCES.md"))
    md_counted = int(m.group(1)) if m else None
    if md_counted != recomputed["counted_links"]:
        diffs.append({"field": "sources_md.counted_links", "recorded": md_counted,
                      "recomputed": recomputed["counted_links"]})
    ev = (inp.json("evidence-register.json") or {}).get("verifiedLinks") if inp.exists("evidence-register.json") else None
    current = recorded["counted_links"]
    return {
        "status": "fail" if diffs else "pass",
        "recomputed": recomputed, "recorded": recorded, "sources_md_counted": md_counted, "differences": diffs,
        "reference": {"brief": reference, "current": current,
                      "difference": (current - reference) if isinstance(current, int) else None},
        "per_reason": dict(sorted(per_reason.items())),
        "provenance_gated": {"counted": gated, "evidence_register_verified_links": ev, "match": ev == gated},
        "orphan_reviews": [{"reason": r, "work_key": k}
                           for r, k in sorted(set(rev) - linked, key=lambda x: (str(x[0]), x[1]))],
        "uses": sorted(uses, key=lambda u: (u["claim"], str(u["reason"]), u["kind"], u["work_key"], u["n"])),
    }


# ---------------------------------------------------------------------------------------------------------- cache
def inside(base, rel):
    """base/rel when rel is a relative path that stays inside base, else None."""
    if not rel or os.path.isabs(rel) or re.match(r"^[A-Za-z]:", rel):
        return None
    p = os.path.abspath(os.path.join(base, *rel.replace("\\", "/").split("/")))
    b = os.path.abspath(base)
    return p if os.path.commonpath([p, b]) == b and p != b else None


def cache_hashes(sources, pdf_dirs):
    cache_dir = next((d for d in pdf_dirs if os.path.isdir(d)), None)
    counts, records = Counter(), []
    for w in sorted(sources.get("works") or [], key=lambda w: str(w.get("work_key"))):
        cf = w.get("cache_file") or ""
        if not cf:
            counts["not-cached"] += 1
            continue
        hashes = [h for h in (w.get("cache_sha256_all") or []) if h]
        if not hashes and w.get("cache_status") == "hash-verified" and w.get("cache_sha256"):
            hashes = [w["cache_sha256"]]
        rec = {"work_key": w.get("work_key"), "cache_file": cf, "recorded": hashes}
        p = inside(cache_dir, cf) if cache_dir else None
        if cache_dir is None:
            status = "unchecked"
        elif not hashes:
            status = "name-only"
        elif p is None or not os.path.isfile(p):
            status = "file absent"
        else:
            got = sha256_file(p)
            status = "hash-verified" if got in hashes else "hash-mismatch"
            rec["recomputed"] = got
        counts[status] += 1
        if status in ("name-only", "file absent", "hash-mismatch"):
            records.append({**rec, "status": status})
    status = "absent" if cache_dir is None else ("fail" if counts["hash-mismatch"] else "pass")
    return {"status": status, "counts": dict(sorted(counts.items())), "records": records}, cache_dir


# ---------------------------------------------------------------------------------------------------------- keys
DOI_RE = re.compile(r"(?:\bdoi:\s*|https?://(?:dx\.)?doi\.org/)(10\.\d{4,9}/[^\s<>\"'\]\[`,;|]+)", re.I)
ARXIV_RE = re.compile(r"(?:\barXiv:\s*|arxiv\.org/(?:abs|pdf)/)((?:\d{4}\.\d{4,5})|(?:[a-z\-]+(?:\.[A-Z]{2})?/\d{7}))"
                      r"(?:v\d+)?", re.I)
GROUP_RE = re.compile(r"\[([^\[\]]*@[^\[\]]*)\]")
KEY_RE = re.compile(r"(?:^|[\s;,])@([A-Za-z][A-Za-z0-9_:\-]*)")
CITE_RE = re.compile(r"\\cite[tp]?\{([^}]*)\}")


def norm_doi(d):
    d = re.sub(r"^https?://(dx\.)?doi\.org/", "", (d or "").strip().lower())
    d = d[4:] if d.startswith("doi:") else d
    return d.rstrip(".,;:)]>*`'\"").strip()


def norm_arxiv(a):
    return re.sub(r"v\d+$", "", (a or "").strip().lower().rstrip("."))


def parse_bib(text):
    entries = []
    for m in re.finditer(r"@(\w+)\{([^,\s]+),(.*?)\n\}", text, re.S):
        fields = dict((k.lower(), v) for k, v in re.findall(r"(\w+)\s*=\s*\{(.*?)\}\s*,?\s*$", m.group(3), re.M))
        entries.append({"key": m.group(2).strip(), **fields})
    return entries


def with_arxiv_dois(ids):
    """Add the arXiv id of every 10.48550/arXiv DOI and the DOI of every arXiv id."""
    for kind, i in list(ids):
        if kind == "doi" and i.startswith(ARXIV_DOI):
            ids.add(("arxiv", norm_arxiv(i[len(ARXIV_DOI):])))
    for kind, i in list(ids):
        if kind == "arxiv":
            ids.add(("doi", ARXIV_DOI + i))
    return ids


def keys_check(inp, sources):
    bib = parse_bib(inp.text("bibliography.bib"))
    bib_keys = {b["key"] for b in bib}
    bib_ids = with_arxiv_dois({("doi", norm_doi(b["doi"])) for b in bib if b.get("doi")} |
                              {("arxiv", norm_arxiv(b["eprint"])) for b in bib if b.get("eprint")})
    register = defaultdict(list)  # (kind, id) -> works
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
        for kind, i in list(ids):  # one pass: an arXiv id derived from a DOI adds no further DOI
            if kind == "doi" and i.startswith(ARXIV_DOI):
                ids.add(("arxiv", norm_arxiv(i[len(ARXIV_DOI):])))
            if kind == "arxiv":
                ids.add(("doi", ARXIV_DOI + i))
        for x in ids:
            register[x].append(w)
    found = defaultdict(set)  # (kind, id) -> manuscript lines
    for n, line in enumerate(inp.text("manuscript.md").splitlines(), 1):
        for m in DOI_RE.finditer(line):
            if norm_doi(m.group(1)):
                found[("doi", norm_doi(m.group(1)))].add(n)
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
        works = register.get((kind, i), []) if kind != "key" else []
        if kind == "key":
            item["status"] = "ok" if i in bib_keys else "missing"
        elif (kind, i) in bib_ids:
            item["status"] = "ok" if works else "register-gap"
        elif works:
            compared = sorted({str(w["compared_system"]) for w in works if w.get("compared_system")})
            other = sorted({u.get("verdict") for w in works for u in (w.get("used_in") or [])
                            if u.get("verdict") in ("contrary", "partial")})
            if compared:
                item.update(status="exempt", reason="compared system " + ", ".join(compared))
            elif other:
                item.update(status="exempt", reason=" and ".join(other) + " use in the register")
            else:
                item["status"] = "bib-gap"
        else:
            item["status"] = "missing"
        out.append(item)
    return {"status": "fail" if any(i["status"] in FAILING_ID_STATUS for i in out) else "pass",
            "counts": dict(sorted(Counter(i["status"] for i in out).items())), "identifiers": out}


# ---------------------------------------------------------------------------------------------------------- report
def golden_view(report):
    """The report without its run-specific parts (paths, input hashes): what report-golden.json pins."""
    return {k: v for k, v in report.items() if k not in ("inputs", "run")}


def write_md(rep, path):
    r, run = rep["result"], rep["run"]
    rc, ch, ks = r["checks"]["recount"], r["checks"]["cache_hashes"], r["checks"]["keys"]
    ref = rc["reference"]
    L = ["# Citation integrity check (MG-663, R6-086)", "",
         "Generated by `python -I scripts/experiments/citations.py`: offline and read-only; the paper's counting "
         "rule is loaded from `docs/lab/paper/tools/integrate.py`. Disagreements below are for the research lead; the "
         "check edits nothing.", "",
         f"- Outcome: **{r['outcome']}** (recount {rc['status']}, cache hashes {ch['status']}, keys {ks['status']})",
         f"- Paper: `{run['paper_dir']}`; cache: `{run['pdf_dir'] or 'none'}`; rule sha256 "
         f"`{run['rule_sha256'][:16]}...`; source commit `{run['source_commit'] or 'none'}`", "",
         "## Recount", "",
         f"- Counted links recomputed {rc['recomputed']['counted_links']}, recorded in sources.json "
         f"{rc['recorded']['counted_links']}, SOURCES.md {rc['sources_md_counted']}; links "
         f"{rc['recomputed']['links_total']}, contrary entries {rc['recomputed']['contrary_entries']}",
         f"- Reference value of the brief: {ref['brief']}; current recorded value {ref['current']} (difference "
         f"{ref['difference']:+d})" if isinstance(ref["difference"], int) else
         f"- Reference value of the brief: {ref['brief']}; current recorded value missing",
         "- Verdicts recomputed: " + ", ".join(f"{k} {v}" for k, v in rc["recomputed"]["verdicts"].items()),
         f"- Provenance-gated count (integrate.py rule incl. recorded source for revision >= 3): "
         f"{rc['provenance_gated']['counted']}; evidence-register verifiedLinks "
         f"{rc['provenance_gated']['evidence_register_verified_links']} (information only)", ""]
    if rc["differences"]:
        L += ["Differences:"] + [f"- {d['field']}: recorded {d['recorded']}, recomputed {d['recomputed']}"
                                 for d in rc["differences"]]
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
        L += ["| Status | Kind | Identifier | Manuscript lines | Note |", "|---|---|---|---|---|"]
        L += [f"| {i['status']} | {i['kind']} | {i['id']} | {', '.join(map(str, i['lines']))} | {i.get('reason', '')} |"
              for i in bad]
    else:
        L.append("All identifiers resolve.")
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(L) + "\n")


def run(a):
    paper, out = os.path.abspath(a.paper_dir), os.path.abspath(a.out_dir)
    # On another drive (CI: temp on C:, checkout on D:) commonpath raises; such a path is never inside the paper.
    if os.path.splitdrive(out)[0].lower() == os.path.splitdrive(paper)[0].lower() and \
            os.path.commonpath([out, paper]) == paper:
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
           "run": {"paper_dir": display(paper), "source_commit": source_commit(paper), "pdf_dir": display(cache_dir) if cache_dir else None,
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
