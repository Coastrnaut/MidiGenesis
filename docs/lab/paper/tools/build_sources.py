"""Build the paper's source register: one record per distinct work cited in evidence/literature/C##.json (links and contrary entries),
merged with the independent review verdicts (same counting rule as tools/integrate.py), the 16 compared systems of
novelty-matrix.md and bibliography.bib.

Writes (under docs/lab/paper/): sources.json, sources.csv, SOURCES.md.
Licences: one statement for each copy, never merged. OpenAlex labels come from the resolution cache, all others from
docs/lab/research-review-audit/doc3-licences.tsv; each keeps its origin and the day it was read, and none is checked by us.

PDF URL resolution, in order of preference (pdf_url_method):
  cache-match  round-2 source_url recorded with a cache_path, and the cached file's sha256 equals the recorded hash;
               or an arXiv vN URL whose bytes were fetched once and hashed equal to the cached file (--check-arxiv)
  arxiv        https://arxiv.org/pdf/<id>[vN] (vN pinned when known from the cache file name, the matrix, the
               worker's version note, or the latest vN named by arxiv.org's PDF response;
               the arXiv id itself is resolved through OpenAlex (doi 10.48550/arXiv.<id>); no arXiv query API)
  acl          ACL Anthology landing -> <landing>.pdf
  manual       a recorded direct-PDF URL (landing url or round-2 source_url that serves a PDF)
  openalex-oa  OpenAlex best_oa_location.pdf_url for the DOI
  none         nothing resolvable (reason recorded)

Network: only for identifiers not yet in the resolution cache kept inside sources.json (OpenAlex works by DOI or id,
optional arXiv version checks against https://arxiv.org/pdf/<id>), so reruns are offline. --offline forbids any request,
--refresh re-queries. An OpenAlex key is optional: read from the file named by --openalex-key-file or the
OPENALEX_KEY_FILE environment variable and sent only as an Authorization bearer header; it is never printed, logged or written.

usage: python -I tools/build_sources.py [--offline] [--refresh] [--check-arxiv] [--pdf-dir DIR] [--cache-dir DIR]
       python -I tools/build_sources.py --check-duplicates [--jsonl FILE]   (RP-276: one work under two keys, read-only, exit 1 on any)
       python -I tools/build_sources.py --check-release [--pdf-dir DIR]     (RP-462: counts, cached copies and citations agree, read-only)
       python -I tools/build_sources.py --check-locators C06 [--pdf-dir DIR] (RP-395: is a finding on the pages its record names? read-only)
Cached copies are looked up in docs/lab/pdf first (a junction to the private MG-doc clone's flat pdf folder, see docs/lab/README.md;
filled by tools/downloads.py; a missing folder stops the run), then in the
research-paper worktree's out/paper-cache; cache_file is relative to cache_root.
(run from anywhere; paths are resolved relative to this file)
"""
import argparse
import csv
import glob
import hashlib
import io
import json
import os
import string
import subprocess
import sys
import time
import urllib.error
import urllib.parse
import urllib.request
import xml.etree.ElementTree as ET
from collections import Counter, defaultdict

HERE = os.path.dirname(os.path.abspath(__file__))
PAPER = os.path.dirname(HERE)
REPO = os.path.abspath(os.path.join(PAPER, "..", "..", ".."))
DEFAULT_PDF_DIR = os.path.join(REPO, "docs", "lab", "pdf")
DEFAULT_CACHE = os.path.join(REPO, ".claude", "worktrees", "research-paper", "out", "paper-cache")
UA = "MidiGenesis-research-sources/1.0"
CLAIMS = [f"C{i:02d}" for i in range(1, 21)]
# Cached copies of compared systems that were read without a recorded sha256 and whose file name does not carry an
# arXiv id (identified from novelty-matrix.md, section 1). Matched by name only (cache_status name-only).
MANUAL_CACHE_NAMES = {
    "doi:10.31224/7995": ["engrxiv-7995.pdf"],                                  # StruSpec, engrXiv preprint
    "doi:10.5281/zenodo.8329764": ["zenodo-8329765-okuda-aimc2023.pdf"],        # Okuda and Jo, AIMC 2023 (record 8329765)
}

sys.path.insert(0, HERE)
import integrate  # noqa: E402  (reuse load_reviews / countable / norm_key)
import downloads  # noqa: E402  (pdf_root: the MG-doc cache folder check)

DOI_URLS = ("https://doi.org/", "http://doi.org/", "https://dx.doi.org/", "http://dx.doi.org/")
ARXIV_PREFIXES = ("arxiv:", "https://arxiv.org/abs/", "http://arxiv.org/abs/", "https://arxiv.org/pdf/",
                  "http://arxiv.org/pdf/")
ACL_SITE = "https://aclanthology.org/"
SMALL_LETTERS = set(string.ascii_lowercase)
TITLE_CHARACTERS = SMALL_LETTERS | set(string.digits)
ODD_LETTERS = str.maketrans({"\u0131": "i", "\u0130": "i", "\u017f": "s"})  # dotless i, dotted capital I, long s

# words in a venue name that tell what kind of venue it is; venue_type() tries the lists in this order
PREPRINT_WORDS = ("arxiv", "preprint", "engrxiv")
PUBLISHED_WORDS = ("proc", "conference", "journal", "transactions", "findings", "iclr", "neurips", "icml", "ismir", "acl",
                   "emnlp", "chi", "aaai")
BOOK_WORDS = ("isbn", "press", "chapter", "lecture notes")
CONFERENCE_WORDS = ("proc", "conference", "symposium", "workshop", "ismir", "iclr", "neurips", "icml", "acl", "emnlp",
                    "naacl", "aaai", "osdi", "usenix", "sigmod", "vldb", "popl", "mm '", "acm mm", "icassp", "eccv",
                    "recsys", "fat*", "facct", "aies", "uist", "cscw", "aimc", "nime")
JOURNAL_WORDS = ("journal", "transactions", "letters", "magazine", "review", "quarterly", "frontiers", "plos", "nature",
                 "science", "computing", "softwarex", "perception", "analysis", "bmj", "gigascience", "harvard data",
                 "tacl", "tismir", "jair", "computer music", "music theory", "data science", "ieee access",
                 "neural computing", "proceedings of the ieee")


# ----------------------------------------------------------------------------------------------- reading plain text
def without_prefix(text, prefixes):
    """The text without the first of the prefixes it starts with; at most one prefix is removed."""
    for prefix in prefixes:
        if text.startswith(prefix):
            return text[len(prefix):]
    return text


def contains_any(text, words):
    """True when at least one of the words is somewhere in the text."""
    return any(word in text for word in words)


def is_word_character(character):
    """True for a letter, digit or underscore; False for anything else and for no character at all."""
    return character.isalnum() or character == "_"


def places(text, part):
    """Every position in the text where the part starts."""
    return [i for i in range(len(text)) if text.startswith(part, i)]


def words_after(text, mark):
    """For each word (text between spaces) that contains the mark: what follows the mark, if anything does."""
    rests = [word.partition(mark)[2] for word in text.split()]
    return [rest for rest in rests if rest]


def leading_digits(text):
    """The digits the text starts with, or an empty text."""
    count = 0
    while count < len(text) and text[count].isdecimal():
        count += 1
    return text[:count]


def leading_arxiv_id(text):
    """The arXiv number the text starts with, such as 2401.01234 (4 digits, a dot, 4 or 5 digits), or an empty text."""
    after_dot = leading_digits(text[5:10])
    return text[:5] + after_dot if text[:4].isdecimal() and text[4:5] == "." and len(after_dot) >= 4 else ""


def leading_version(text):
    """The version the text starts with, such as v2, or an empty text."""
    number = leading_digits(text[1:]) if text.startswith("v") else ""
    return "v" + number if number else ""


def split_version(text):
    """2401.01234v2 -> ("2401.01234", "v2"); the version is empty when the text does not end in one."""
    paper, v, number = text.rpartition("v")
    return (paper, v + number) if v and number.isdecimal() else (text, "")


def plain_lower(text):
    """Lower case, with three rare forms of i and s read as i and s."""
    return text.translate(ODD_LETTERS).lower()


def version_number_after(text, names):
    """The digits after the first place where one of the names is followed by v and digits, or an empty text."""
    for i in range(len(text)):
        for name in names:
            version = leading_version(text[i + len(name):]) if text.startswith(name, i) else ""
            if version:
                return version[1:]
    return ""


def version_in_notes(notes, arxiv_id):
    """The first arXiv version that a version note gives for this paper, such as 2 for "arXiv v2 preprint", or None."""
    for note in notes:
        number = version_number_after(plain_lower(note), [plain_lower(arxiv_id), "arxiv "])
        if number:
            return int(number)
    return None


def is_arxiv_file_name(name):
    """True for names such as arxiv-2401.01234v2.pdf, ax-2401.01234.pdf or cs_0112017.pdf (an older arXiv id)."""
    name = plain_lower(name).removesuffix("\n")
    if not name.endswith(".pdf"):
        return False
    paper, _ = split_version(name[:-4])
    number = without_prefix(paper, ("arxiv-", "ax-"))
    if number and number == leading_arxiv_id(number):
        return True
    field, _, old_number = paper.partition("_")  # older ids: letters and hyphens, then 7 digits
    return field != "" and set(field) <= SMALL_LETTERS | {"-"} and len(old_number) == 7 and old_number.isdecimal()


def acl_paper(url):
    """The paper id of an ACL Anthology page address (https://aclanthology.org/P19-1001/), or an empty text."""
    if not url.startswith(ACL_SITE):
        return ""
    paper = url[len(ACL_SITE):]
    if len(paper) > 1:
        paper = paper.removesuffix("\n")  # one line break at the end is ignored
    paper = paper.removesuffix("/")
    return "" if "/" in paper else paper


def version_in_header(header):
    """The version number in a download header such as filename="2401.01234v2.pdf", or an empty text."""
    for i in places(header, "filename="):
        name = header[i + len("filename="):].removeprefix('"').split('"')[0]
        for piece in reversed(name.split("v")[1:]):  # the last version in the name counts
            number = leading_digits(piece)
            if number and piece[len(number):].startswith(".pdf"):
                return number
    return ""


# ----------------------------------------------------------------------------------------------- helpers
def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def first_url(s):
    """The first https address in the text, without a closing bracket or punctuation mark, or an empty text."""
    rests = words_after(s or "", "https://")
    return ("https://" + rests[0]).rstrip(").,;") if rests else ""


def norm_doi(d):
    """A DOI in lower case, without its web address or "doi:" in front."""
    return without_prefix((d or "").strip().lower(), DOI_URLS).removeprefix("doi:")


def looks_pdf_url(u):
    lu = (u or "").lower()
    return lu.startswith("https://") and (lu.endswith(".pdf") or lu.endswith("/download") or lu.endswith("/content")
                                         or "/article/download/" in lu or "/bitstreams/" in lu)


class Net:
    def __init__(self, offline, key_file=None):
        self.offline = offline
        self.key_file = key_file
        self.last = defaultdict(float)
        self.requests = 0
        self._key = None

    def key(self):
        if self._key is None:
            try:
                self._key = "".join(open(self.key_file, encoding="utf-8").read().split()) if self.key_file else ""
            except OSError:
                self._key = ""
        return self._key

    def get(self, url, gap, headers=None, timeout=60):
        if self.offline:
            raise RuntimeError("offline")
        if not url.startswith("https://"):
            raise ValueError("https only")
        host = urllib.parse.urlparse(url).hostname
        wait = self.last[host] + gap - time.time()
        if wait > 0:
            time.sleep(wait)
        req = urllib.request.Request(url, headers={"User-Agent": UA, **(headers or {})})
        for attempt in range(2):
            try:
                with urllib.request.urlopen(req, timeout=timeout) as r:
                    return r.status, r.read()
            except urllib.error.HTTPError as e:
                if e.code != 429 or attempt:
                    raise
                time.sleep(60)  # back off on 429, retry once
            finally:
                self.last[host] = time.time()
                self.requests += 1


# ----------------------------------------------------------------------------------------------- inputs
def rest_of_line_is_empty(text):
    """True when only spaces stand before the next line break or the end of the text."""
    spaces = text[:len(text) - len(text.lstrip())]
    return spaces == text or "\n" in spaces


def closes_field(text):
    """True when the text after a closing bracket ends the field: at most one comma, then the end of the line."""
    after = text.lstrip()
    return rest_of_line_is_empty(text) or (after.startswith(",") and rest_of_line_is_empty(after[1:]))


def last_word(text):
    """The letters, digits and underscores at the end of the text."""
    start = len(text)
    while start > 0 and is_word_character(text[start - 1]):
        start -= 1
    return text[start:]


def field_value_end(text):
    """Where the value of a field ends: the first closing bracket on this line that closes the field, or -1."""
    line = text.split("\n", 1)[0]
    return next((i for i in places(line, "}") if closes_field(text[i + 1:])), -1)


def bib_fields(body):
    """The fields of one bibliography entry, written as name = {value}, with the names in lower case."""
    fields, start = {}, 0
    equals = body.find("=")
    while equals != -1:
        name = last_word(body[start:equals].rstrip())
        after = body[equals + 1:].lstrip()
        start = equals + 1
        end = field_value_end(after[1:]) if name and after.startswith("{") else -1
        if end != -1:
            fields[name.lower()] = after[1:end + 1]
            start = len(body) - len(after) + end + 2  # go on after the closing bracket
        equals = body.find("=", start)
    return fields


def load_bib():
    """The entries of bibliography.bib. An entry is @type{key, then its fields, then a closing bracket on a new line."""
    out = []
    text = open(os.path.join(PAPER, "bibliography.bib"), encoding="utf-8").read()
    at = text.find("@")
    while at != -1:
        kind, bracket, rest = text[at + 1:].partition("{")
        key, comma, rest = rest.partition(",")
        body, close, _ = rest.partition("\n}")
        next_place = at + 1
        if bracket and comma and close and key and kind and all(is_word_character(c) for c in kind):
            out.append({"type": kind, "key": key.strip(), **bib_fields(body)})
            next_place = at + len("@" + kind + "{" + key + "," + body + "\n}")
        at = text.find("@", next_place)
    return out


def without_added_notes(text):
    """The text without its "(added ...)" notes and the spaces before them."""
    kept, place = "", 0
    while True:
        start = text.find("(added", place)
        end = text.find(")", start)
        if start == -1 or end == -1:
            return kept + text[place:]
        kept, place = kept + text[place:start].rstrip(), end + 1


def text_in_stars(text):
    """The first text between two stars, such as a title in *italics*, or an empty text."""
    start = text.find("*")
    end = text.find("*", start + 2)  # at least one character between the stars
    return text[start + 1:end] if start != -1 and end != -1 else ""


def arxiv_ids(text):
    """Each arXiv:<number> in the text as (number, version); the version is empty when none is given."""
    pairs = []
    for piece in text.split("arXiv:")[1:]:
        number = leading_arxiv_id(piece)
        if number:
            pairs.append((number, leading_version(piece[len(number):])))
    return pairs


def load_compared():
    """Rows of the section-1 table of novelty-matrix.md (Key | Work | Identity | Read)."""
    text = open(os.path.join(PAPER, "novelty-matrix.md"), encoding="utf-8").read()
    sec = text.split("## 1.", 1)[1].split("\n## ", 1)[0]
    rows = []
    for line in sec.splitlines():
        if not line.startswith("| ") or line.startswith("| Key") or line.startswith("|---"):
            continue
        cells = [c.strip() for c in line.strip().strip("|").split("|")]
        if len(cells) < 4 or cells[0] in ("Item",):
            continue
        work = cells[1]
        name = without_added_notes(cells[0]).strip()
        arx = arxiv_ids(work)
        dois = [("10." + rest).rstrip(".,;)") for rest in words_after(work, "doi:10.")]
        rows.append({"system": name, "arxiv": [a for a, _ in arx], "arxiv_versions": {a: v for a, v in arx if v},
                     "dois": [norm_doi(d) for d in dois], "title": text_in_stars(work),
                     "authors": work.split(",")[0].strip(), "work": work})
    return rows


def load_links():
    """All link and contrary entries of evidence/literature/C##.json with their review verdicts (integrate.py counting rule)."""
    rev, _, _ = integrate.load_reviews()
    uses = []
    for cid in CLAIMS:
        f = os.path.join("evidence", "literature", f"{cid}.json")
        if not os.path.exists(f):
            continue
        d = json.load(open(f, encoding="utf-8"))
        for r in d.get("reasons", []):
            seen = set()
            for l in r.get("links", []):
                k = integrate.norm_key(l.get("work_key"))
                rv = rev.get((r["id"], k))
                ok = integrate.countable(rv) and l.get("access") == "full_text" and k not in seen
                if ok:
                    seen.add(k)
                rverd = str((rv or {}).get("verdict") or "").lower()
                if ok:
                    verdict = "counted"
                elif not rv:
                    verdict = "unreviewed"
                elif rverd == "reject":
                    verdict = "rejected"
                elif rverd in ("partial", "weak"):
                    verdict = "partial"
                elif rverd == "supports":
                    verdict = "not_counted"  # supports, but identity/locator/finding check or access failed
                else:
                    verdict = rverd or "unreviewed"
                uses.append({"claim": cid, "reason": r["id"], "kind": "link", "link": l, "verdict": verdict,
                             "review_verdict": rverd or None,
                             "directness": (rv or {}).get("directness") or l.get("directness"),
                             "round": 2 if (l.get("revision") or 0) >= 3 else 1})
            for c in r.get("contrary", []):
                k = integrate.norm_key(c.get("work_key"))
                if not k:
                    continue
                uses.append({"claim": cid, "reason": r["id"], "kind": "contrary", "link": c, "verdict": "contrary",
                             "review_verdict": None, "directness": c.get("directness"),
                             "round": 2 if (c.get("revision") or 0) >= 3 else 1})
    return uses


# ----------------------------------------------------------------------------------------------- resolvers
def openalex_batch(net, rc, dois, ids, refresh):
    oa = rc.setdefault("openalex", {})
    todo_d = [d for d in sorted(set(dois)) if refresh or f"doi:{d}" not in oa]
    todo_i = [i for i in sorted(set(ids)) if refresh or f"id:{i}" not in oa]
    sel = "id,doi,title,publication_year,best_oa_location,open_access,primary_location,authorships,type"
    hdr = {"Authorization": "Bearer " + net.key()} if net.key() else {}

    def run(filt, vals, prefix, keyf):
        for i in range(0, len(vals), 40):
            chunk = vals[i:i + 40]
            url = ("https://api.openalex.org/works?per-page=50&select=" + sel + "&filter=" + filt + ":"
                   + urllib.parse.quote("|".join(chunk), safe="|/:"))
            try:
                st, body = net.get(url, 1.0, hdr)
                res = json.loads(body).get("results", [])
            except Exception as e:  # noqa: BLE001
                print(f"  openalex batch failed ({type(e).__name__})")
                continue
            got = {}
            for w in res:
                got[keyf(w)] = w
            for v in chunk:
                w = got.get(v.lower())
                if not w:
                    oa[f"{prefix}:{v}"] = {"found": False}
                    continue
                b = w.get("best_oa_location") or {}
                oa[f"{prefix}:{v}"] = {
                    "found": True, "id": (w.get("id") or "").rsplit("/", 1)[-1], "title": w.get("title"),
                    "year": w.get("publication_year"), "type": w.get("type"),
                    "authors": "; ".join(((a.get("author") or {}).get("display_name") or "")
                                         for a in (w.get("authorships") or [])),
                    "venue": ((w.get("primary_location") or {}).get("source") or {}).get("display_name"),
                    "is_oa": (w.get("open_access") or {}).get("is_oa"),
                    "oa_status": (w.get("open_access") or {}).get("oa_status"),
                    "best_oa_pdf_url": b.get("pdf_url"), "best_oa_landing_url": b.get("landing_page_url"),
                    "best_oa_license": b.get("license"), "best_oa_version": b.get("version"),
                    "checked": time.strftime("%Y-%m-%d")}

    if net.offline:
        return
    if todo_d:
        print(f"  OpenAlex: {len(todo_d)} DOIs")
        run("doi", todo_d, "doi", lambda w: norm_doi(w.get("doi")))
    if todo_i:
        print(f"  OpenAlex: {len(todo_i)} ids")
        run("openalex", todo_i, "id", lambda w: (w.get("id") or "").rsplit("/", 1)[-1].lower())


def arxiv_version_check(net, rc, aid, want_sha, want_size, hint):
    """Pin the arXiv version whose PDF bytes equal the cached file: HEAD the unversioned PDF (its
    Content-Disposition names the latest vN), HEAD older versions only when the size differs, and GET a
    size-matching version once to compare sha256. At most 5 requests per id, >=3 s apart."""
    av = rc.setdefault("arxiv_versions", {})
    prev = av.get(aid)
    if prev and prev.get("sha") == want_sha and (prev.get("matched") or prev.get("latest_version")):
        return prev
    if net.offline:
        return prev
    rec = {"sha": want_sha, "tried": [], "matched": None, "latest_version": None,
           "checked": time.strftime("%Y-%m-%d")}

    def head(url):
        if not url.startswith("https://"):
            raise ValueError("https only")
        host = urllib.parse.urlparse(url).hostname
        wait = net.last[host] + 3.0 - time.time()
        if wait > 0:
            time.sleep(wait)
        req = urllib.request.Request(url, method="HEAD", headers={"User-Agent": UA})
        for attempt in range(2):
            try:
                with urllib.request.urlopen(req, timeout=60) as r:
                    return r.status, dict((k.lower(), v) for k, v in r.headers.items())
            except urllib.error.HTTPError as e:
                if e.code != 429 or attempt:
                    return e.code, {}
                time.sleep(60)  # back off on 429, retry once
            finally:
                net.last[host] = time.time()
                net.requests += 1

    try:
        st, h = head(f"https://arxiv.org/pdf/{aid}")
    except Exception as e:  # noqa: BLE001
        rec["tried"].append({"v": "latest", "error": type(e).__name__})
        av[aid] = rec
        return rec
    version = version_in_header(h.get("content-disposition", ""))
    latest = int(version) if version else None
    rec["latest_version"] = latest
    sizes = {}
    if latest:
        sizes[latest] = int(h.get("content-length") or -1)
    rec["tried"].append({"v": latest, "head_size": sizes.get(latest)})
    order = [v for v in ([hint] if hint else []) + list(range(latest or 0, 0, -1)) if v]
    seen, n = [], 0
    for v in order:
        if v in seen:
            continue
        seen.append(v)
        if v not in sizes:
            if n >= 3:
                break
            n += 1
            st, hh = head(f"https://arxiv.org/pdf/{aid}v{v}")
            sizes[v] = int(hh.get("content-length") or -1) if st == 200 else -1
            rec["tried"].append({"v": v, "head_status": st, "head_size": sizes[v]})
        if sizes[v] == want_size:
            try:
                st, body = net.get(f"https://arxiv.org/pdf/{aid}v{v}", 3.0, timeout=120)
                hsh = hashlib.sha256(body).hexdigest()
            except Exception as e:  # noqa: BLE001
                rec["tried"].append({"v": v, "error": type(e).__name__})
                continue
            rec["tried"].append({"v": v, "sha256": hsh})
            if hsh == want_sha:
                rec["matched"] = v
                break
    av[aid] = rec
    return rec


# ----------------------------------------------------------------------------------------------- duplicate check
def norm_arxiv(a):
    """An arXiv id in lower case, without its web address, "arxiv:", ".pdf" or version."""
    a = without_prefix((a or "").strip().lower(), ARXIV_PREFIXES).replace(".pdf", "")
    line = a.removesuffix("\n")  # a version may stand before one last line break
    return split_version(line)[0] + a[len(line):]


def norm_title(t):
    """Lower case, letters and digits only, so 'Deep RL That Matters' and 'Deep RL that matters' are equal."""
    words = "".join(c if c in TITLE_CHARACTERS else " " for c in (t or "").lower())
    return " ".join(words.split())


def identities(key, doi="", arxiv="", title=""):
    """The (kind, value) pairs that name one work: its key, DOI, arXiv id (an arXiv DOI counts as the id) and title."""
    k = (key or "").strip().lower()
    out = {("key", k)}
    doi = norm_doi(doi) or (norm_doi(k) if k.startswith("doi:") else "")
    doi = "" if doi in ("none", "n/a", "-") else doi
    if doi:
        out.add(("doi", doi))
        if doi.startswith("10.48550/arxiv."):
            out.add(("arxiv", norm_arxiv(doi[len("10.48550/arxiv."):])))
    ax = norm_arxiv(arxiv) or (norm_arxiv(k[6:]) if k.startswith("arxiv:") else "")
    if ax:
        out.add(("arxiv", ax))
    t = norm_title(title)
    if len(t) > 12:  # very short titles ("Introduction") are not identities
        out.add(("title", t))
    return out


def duplicate_groups(items):
    """items: (label, identities). Returns {(kind, value): sorted labels} for every identity held by two labels."""
    seen = defaultdict(set)
    for label, ids in items:
        for i in ids:
            seen[i].add(label)
    return {i: sorted(ls) for i, ls in sorted(seen.items()) if len(ls) > 1}


def check_duplicates(jsonl=()):
    """RP-276: one work must have one key. Flags two records of sources.json, evidence-register.json works or
    bibliography.bib entries that share a key, DOI, arXiv id or normalised title. A merged record lists the keys it
    absorbed under 'aliases'; their identifiers count as the record's own, so an alias reused as a separate record is
    flagged too. Each extra JSON-lines register (one object per line with id, doi, arxiv, title) is checked on its
    own. Read-only; exit 1 when any duplicate is found."""
    found = 0
    src = json.load(open(os.path.join(PAPER, "sources.json"), encoding="utf-8"))
    reg = json.load(open(os.path.join(PAPER, "evidence-register.json"), encoding="utf-8"))
    for name, works in (("sources.json", src["works"]), ("evidence-register.json works", reg["works"])):
        items = []
        for w in works:
            ids = identities(w["work_key"], w.get("doi"), w.get("arxiv"), w.get("title"))
            for a in w.get("aliases") or []:
                ids |= identities(a["work_key"], a.get("doi"), a.get("arxiv"))
            items.append((w["work_key"], ids))
        for (kind, val), keys in duplicate_groups(items).items():
            found += 1
            print(f"{name}: {kind} {val[:80]!r} held by {', '.join(keys)}")
    bib = load_bib()
    count = Counter(b["key"] for b in bib)
    for k, n in sorted(count.items()):
        if n > 1:
            found += 1
            print(f"bibliography.bib: key {k} defined {n} times")
    items = []
    for b in bib:
        ids = identities("", b.get("doi"), b.get("eprint"), b.get("title")) - {("key", "")}
        for path in b.get("url", "").split("arxiv.org/")[1:]:
            number = leading_arxiv_id(path[4:]) if path.startswith(("abs/", "pdf/")) else ""
            if number:
                ids.add(("arxiv", number))
        items.append((b["key"], ids))
    aliases = {a.strip() for b in bib for a in (b.get("ids") or "").split(",") if a.strip()}
    for a in sorted(aliases & set(count)):
        found += 1
        print(f"bibliography.bib: alias {a} (an ids field) is also an entry key")
    for (kind, val), keys in duplicate_groups(items).items():
        found += 1
        print(f"bibliography.bib: {kind} {val[:80]!r} held by {', '.join(keys)}")
    for path in jsonl:
        rows = [json.loads(line) for line in open(path, encoding="utf-8") if line.strip()]
        items = [(str(r.get("id") or n), identities(str(r.get("id") or n), r.get("doi"), r.get("arxiv"), r.get("title"))
                  - {("key", "")}) for n, r in enumerate(rows, 1)]
        for (kind, val), keys in duplicate_groups(items).items():
            found += 1
            print(f"{os.path.basename(path)}: {kind} {val[:80]!r} held by {', '.join(keys)}")
    print(f"duplicate check: {found} duplicate identit{'y' if found == 1 else 'ies'} "
          f"({len(src['works'])} register works, {len(reg['works'])} evidence-register works, {len(bib)} bib entries)")
    return 1 if found else 0


def numbers_in(text):
    """The numbers of two or more digits printed in a text, written one way: 1,234 as 1234 and 0.769 as .769."""
    words = "".join(c if c.isdigit() or c in ".," else " " for c in text).split()
    plain = [w.rstrip(".,").replace(",", "") for w in words]
    return {w.lstrip("0") for w in plain if sum(c.isdigit() for c in w) >= 2}


def pages_named(locator):
    """The PDF pages a locator names: "p. 5", "p5" and "pp. 7-8" give 5, 5 and 7, 8. An abstract is on page 1."""
    pages, after_mark = set(), False
    for word in "".join(" " if c in "();,:" else c for c in locator.lower()).split():
        number = word.removeprefix("pp").removeprefix("p").strip(".")
        marked = word.startswith("p")
        first, _, last = number.partition("-")
        if (marked or after_mark) and first.isdigit():
            pages |= set(range(int(first), int(last if last.isdigit() else first) + 1))
            after_mark = True
        else:
            after_mark = word in ("p", "p.", "pp", "pp.")
    if pages and "abstract" in locator.lower():
        pages.add(1)
    return pages


def locator_problem(finding, locator, page_texts):
    """A sentence when no number of the finding is printed where its locator points, else an empty text. The page before
    and after count too. Without a page number, or with a journal's own page numbers, the whole source is searched.
    A finding with fewer than two numbers cannot be judged this way."""
    wanted = numbers_in(finding)
    named = pages_named(locator)
    if len(wanted) < 2:
        return ""
    if not named or max(named) > len(page_texts):
        near, place = page_texts, "in the source"
    else:
        near = [text for n, text in enumerate(page_texts, 1) if {n - 1, n, n + 1} & named]
        place = "on the pages named"
    if wanted & numbers_in(" ".join(near)):
        return ""
    return f"none of the {len(wanted)} numbers of the finding is {place}"


def check_locators(claim, pdf_dir):
    """RP-395: a locator must point at its finding. Reads the archived PDFs of one claim record with pdftotext and prints
    each entry whose numbers are not where the locator points. A hit is a reason to look, not a verdict."""
    works = {w["work_key"]: w for w in json.load(open("sources.json", encoding="utf-8"))["works"]}
    record = json.load(open(f"evidence/literature/{claim}.json", encoding="utf-8"))
    found = checked = 0
    for reason in record["reasons"]:
        for entry in reason.get("links", []) + reason.get("contrary", []):
            work = works.get(integrate.norm_key(entry["work_key"]), {})
            path = os.path.join(pdf_dir, work.get("cache_file") or "none")
            if not path.endswith(".pdf") or not os.path.isfile(path):
                continue
            text = subprocess.run(["pdftotext", "-raw", path, "-"], capture_output=True).stdout.decode("utf-8", "replace")
            checked += 1
            problem = locator_problem(entry.get("finding") or "", entry.get("locator") or "", text.split("\f"))
            if problem:
                found += 1
                print(f"{reason['id']} {entry['work_key']}: {problem} ({entry.get('locator')})")
    print(f"locator check: {found} to look at, {checked} entries of {claim} read")
    return 1 if found else 0


# Works a paper names although the register does not hold them, each with the reason.
CITED_OUTSIDE_REGISTER = {
    "10.1002/(sici)1097-0258(19981130)17:22<2635::aid-sim954>3.0.co;2-c": "Newcombe 1998, a statistics method, not evidence",
    "10.5281/zenodo.8329765": "the version read of the registered work 10.5281/zenodo.8329764",
    "2401.00595": "preprint of the registered work 10.1162/tacl_a_00681 (Mizrahi et al. 2024)",
    "2209.13085": "preprint of the registered work 10.52202/068431-0687 (Skalse et al. 2022)",
    "10.52202/075280-2019": "published version of the registered work Self-Refine (Madaan et al. 2023)",
    "10.18653/v1/2024.findings-acl.194": "published version of Li et al. 2024 (arXiv 2406.15885), a work cited only",
    "10.5281/zenodo.1418233": "archive entry of the registered work of Raffel and Ellis 2016",
}

# Data sources of the MGChart paper: named because the data must be credited, no text was read and no copy is kept.
DATA_CREDITS = {
    "Raffel2016learningbased": "doi:10.7916/d8n58mhv",
    "Lee2025the": "doi:10.5334/tismir.203 arxiv:2502.17726",
    "BertinMahieux2011the": "doi:10.5281/zenodo.1415820",
    "Schreiber2015improving": "doi:10.5281/zenodo.1414760",
}

# Works that a paper cites but no claim counts: bibliography key, id, sha256 of the archived copy, and where it is cited.
CITED_ONLY = [
    {"key": "Cameron2008bootstrap", "id": "doi:10.1162/rest.90.3.414", "file": "ucdavis-wp-06-21-cameron-gelbach-miller.pdf",
     "sha256": "4e9a4ec517b2b12bd7dc28450f1451aa6ecb85e18115a814e898090921caa77f",
     "paper": "technical-report.md", "cited_as": "Cameron et al. 2008",
     "licence": "not stated", "license_from": "Crossref", "read_on": "2026-12-23"},
    {"key": "FielPeres2026effect", "id": "doi:10.11613/bm.2026.010101", "file": "doi-10.11613_bm.2026.010101-fiel-peres.pdf",
     "sha256": "91b78b40ace5ae1f63a8016bb2eaa78c3bdd51d091eab7bb2e44e2e32465c255",
     "paper": "technical-report.md", "cited_as": "Fiel Peres (2026)",
     "licence": "CC BY 4.0", "license_from": "page", "read_on": "2026-12-23"},
    {"key": "Li2024music", "id": "arxiv:2406.15885", "file": "arxiv-2406.15885.pdf",
     "sha256": "1c19b064cb5c9ad31a4c1410b0442c23e6f3f5ff1b2fe035ad1f7abdb6ad49c7",
     "paper": "mgchart-manuscript.md", "cited_as": "Li et al. 2024",
     "licence": "arXiv non-exclusive distribution 1.0", "license_from": "arXiv", "read_on": "2026-12-23"},
    {"key": "Zhang2023loop", "id": "arxiv:2310.12404", "file": "arxiv-2310.12404.pdf",
     "sha256": "0732a5c7b0d537bf75360d9f9725ac363c9198bfc3e918157039d7fff6df2e76",
     "paper": "mgchart-manuscript.md", "cited_as": "Zhang et al. 2023",
     "licence": "CC BY-NC-SA 4.0", "license_from": "arXiv", "read_on": "2026-12-23"},
    {"key": "Zhao2026failure", "id": "arxiv:2607.09510", "file": "arxiv-2607.09510.pdf",
     "sha256": "46b37edda3fea4390cece98d2a0c664cf5aa7ea198273815fc5ee04781ab0b3e",
     "paper": "technical-report.md", "cited_as": "Zhao et al. 2026",
     "licence": "CC BY 4.0", "license_from": "arXiv", "read_on": "2026-12-23"},
    {"key": "Ferraz2024decrim", "id": "arxiv:2410.06458", "file": "arxiv-2410.06458.pdf",
     "sha256": "7fe50e7c790cdaf61ba45ccb09b22b03a28d5617893a95430f23c353777dae84",
     "paper": "technical-report.md", "cited_as": "Ferraz et al. 2024",
     "licence": "CC BY 4.0", "license_from": "arXiv", "read_on": "2026-12-23",
     "also": "doi:10.18653/v1/2024.findings-emnlp.458"},
    {"key": "Harikumar2026plancompiler", "id": "arxiv:2604.13092", "file": "arxiv-2604.13092.pdf",
     "sha256": "21e296f797d130a59942c5b76721c9412727f30e7eaea5ff9023b0d65ae1d723",
     "paper": "technical-report.md", "cited_as": "Harikumar 2026",
     "licence": "CC BY 4.0", "license_from": "arXiv", "read_on": "2026-12-23"},
    {"key": "Pape2026silent", "id": "arxiv:2605.19537", "file": "arxiv-2605.19537.pdf",
     "sha256": "bd9e522793859443a61100ee29fa7d7444511b0f1d0864196eb50e5981169609",
     "paper": "technical-report.md", "cited_as": "Pape et al. 2026",
     "licence": "CC BY 4.0", "license_from": "arXiv", "read_on": "2026-12-23"},
    {"key": "Row2026first", "id": "doi:10.5281/zenodo.25466276", "file": "zenodo-25466276.pdf",
     "sha256": "2adce19c3ca8a03783d15f974ba89838c92db849ca3033608621eaedb5648fac",
     "paper": "technical-report.md", "cited_as": "Row and Fazekas 2026",
     "licence": "CC BY 4.0", "license_from": "DataCite", "read_on": "2026-12-23"},
    {"key": "Zhang2025divide", "id": "arxiv:2410.12207", "file": "arxiv-2410.12207.pdf",
     "sha256": "d69b6a3f873a4aca67360912a022c6f6c94e616594f14b2edcdde3e459c76b6f",
     "paper": "manuscript.md", "cited_as": "Zhang et al. 2025b",
     "licence": "CC BY-NC-ND 4.0", "license_from": "arXiv", "read_on": "2026-12-23",
     "also": "doi:10.18653/v1/2025.findings-acl.709"},
    {"key": "Fagerland2013mcnemar", "id": "doi:10.1186/1471-2288-13-91", "file": "bmc-1471-2288-13-91.pdf",
     "sha256": "0e57fe03c66c990290d9631da0de0202b8d0090418cb1317368142edf60e3867",
     "paper": "manuscript.md", "cited_as": "Fagerland et al. 2013",
     "licence": "CC BY 2.0", "license_from": "Crossref", "read_on": "2026-12-23"},
    {"key": "Yuan2025structured", "id": "arxiv:2509.21791", "file": "arxiv-2509.21791.pdf",
     "sha256": "4d60ab4ed1bcd4f8cd10a508f46cdaa10ea3d079129dd997296247f5d9417ed1",
     "paper": "technical-report.md", "cited_as": "Yuan et al. 2025",
     "licence": "CC BY-NC-ND 4.0", "license_from": "arXiv", "read_on": "2026-12-23"},
    {"key": "Kanishka2026structure", "id": "doi:10.18653/2026.aacl-long.209", "file": "acl-2026.aacl-long.209.pdf",
     "sha256": "f1ec555e21c7388303032d60b2cd2923d17e73db02038a59b7b9c96b0e87f7a7",
     "paper": "technical-report.md", "cited_as": "Kanishka and Mandora 2026",
     "licence": "CC BY 4.0", "license_from": "page", "read_on": "2026-12-23"},
    {"key": "Wu2025debate", "id": "arxiv:2511.07784", "file": "arxiv-2511.07784.pdf",
     "sha256": "9a272b7c25e0cedfddbfa790babc4180fac20cece8c1ad9698c29aa2c93d0385",
     "paper": "technical-report.md", "cited_as": "Wu, Li and Li 2025",
     "licence": "arXiv non-exclusive distribution 1.0", "license_from": "arXiv", "read_on": "2026-12-23"},
    {"key": "Mukherjee2021fixing", "id": "doi:10.1145/3460319.3464797", "file": "acm-3460319.3464797.pdf",
     "sha256": "477977b316ef7afb3e52f3000afd9bcba9bb28cc5aab242d60ecedde8e82cf60",
     "paper": "technical-report.md", "cited_as": "Mukherjee, Almanza and Rubio-González 2021",
     "licence": "CC BY-NC-SA 4.0", "license_from": "Crossref", "read_on": "2026-12-23"},
    {"key": "Ikeuchi2026empirical", "id": "doi:10.31222/osf.io/5cakq_v2", "file": "osf-5cakq_v2.pdf",
     "sha256": "eb4d0c5fe19931416dfb0fb491f053763dab1dbb2bae48d655b78f6190567c18",
     "paper": "technical-report.md", "cited_as": "Ikeuchi and Imai 2026",
     "licence": "CC BY 4.0", "license_from": "Crossref", "read_on": "2026-12-23"},
]


def cited_only_problems(entries, bib_ids, register_ids, papers, hashes):
    """One sentence for each fault of the cited-only list. bib_ids gives the id of each bibliography key, register_ids
    holds the ids of the source register, papers gives the text of each paper, and hashes the sha256 of each archived
    file (None when the archive is not here)."""
    problems = []
    for entry in entries:
        name = f"cited only {entry['key']}"
        if bib_ids.get(entry["key"]) != entry["id"]:
            problems.append(f"{name}: bibliography.bib does not have this key with {entry['id']}")
        if entry["id"] in register_ids:
            problems.append(f"{name}: {entry['id']} is in sources.json now, so take it off the list")
        if entry["cited_as"] not in " ".join(papers[entry["paper"]].split()):
            problems.append(f"{name}: {entry['paper']} does not cite {entry['cited_as']}")
        if hashes is not None and hashes.get(entry["file"]) != entry["sha256"]:
            problems.append(f"{name}: cached copy {entry['file']} is missing or has other bytes than recorded")
    return problems


def cited_ids(text):
    """Every DOI and arXiv id printed in a text, as ("doi" or "arxiv", value)."""
    found = {("arxiv", number) for number, _ in arxiv_ids(text)}
    for mark in ("doi:10.", "doi.org/10."):
        for rest in words_after(text, mark):
            for end in ("`", "|", ",", "]", ")", "*"):
                if end != ")" or "(" not in rest:  # some DOIs hold a pair of brackets
                    rest = rest.partition(end)[0]
            doi = norm_doi("10." + rest.rstrip(".:;"))
            is_arxiv = doi.startswith("10.48550/arxiv.")
            found.add(("arxiv", norm_arxiv(doi[len("10.48550/arxiv."):])) if is_arxiv else ("doi", doi))
    return found


def check_release(pdf_dir):
    """RP-462: the release check of the source register. It recounts the links against the summary line of SOURCES.md,
    hashes again every cached copy marked hash-verified, and looks up every citation key and every DOI or arXiv id
    printed in the papers. Read-only and offline. Returns 0 (all agree), 1 (a difference) or 2 (no PDF folder here)."""
    problems = []
    works = json.load(open("sources.json", encoding="utf-8"))["works"]
    register_page = open("SOURCES.md", encoding="utf-8").read()

    count = Counter(use["verdict"] for use in load_links())
    links = sum(count.values()) - count["contrary"]
    with_counted = sum(1 for w in works if any(u["verdict"] == "counted" for u in w["used_in"]))
    for expected in (f"- Works: {len(works)} (with a counted link: {with_counted};",
                     f"- Links: {links} plus {count['contrary']} contrary entries; counted links: {count['counted']} ("):
        if expected not in register_page:
            problems.append(f"SOURCES.md does not say: {expected}")

    have_pdfs = os.path.isdir(pdf_dir)
    copies = [w for w in works if w["cache_status"] == "hash-verified"]
    for w in copies if have_pdfs else []:
        path = os.path.join(pdf_dir, w["cache_file"])
        if not os.path.isfile(path):
            problems.append(f"{w['work_key']}: cached copy {w['cache_file']} is missing")
        elif sha256_file(path) != w["cache_sha256"]:
            problems.append(f"{w['work_key']}: cached copy {w['cache_file']} has other bytes than recorded")

    bib = load_bib()
    in_bib = {b["key"] for b in bib}
    in_register = {w["bibkey"] for w in works if w["bibkey"]}
    problems += [f"key {k} is in sources.json but not in bibliography.bib" for k in sorted(in_register - in_bib)]
    cited_only = {entry["key"] for entry in CITED_ONLY}
    problems += [f"key {k} is in bibliography.bib but not in sources.json" for k in sorted(in_bib - in_register - cited_only - set(DATA_CREDITS))]
    problems += [f"data credit {k} is not in bibliography.bib" for k in sorted(set(DATA_CREDITS) - in_bib)]
    bib_ids = {b["key"]: "arxiv:" + b["eprint"] if b.get("eprint") else "doi:" + norm_doi(b.get("doi")) for b in bib}
    register_ids = {"arxiv:" + w["arxiv"] for w in works if w["arxiv"]} | {"doi:" + norm_doi(w["doi"]) for w in works if w["doi"]}
    papers = {entry["paper"]: open(entry["paper"], encoding="utf-8").read() for entry in CITED_ONLY}
    paths = {entry["file"]: os.path.join(pdf_dir, entry["file"]) for entry in CITED_ONLY}
    hashes = {name: sha256_file(path) for name, path in paths.items() if os.path.isfile(path)} if have_pdfs else None
    problems += cited_only_problems(CITED_ONLY, bib_ids, register_ids, papers, hashes)
    with open("claim-evidence-matrix.csv", encoding="utf-8", newline="") as f:
        cited = {row["bibkey"] for row in csv.DictReader(f) if row["bibkey"]}
    problems += [f"key {k} is cited in the claim matrix but not in bibliography.bib" for k in sorted(cited - in_bib)]
    # A work on the cited-only list is known too, by its id and by a second id if it has one.
    known = {tuple(one.split(":", 1)) for entry in CITED_ONLY for one in (entry["id"], entry.get("also")) if one}
    known |= {tuple(one.split(":", 1)) for ids in DATA_CREDITS.values() for one in ids.split()}
    for w in works:
        known |= identities(w["work_key"]) | identities(w["work_key"], w.get("doi"), w.get("arxiv"))
    for name in ("manuscript.md", "technical-report.md", "mgchart-manuscript.md"):
        for one in sorted(cited_ids(open(name, encoding="utf-8").read()) - known):
            if one[1] not in CITED_OUTSIDE_REGISTER:
                problems.append(f"{name}: {one[0]} {one[1]} is not in sources.json")

    problems += licence_problems(works, load_licence_table())
    keys = [w["work_key"] for w in works]
    problems += table_problems("venue-types.tsv", load_table(VENUE_TABLE, "venue_type"), keys, VENUE_TYPES)
    problems += table_problems("compared-system-copies.tsv", load_table(COPY_TABLE, "sha256"), keys)

    for problem in problems:
        print(problem)
    print(f"release check: {len(problems)} problems; {len(works)} works, {links} links, {count['contrary']} contrary entries, "
          f"{len(copies) if have_pdfs else 0} of {len(copies)} cached copies hashed, {len(bib)} bibliography keys, "
          f"{len(CITED_ONLY)} works cited only")
    if problems:
        return 1
    return 0 if have_pdfs else 2


# ----------------------------------------------------------------------------------------------- main
def names_a_book(venue):
    """True when the venue has a book word, or "book" as a whole word (so not "notebook")."""
    whole_word = any(not is_word_character(venue[max(i - 1, 0):i]) and not is_word_character(venue[i + 4:i + 5])
                     for i in places(venue, "book"))
    return whole_word or contains_any(venue, BOOK_WORDS)


def names_a_conference(venue):
    """True when the venue has a conference word, or a word that ends in "chi" (so not "machine")."""
    ends_in_chi = any(not is_word_character(venue[i + 3:i + 4]) for i in places(venue, "chi"))
    return ends_in_chi or contains_any(venue, CONFERENCE_WORDS)


# Works whose venue name does not tell the kind of venue (for example "Scientific Reports 11"): work_key, venue_type and
# the record the type was read from. A row wins over the words in the name.
VENUE_TABLE = os.path.join(PAPER, "evidence", "literature", "venue-types.tsv")
VENUE_TYPES = ("preprint", "book/chapter", "conference", "journal", "other")
# Compared systems whose links name no sha256: the hash of the copy in the PDF folder, taken on the day in hashed_on.
COPY_TABLE = os.path.join(PAPER, "evidence", "literature", "compared-system-copies.tsv")


def load_table(path, field):
    """One column of a tab-separated table as {work_key: value}; a work named twice stops the run."""
    with open(path, encoding="utf-8", newline="") as f:
        rows = [(row["work_key"], row[field]) for row in csv.DictReader(f, delimiter="\t")]
    table = dict(rows)
    if len(table) != len(rows):
        raise SystemExit(f"{os.path.basename(path)} names a work twice")
    return table


def table_problems(name, table, keys, allowed=None):
    """Rows for a work that is not in the register, and values outside the allowed ones."""
    problems = [f"{name}: {k} is not in the register" for k in sorted(set(table) - set(keys))]
    return problems + [f"{name}: {k} has the unknown value {v}" for k, v in sorted(table.items()) if allowed and v not in allowed]


def access_state(declared, has_copy):
    """What the records say was read: full_text when a link says so, copy_held when a copy is in the archive but no link
    says how much of it was read, abstract_only otherwise."""
    if any(str(one or "").startswith("full_text") for one in declared):
        return "full_text"
    return "copy_held" if has_copy else "abstract_only"


def venue_type(r, table=None):
    """Preprint, book/chapter, conference, journal or other: the row of the venue table if the work has one, otherwise the
    first kind whose words are in the venue name."""
    if table and r["work_key"] in table:
        return table[r["work_key"]]
    v = (r.get("venue") or "").lower()
    if r.get("version") == "preprint" or (contains_any(v, PREPRINT_WORDS) and not contains_any(v, PUBLISHED_WORDS)):
        return "preprint"
    if names_a_book(v) or r["work_key"].startswith("isbn:"):
        return "book/chapter"
    if names_a_conference(v):
        return "conference"
    if contains_any(v, JOURNAL_WORDS):
        return "journal"
    return "other"


# One row per licence statement that is not from OpenAlex: work_key, copy, licence, license_from, address, read_on, note.
# A work has one row for each copy with a statement, so the licence of the arXiv copy and that of the published copy stay apart.
LICENCE_TABLE = os.path.join(REPO, "docs", "lab", "research-review-audit", "doc3-licences.tsv")
NO_LICENCE = "none found"


def load_licence_table():
    """The rows of the licence table, as {work_key: [row, ...]} in the order of the file."""
    rows = defaultdict(list)
    with open(LICENCE_TABLE, encoding="utf-8", newline="") as f:
        for row in csv.DictReader(f, delimiter="\t"):
            rows[row.pop("work_key")].append(row)
    return rows


def openalex_statement(oa):
    """The licence label of an OpenAlex record as a statement: a list with one entry, or an empty list without a label."""
    if not oa.get("best_oa_license"):
        return []
    address = oa.get("best_oa_landing_url") or oa.get("best_oa_pdf_url") or ""
    host = urllib.parse.urlparse(address).hostname
    return [{"copy": f"copy at {host}" if host else "copy not named", "licence": oa["best_oa_license"],
             "license_from": "OpenAlex", "address": address, "read_on": oa.get("checked") or "", "note": ""}]


def licence_text(statements, with_origin=False):
    """All statements of one work in one line, each with the name of its copy; with_origin adds the origin and the day."""
    parts = []
    for s in statements:
        if s["licence"] == NO_LICENCE:
            text, origin = NO_LICENCE, f"looked up {s['read_on']}"
        elif s["license_from"] == "OpenAlex":
            text, origin = f"OpenAlex: {s['licence']}, {s['copy']}", s["read_on"]
        else:
            text, origin = f"{s['copy']}: {s['licence']}", f"{s['license_from']}, {s['read_on']}"
        parts.append(f"{text} ({origin})" if with_origin else text)
    return "; ".join(parts)


def licence_problems(works, table):
    """Works of the register without any licence row or label, and rows of the table for a work that is not in the register."""
    keys = {w["work_key"] for w in works}
    problems = [f"{w['work_key']}: no licence statement and no \"{NO_LICENCE}\" row" for w in works if not w.get("license")]
    return problems + [f"doc3-licences.tsv: {k} is not in the register" for k in sorted(set(table) - keys)]


def folder_label(path):
    """The folder as the register names it. The PDF folder of another worktree, and the MG-doc clone it leads to, are the
    same shared folder, so it keeps the name docs/lab/pdf and a build gives the same bytes in every worktree."""
    label = os.path.relpath(path, REPO).replace(os.sep, "/")
    return "docs/lab/pdf" if label.endswith(("/docs/lab/pdf", "/MG-doc/pdf")) else label


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--pdf-dir", default=DEFAULT_PDF_DIR, help="primary PDF folder (default docs/lab/pdf)")
    ap.add_argument("--cache-dir", default=DEFAULT_CACHE, help="fallback cache (research-paper out/paper-cache)")
    ap.add_argument("--offline", action="store_true")
    ap.add_argument("--refresh", action="store_true")
    ap.add_argument("--openalex-key-file", default=os.environ.get("OPENALEX_KEY_FILE"),
                    help="optional file holding an OpenAlex API key (sent only as a bearer header)")
    ap.add_argument("--check-arxiv", action="store_true",
                    help="fetch arXiv vN PDFs (>=3 s apart) to pin the version whose hash equals the cached file")
    ap.add_argument("--check-release", action="store_true",
                    help="check counts, cached copies and citations of the committed register, then exit")
    ap.add_argument("--check-locators", metavar="CLAIM",
                    help="check that the findings of one claim record are on the pages they name, then exit")
    ap.add_argument("--check-duplicates", action="store_true",
                    help="only check the register and bibliography for one work under two keys (RP-276); no build")
    ap.add_argument("--jsonl", action="append", default=[],
                    help="with --check-duplicates: also check this JSON-lines source register (repeatable)")
    a = ap.parse_args()
    if a.check_duplicates:
        sys.exit(check_duplicates(a.jsonl))
    os.chdir(PAPER)
    if a.check_release:
        sys.exit(check_release(a.pdf_dir))
    if a.check_locators:
        sys.exit(check_locators(a.check_locators, a.pdf_dir))
    net = Net(a.offline, a.openalex_key_file)
    cache_dir = os.path.abspath(a.cache_dir)
    roots = [os.path.abspath(a.pdf_dir), cache_dir]
    labels = [folder_label(r) for r in roots]

    prev = {}
    if os.path.exists("sources.json"):
        try:
            prev = json.load(open("sources.json", encoding="utf-8"))
        except ValueError:
            prev = {}
    rc = prev.get("resolution_cache", {})

    # --- cache index (hash every file)
    print("hashing cache ...")
    by_sha, by_name = {}, {}
    for ri, rdir in enumerate(roots):
        if ri == 0:  # docs/lab/pdf: junction to the MG-doc clone's flat pdf folder; missing or nested stops the run
            downloads.pdf_root(rdir)
        if not os.path.isdir(rdir):
            continue
        for root, _, files in os.walk(rdir):
            for fn in files:
                if fn.startswith(".git") or fn.endswith(".part"):
                    continue
                p = os.path.join(root, fn)
                rel = os.path.relpath(p, rdir).replace(os.sep, "/")
                by_sha.setdefault(sha256_file(p), (ri, rel))  # docs/lab/pdf wins
                if "/" not in rel:
                    by_name.setdefault(fn.lower(), (ri, rel))
    print(f"  {len(by_sha)} distinct cached files")

    # --- works from links
    licence_table = load_licence_table()
    uses = load_links()
    works = {}
    for u in uses:
        l = u["link"]
        k = integrate.norm_key(l.get("work_key"))
        w = works.setdefault(k, {"work_key": k, "hashes": [], "source_urls": [], "cache_paths": [], "uses": [],
                                 "meta": {}, "version_notes": []})
        for f in ("title", "authors", "year", "venue", "doi", "arxiv", "openalex", "url", "version"):
            if l.get(f) and not w["meta"].get(f):
                w["meta"][f] = l.get(f)
        if l.get("cache_sha256") and l["cache_sha256"] not in w["hashes"]:
            w["hashes"].append(l["cache_sha256"])
        if l.get("source_url"):
            su = first_url(l["source_url"])
            if su and su not in w["source_urls"]:
                w["source_urls"].append(su)
        if l.get("cache_path"):
            w["cache_paths"].append(l["cache_path"])
        for f in ("note_versions", "version"):
            if l.get(f):
                w["version_notes"].append(str(l[f]))
        w["uses"].append({"claim": u["claim"], "reason": u["reason"], "verdict": u["verdict"],
                          "review_verdict": u["review_verdict"], "directness": u["directness"],
                          "round": u["round"]})
    # derive arxiv id from key
    for k, w in works.items():
        if k.startswith("arxiv:") and not w["meta"].get("arxiv"):
            w["meta"]["arxiv"] = k.split(":", 1)[1]
        if k.startswith("doi:") and not w["meta"].get("doi"):
            w["meta"]["doi"] = k.split(":", 1)[1]
        if k.startswith("openalex:") and not w["meta"].get("openalex"):
            w["meta"]["openalex"] = k.split(":", 1)[1].upper()

    # --- compared systems
    copy_table = load_table(COPY_TABLE, "sha256")
    compared = load_compared()
    for s in compared:
        match = None
        for k, w in works.items():
            m = w["meta"]
            if (m.get("arxiv") and m["arxiv"] in s["arxiv"]) or (m.get("doi") and norm_doi(m["doi"]) in s["dois"]):
                match = k
                break
        if not match:
            match = f"arxiv:{s['arxiv'][0]}" if s["arxiv"] else f"doi:{s['dois'][0]}"
            works[match] = {"work_key": match, "hashes": [], "source_urls": [], "cache_paths": [], "uses": [],
                            "meta": {"title": s["title"], "arxiv": s["arxiv"][0] if s["arxiv"] else "",
                                     "doi": (s["dois"][-1] if s["arxiv"] else s["dois"][0]) if s["dois"] else "",
                                     "version": "preprint" if s["arxiv"] and not s["dois"] else ""},
                            "version_notes": []}
        w = works[match]
        w["compared_system"] = s["system"]
        w["compared_row"] = s["work"]
        if match in copy_table and not w["hashes"]:
            w["hashes"].append(copy_table[match])
        if s["dois"] and not w["meta"].get("doi"):
            w["meta"]["doi"] = s["dois"][0]
        for extra in s["dois"]:
            if extra == norm_doi(w["meta"].get("doi") or "") or ("doi:" + extra) in works:
                continue
            # a second DOI in the row is the copy actually read (e.g. an author deposit), kept as its own record
            works["doi:" + extra] = {"work_key": "doi:" + extra, "hashes": [], "source_urls": [], "cache_paths": [],
                                     "uses": [], "meta": {"title": w["meta"].get("title", "") + " (copy read)",
                                                          "doi": extra, "version": "deposit"},
                                     "version_notes": [], "compared_system": s["system"], "compared_row": s["work"]}
        for aid, v in s["arxiv_versions"].items():
            if aid == w["meta"].get("arxiv"):
                w["version_notes"].append(aid + v)

    # --- bib
    bib = load_bib()
    bib_by = {}
    for b in bib:
        if b.get("doi"):
            bib_by["doi:" + norm_doi(b["doi"])] = b["key"]
        if b.get("eprint"):
            bib_by["arxiv:" + b["eprint"].lower()] = b["key"]
        if b.get("url"):
            bib_by["url:" + b["url"].lower()] = b["key"]
    reg = {}
    if os.path.exists("evidence-register.json"):
        for x in json.load(open("evidence-register.json", encoding="utf-8")).get("works", []):
            if x.get("bibkey"):
                reg[integrate.norm_key(x["work_key"])] = x["bibkey"]

    # --- network resolution (only uncached)
    dois = [norm_doi(w["meta"]["doi"]) for w in works.values() if w["meta"].get("doi")]
    dois += ["10.48550/arxiv." + w["meta"]["arxiv"].lower() for w in works.values()
             if w["meta"].get("arxiv") and not w["meta"].get("doi")]
    ids = [w["meta"]["openalex"].upper() for w in works.values() if w["meta"].get("openalex")]
    openalex_batch(net, rc, dois, ids, a.refresh)
    rc.pop("arxiv_api", None)  # the arXiv export/query API is not used

    records = []
    venue_table = load_table(VENUE_TABLE, "venue_type")
    for k in sorted(works):
        w = works[k]
        m = w["meta"]
        oa = {}
        if m.get("doi"):
            oa = rc.get("openalex", {}).get("doi:" + norm_doi(m["doi"]), {})
        if not oa.get("found") and m.get("arxiv"):
            oa = rc.get("openalex", {}).get("doi:10.48550/arxiv." + m["arxiv"].lower(), {}) or oa
        if not oa.get("found") and m.get("openalex"):
            oa = rc.get("openalex", {}).get("id:" + m["openalex"].upper(), {}) or oa
        am = {}
        title = m.get("title") or oa.get("title") or am.get("title") or ""
        authors = m.get("authors") or am.get("authors") or oa.get("authors") or ""
        year = m.get("year") or oa.get("year") or (am.get("published") or "")[:4] or ""
        venue = m.get("venue") or oa.get("venue") or ("arXiv preprint" if m.get("arxiv") else "")

        # cache file: hash match first, then by name
        cache_file, sha_match, cache_status, cache_sha, croot = "", "missing", "not-cached", "", None
        matched = [h for h in w["hashes"] if h in by_sha]
        if w["hashes"]:
            if matched:
                cache_sha = matched[0]
                (croot, cache_file), sha_match, cache_status = by_sha[cache_sha], True, "hash-verified"
            else:
                cache_sha, sha_match, cache_status = w["hashes"][0], False, "hash-not-found"
        if not cache_file:
            names = []
            for cp in w["cache_paths"]:
                names += [name.lower() for name in words_after(cp, "out/paper-cache/")[:1]]
            names += [n.lower() for n in MANUAL_CACHE_NAMES.get(k, [])]
            names.append(downloads.safe_name(k).strip("_").lower() + ".pdf")  # tools/downloads.py name
            if m.get("arxiv"):
                aid = m["arxiv"].replace("/", "_").lower()
                names += [f"arxiv-{aid}.pdf", f"{aid}.pdf"]
                names += sorted(n for n in by_name if n.endswith(".pdf") and aid in n)
            for n in names:
                if n in by_name:
                    croot, cache_file = by_name[n]
                    if sha_match is False:
                        cache_status = "hash-mismatch"  # a file exists under the expected name, other hash
                    else:
                        cache_status = "name-only"
                        cache_sha = sha256_file(os.path.join(roots[croot], cache_file))
                    break

        # pdf url
        landing = m.get("url") or (f"https://doi.org/{m['doi']}" if m.get("doi") else "") or (
            f"https://arxiv.org/abs/{m['arxiv']}" if m.get("arxiv") else "")
        pdf_url, method, reason, arxiv_check = "", "none", "", None
        cf = os.path.basename(cache_file).lower()
        is_arxiv_file = bool(m.get("arxiv") and is_arxiv_file_name(cf) and m["arxiv"].replace("/", "_").lower() in cf)
        src_pdf = [u for u in w["source_urls"] if looks_pdf_url(u)]
        acl = acl_paper(landing or "")
        if src_pdf and cache_file and cf.endswith(".pdf"):
            pdf_url = src_pdf[0]
            method = "cache-match" if sha_match is True else "manual"
        elif cf.startswith("acl-") or (acl and not is_arxiv_file and cf.endswith(".pdf")):
            if acl:
                pdf_url, method = f"https://aclanthology.org/{acl}.pdf", "acl"
            else:
                slug = cf[4:-4]
                pdf_url, method = f"https://aclanthology.org/{slug}.pdf", "acl"
        elif is_arxiv_file or (m.get("arxiv") and not cache_file and not looks_pdf_url(landing)):
            aid = m["arxiv"]
            ver = None
            number = version_number_after(cf, [aid])
            if number:
                ver = int(number)
            ver = ver or version_in_notes(w["version_notes"], aid)
            hint = ver
            if a.check_arxiv and cache_sha and is_arxiv_file:
                arxiv_check = arxiv_version_check(net, rc, aid, cache_sha,
                                                  os.path.getsize(os.path.join(roots[croot], cache_file)), hint)
            else:
                arxiv_check = rc.get("arxiv_versions", {}).get(aid)
                if arxiv_check and cache_sha and arxiv_check.get("sha") != cache_sha:
                    arxiv_check = None
            if arxiv_check and arxiv_check.get("matched"):
                ver = arxiv_check["matched"]
                method = "cache-match"
            else:
                method = "arxiv"
                ver = ver or am.get("latest_version") or (arxiv_check or {}).get("latest_version")
            pdf_url = f"https://arxiv.org/pdf/{aid}" + (f"v{ver}" if ver else "")
        elif looks_pdf_url(landing):
            pdf_url, method = landing, "manual"
        elif src_pdf:
            pdf_url, method = src_pdf[0], "manual"
        elif oa.get("best_oa_pdf_url") and oa["best_oa_pdf_url"].startswith("https://"):
            pdf_url, method = oa["best_oa_pdf_url"], "openalex-oa"
        elif m.get("arxiv"):
            ver = version_in_notes(w["version_notes"], m["arxiv"])
            pdf_url, method = f"https://arxiv.org/pdf/{m['arxiv']}" + (f"v{ver}" if ver else ""), "arxiv"
        else:
            if not (m.get("doi") or m.get("openalex")):
                reason = "no DOI or arXiv id; landing page is not a PDF"
            elif not oa.get("found"):
                reason = "DOI not found in OpenAlex" if "openalex" in rc else "OpenAlex not queried (offline)"
            elif not oa.get("is_oa"):
                reason = "OpenAlex: not open access"
            else:
                reason = "OpenAlex: open access without a direct PDF URL"
                if oa.get("best_oa_landing_url"):
                    reason += f" (landing {oa['best_oa_landing_url']})"
            if cache_file and not cf.endswith(".pdf"):
                reason += f"; cached copy is {os.path.splitext(cf)[1] or 'a folder file'}"
        # expected hash only when the cached file is a PDF from the same source as pdf_url
        expected = None
        if cache_file and cf.endswith(".pdf") and pdf_url and method in ("cache-match", "arxiv", "acl", "manual"):
            expected = cache_sha or None

        bibkey = reg.get(k) or bib_by.get(k) or (bib_by.get("doi:" + norm_doi(m["doi"])) if m.get("doi") else None) \
            or (bib_by.get("arxiv:" + m["arxiv"].lower()) if m.get("arxiv") else None) \
            or (bib_by.get("url:" + (m.get("url") or "").lower()) if m.get("url") else None)
        rounds = sorted({u["round"] for u in w["uses"]}) or [1]
        rec = {
            "work_key": k, "bibkey": bibkey, "authors": authors, "title": title, "year": year, "venue": venue,
            "venue_type": None, "version": m.get("version") or "", "doi": m.get("doi") or "",
            "arxiv": m.get("arxiv") or "", "openalex": m.get("openalex") or oa.get("id") or "",
            "landing_url": landing, "pdf_url": pdf_url, "pdf_url_method": method, "pdf_url_none_reason": reason,
            "license": "", "license_from": "", "license_read_on": "",
            "license_statements": licence_table.get(k, []) + openalex_statement(oa), "oa_status": oa.get("oa_status"),
            "access": None,
            "cache_file": cache_file, "cache_root": labels[croot] if croot is not None else "",
            "cache_sha256": cache_sha, "cache_sha256_all": w["hashes"],
            "sha_match": sha_match, "cache_status": cache_status, "expected_sha256": expected,
            "arxiv_version_check": arxiv_check, "source_urls": w["source_urls"],
            "used_in": w["uses"], "round": rounds[0], "compared_system": w.get("compared_system") or False,
        }
        las = [u for u in uses if integrate.norm_key(u["link"].get("work_key")) == k]
        rec["access"] = access_state([u["link"].get("access") for u in las], bool(cache_file))
        rec["venue_type"] = venue_type(rec, venue_table)
        records.append(rec)

    for r in records:
        r["license"] = licence_text(r["license_statements"])
        for column, field in (("license_from", "license_from"), ("license_read_on", "read_on")):
            r[column] = "; ".join(s[field] for s in r["license_statements"])
    keys = [r["work_key"] for r in records]
    for problem in (licence_problems(records, licence_table) + table_problems("venue-types.tsv", venue_table, keys, VENUE_TYPES)
                    + table_problems("compared-system-copies.tsv", copy_table, keys)):
        print(problem)

    # --- summary
    counted_links = [u for u in uses if u["verdict"] == "counted"]
    by_key = {r["work_key"]: r for r in records}
    summ = {
        "works": len(records),
        "works_with_counted_link": sum(1 for r in records if any(u["verdict"] == "counted" for u in r["used_in"])),
        "compared_systems": len({r["compared_system"] for r in records if r["compared_system"]}),
        "links_total": sum(1 for u in uses if u["kind"] == "link"),
        "contrary_entries": sum(1 for u in uses if u["kind"] == "contrary"),
        "contrary_entries_without_copy": sum(1 for u in uses if u["kind"] == "contrary"
                                             and not by_key[integrate.norm_key(u["link"]["work_key"])]["cache_file"]),
        "counted_links": len(counted_links),
        "counted_links_with_pdf_url": sum(1 for u in counted_links
                                          if by_key[integrate.norm_key(u["link"]["work_key"])]["pdf_url"]),
        "counted_links_hash_verified": sum(1 for u in counted_links
                                           if by_key[integrate.norm_key(u["link"]["work_key"])]["sha_match"] is True),
        "verdicts": dict(Counter(u["verdict"] for u in uses)),
        "full_text": sum(1 for r in records if r["access"] == "full_text"),
        "copy_held": sum(1 for r in records if r["access"] == "copy_held"),
        "with_pdf_url": sum(1 for r in records if r["pdf_url"]),
        "pdf_url_method": dict(Counter(r["pdf_url_method"] for r in records)),
        "cache_status": dict(Counter(r["cache_status"] for r in records)),
        "hash_verified": sum(1 for r in records if r["sha_match"] is True),
        "cache_root": dict(Counter(r["cache_root"] or "none" for r in records)),
        "venue_type": dict(Counter(r["venue_type"] for r in records)),
        "preprint_share": round(sum(1 for r in records if r["venue_type"] == "preprint") / max(1, len(records)), 3),
        "round": dict(Counter(str(r["round"]) for r in records)),
        "with_license": sum(1 for r in records if r["license"] and r["license"] != NO_LICENCE),
        "license_statements_from": dict(Counter(s["license_from"] for r in records for s in r["license_statements"]
                                                if s["licence"] != NO_LICENCE)),
    }
    out = {"schema": "midigenesis.paper.sources.v1", "generated": time.strftime("%Y-%m-%d"),
           "cache_roots": labels,
           "inputs": ["evidence/literature/C??.json", "evidence/literature/review-*.json", "novelty-matrix.md", "bibliography.bib",
                      "evidence-register.json"],
           "summary": summ, "works": records, "resolution_cache": rc}
    json.dump(out, open("sources.json", "w", encoding="utf-8"), indent=1, ensure_ascii=False)

    cols = ["work_key", "bibkey", "authors", "title", "year", "venue", "venue_type", "doi", "arxiv", "openalex",
            "landing_url", "pdf_url", "pdf_url_method", "license", "license_from", "license_read_on", "access", "cache_root", "cache_file", "cache_sha256",
            "sha_match", "cache_status", "round", "compared_system", "used_in"]
    with open("sources.csv", "w", newline="", encoding="utf-8") as f:
        wr = csv.writer(f)
        wr.writerow(cols)
        for r in records:
            row = dict(r)
            row["used_in"] = "; ".join(f"{u['reason']}:{u['verdict']}:{u['directness'] or ''}" for u in r["used_in"])
            wr.writerow([row[c] if row[c] is not None else "" for c in cols])

    write_md(records, summ, uses)
    print(json.dumps(summ, indent=1))
    print(f"network requests: {net.requests}")


def cite(r):
    au = (r["authors"] or "").split(";")
    first = au[0].strip().split(" ")[-1] if au and au[0].strip() else "Anon"
    etal = " et al." if len([x for x in au if x.strip()]) > 2 else (
        f" and {au[1].strip().split(' ')[-1]}" if len(au) == 2 and au[1].strip() else "")
    return f"{first}{etal} ({r['year']})"


def md_escape(s):
    return str(s or "").replace("|", "\\|").replace("\n", " ")


def write_md(records, s, uses):
    L = ["# Source register (generated)", "",
         "Generated by `tools/build_sources.py` from `evidence/literature/C??.json` (links and contrary entries), the independent "
         "reviews (`evidence/literature/review-*.json`, counting rule of `tools/integrate.py`), the compared systems of "
         "`novelty-matrix.md` and `bibliography.bib`. Do not edit by hand. Cached copies are looked up in the "
         "gitignored `docs/lab/pdf/` first, then in the research-paper worktree's `out/paper-cache/`; "
         "`tools/downloads.py` fetches missing ones from the PDF URLs below into `docs/lab/pdf/` (one flat folder, no subfolders) and checks sha256.", "",
         "## Summary", "",
         f"- Works: {s['works']} (with a counted link: {s['works_with_counted_link']}; compared systems: "
         f"{s['compared_systems']}; first cited in round 1: {s['round'].get('1', 0)}, round 2: {s['round'].get('2', 0)})",
         f"- Links: {s['links_total']} plus {s['contrary_entries']} contrary entries; counted links: "
         f"{s['counted_links']} (with a PDF URL: {s['counted_links_with_pdf_url']}; cached copy hash-verified: "
         f"{s['counted_links_hash_verified']})",
         "- Link verdicts: " + ", ".join(f"{k} {v}" for k, v in sorted(s["verdicts"].items())),
         f"- Full text read: {s['full_text']}; copy in the archive, no link says how much was read: {s['copy_held']}; "
         f"with an OA PDF URL: {s['with_pdf_url']}; cached copy hash-verified: "
         f"{s['hash_verified']}",
         f"- Licence statements: {s['with_license']} works have at least one, {s['works'] - s['with_license']} have none; statements by origin: "
         + ", ".join(f"{k} {v}" for k, v in sorted(s["license_statements_from"].items())),
         "- PDF URL method: " + ", ".join(f"{k} {v}" for k, v in sorted(s["pdf_url_method"].items())),
         "- Cache status: " + ", ".join(f"{k} {v}" for k, v in sorted(s["cache_status"].items()))
         + "; found in: " + ", ".join(f"{k} {v}" for k, v in sorted(s["cache_root"].items())),
         "- Venue type: " + ", ".join(f"{k} {v}" for k, v in sorted(s["venue_type"].items()))
         + f"; preprint share {s['preprint_share']:.1%}", "",
         "Methods: *cache-match* = the URL's bytes hash to the cached copy (recorded round-2 source, or an arXiv "
         "version fetched once and hashed); *arxiv* = arXiv PDF (version pinned from the cache name, the worker's "
         "version note or the latest version); *acl* = ACL Anthology PDF; *manual* = a recorded direct-PDF URL; "
         "*openalex-oa* = OpenAlex best open-access PDF; *none* = no lawful direct PDF found. Cache status: "
         "*hash-verified* = a cached file has the recorded sha256; *name-only* = cached under the expected name, no "
         "recorded hash; *hash-not-found* = recorded hash, no cached file has it; *not-cached*.", "",
         "Licences: each entry is what an index or a page says about one copy; nobody has checked it, and it is not legal advice. The name "
         "of the copy stands before the licence, for OpenAlex after it; origin and day of reading are in brackets. An arXiv "
         "licence is for the newest arXiv version and says nothing about the published text. Where one copy is named, a statement for "
         "the other was not found or not looked for. \"none found\" means looked for without success. Addresses and notes: "
         "`license_statements` in `sources.json`; entries that are not from OpenAlex are kept in "
         "`docs/lab/research-review-audit/doc3-licences.tsv`.", "",
         "Verdicts per use: counted (independent review verified, counts toward the reason), not_counted (review said "
         "supports but a check failed), partial (review verdict partial or weak), rejected, unreviewed, contrary "
         "(listed as contrary evidence by the worker).", "",
         "Audit scope: the literature audit read every counted link at its cited source. Of the "
         f"{s['contrary_entries']} contrary entries, {s['contrary_entries_without_copy']} name a work without a copy in the "
         "archive; a contrary entry that nobody compared with its source has the code `unreviewed` in its claim record. The "
         "audit did not read the other archive PDFs in full, so unread works may hold contrary evidence.", "",
         "## Works by claim", ""]
    by_claim = defaultdict(list)
    for r in records:
        for c in sorted({u["claim"] for u in r["used_in"]}):
            by_claim[c].append(r)
    for c in CLAIMS:
        if not by_claim.get(c):
            continue
        L += [f"### {c}", "", "| Work | Identifiers | OA PDF | Licence (as stated by the index or page, not checked by us) | Cache | Reasons |", "|---|---|---|---|---|---|"]
        for r in sorted(by_claim[c], key=lambda r: (r["bibkey"] or r["work_key"]).lower()):
            ids = []
            if r["doi"]:
                ids.append(f"doi:{r['doi']}")
            if r["arxiv"]:
                ids.append(f"arXiv:{r['arxiv']}")
            if not ids:
                ids.append(r["work_key"])
            pdf = f"[{r['pdf_url_method']}]({r['pdf_url']})" if r["pdf_url"] else "none"
            cache = r["cache_status"] + (f" `{r['cache_root']}/{r['cache_file']}`" if r["cache_file"] else "")
            rs = ", ".join(f"{u['reason']} {u['verdict']}" + (f" ({u['directness']})" if u["directness"] else "")
                           for u in r["used_in"] if u["claim"] == c)
            name = f"{cite(r)} *{md_escape(r['title'])}*" + (f" [{r['bibkey']}]" if r["bibkey"] else "")
            L.append(f"| {name} | {md_escape(', '.join(ids))} | {pdf} | {md_escape(licence_text(r['license_statements'], with_origin=True))} | "
                     f"{md_escape(cache)} | {md_escape(rs)} |")
        L.append("")
    comp = [r for r in records if r["compared_system"]]
    L += ["## Compared systems (novelty-matrix.md)", "", "| System | Work | OA PDF | Cache |", "|---|---|---|---|"]
    for r in sorted(comp, key=lambda r: r["compared_system"]):
        pdf = f"[{r['pdf_url_method']}]({r['pdf_url']})" if r["pdf_url"] else "none"
        L.append(f"| {md_escape(r['compared_system'])} | {cite(r)} *{md_escape(r['title'])}* ({r['work_key']}) | "
                 f"{pdf} | {r['cache_status']}" + (f" `{r['cache_root']}/{r['cache_file']}`" if r["cache_file"] else "") + " |")
    L += ["", "## Works that a paper cites but no claim counts", "",
          "These are not in the counts above. The list is `CITED_ONLY` in `tools/build_sources.py`.", "",
          "| Key | Id | Cited in | Archived copy | sha256 |", "|---|---|---|---|---|"]
    for entry in CITED_ONLY:
        L.append(f"| {entry['key']} | {entry['id']} | {entry['paper']} ({entry['cited_as']}) | `{entry['file']}` | "
                 f"{entry['sha256']} |")
    L += ["", "## Works without a resolvable open-access PDF", ""]
    none = [r for r in records if not r["pdf_url"]]
    if not none:
        L.append("None.")
    for r in sorted(none, key=lambda r: r["work_key"]):
        L.append(f"- {r['work_key']}: {cite(r)} *{md_escape(r['title'])}*. {r['pdf_url_none_reason']}"
                 + (f" Cached: `{r['cache_root']}/{r['cache_file']}`." if r["cache_file"] else "")
                 + f" Used in: {', '.join(sorted({u['reason'] + ' ' + u['verdict'] for u in r['used_in']})) or 'compared system only'}.")
    L += ["", "## Recorded hashes not found in the cache", ""]
    nf = [r for r in records if r["cache_status"] in ("hash-not-found", "hash-mismatch")]
    if not nf:
        L.append("None.")
    for r in nf:
        L.append(f"- {r['work_key']}: recorded {r['cache_sha256'][:16]}..., status {r['cache_status']}"
                 + (f", file `{r['cache_root']}/{r['cache_file']}`" if r["cache_file"] else ""))
    open("SOURCES.md", "w", encoding="utf-8").write("\n".join(L) + "\n")


if __name__ == "__main__":
    main()
