"""Download the paper's source PDFs listed in sources.json (tools/build_sources.py) into docs/lab/pdf (gitignored).

Only the pdf_url values recorded in sources.json are fetched. An arXiv work with no recorded URL is resolved through
OpenAlex (doi 10.48550/arXiv.<id>; optional API key read from --openalex-key-file or OPENALEX_KEY_FILE and sent only
as a bearer header, never printed or stored) and fetched directly from https://arxiv.org/pdf/<id>; the arXiv
export/query API is never used. arxiv.org fetches are >=3 s apart (>=1 s elsewhere) and back off 60 s on HTTP 429.
Downloads must start with the %PDF magic. Otherwise only recorded URLs are fetched (open-access copies: arXiv, ACL Anthology, OpenAlex best
OA location, recorded author or repository copies); nothing else is tried, so no paywall is bypassed.

Each file is downloaded to a temporary name, checked to be a PDF and hashed:
  - expected sha256 known and equal  -> renamed into place (verified)
  - expected sha256 known, different -> kept as <name>.mismatch.pdf and reported (arXiv/publisher versions drift)
  - no expected sha256               -> placed as <name> if that name is free (reported as unverified),
                                        otherwise kept as <name>.unverified.pdf
A file already present with the expected hash is skipped and never overwritten.

usage: python -I tools/downloads.py [--out DIR] [--dry-run] [--verify] [--only WORK_KEY ...] [--claim C05 ...]
                                    [--retries N] [--timeout S] [--report PATH] [--openalex-key-file F]
"""
import argparse
import hashlib
import json
import os
import re
import sys
import time
import urllib.error
import urllib.parse
import urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
PAPER = os.path.dirname(HERE)
REPO = os.path.abspath(os.path.join(PAPER, "..", "..", ".."))
DEFAULT_OUT = os.path.join(REPO, "docs", "lab", "pdf")  # gitignored (docs/lab/pdf/.gitignore); never git-add it
DEFAULT_REPORT = os.path.join(os.environ.get("TEMP", PAPER), "downloads-report.json")
UA = "MidiGenesis-research-downloader/1.0"
ARXIV_HOSTS = ("arxiv.org", "export.arxiv.org", "www.arxiv.org")


class HttpsOnlyRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, req, fp, code, msg, headers, newurl):
        if not newurl.lower().startswith("https://"):
            raise urllib.error.URLError(f"refused non-https redirect to {urllib.parse.urlparse(newurl).hostname}")
        return super().redirect_request(req, fp, code, msg, headers, newurl)


OPENER = urllib.request.build_opener(HttpsOnlyRedirect)
_last = {}


def polite_wait(url):
    host = (urllib.parse.urlparse(url).hostname or "").lower()
    gap = 3.0 if host in ARXIV_HOSTS or host.endswith(".arxiv.org") else 1.0
    wait = _last.get(host, 0) + gap - time.time()
    if wait > 0:
        time.sleep(wait)
    return host


def fetch(url, timeout):
    host = polite_wait(url)
    req = urllib.request.Request(url, headers={"User-Agent": UA, "Accept": "application/pdf,*/*;q=0.5"})
    try:
        with OPENER.open(req, timeout=timeout) as r:
            return r.status, r.read(), r.headers.get("Content-Type", "")
    finally:
        _last[host] = time.time()


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def target_name(w):
    cf = os.path.basename((w.get("cache_file") or "").replace("\\", "/"))  # docs/lab/pdf is flat: no subfolders
    if cf.lower().endswith(".pdf"):
        return cf
    if w.get("arxiv") and "arxiv.org/" in (w.get("pdf_url") or ""):
        return "arxiv-" + w["arxiv"].replace("/", "_") + ".pdf"
    return re.sub(r"[^A-Za-z0-9._-]+", "_", w["work_key"]).strip("_") + ".pdf"


def select(works, a):
    sel = []
    only = {k.strip().lower() for k in (a.only or [])}
    claims = {c.upper() for c in (a.claim or [])}
    for w in works:
        if only and w["work_key"].lower() not in only:
            continue
        if claims and not any(u["claim"] in claims for u in w.get("used_in", [])):
            continue
        sel.append(w)
    return sel


def local_state(w, out):
    """(status, path) for the target file without network: verified / mismatch / present-unverified / missing."""
    name = target_name(w)
    p = os.path.join(out, name)
    exp = w.get("expected_sha256")
    if not os.path.exists(p):
        return "missing", name, None
    h = sha256_file(p)
    if exp:
        return ("verified" if h == exp else "mismatch"), name, h
    return "present-unverified", name, h


def openalex_arxiv(aid, key_file, timeout):
    """Resolve an arXiv id through OpenAlex; returns https://arxiv.org/pdf/<id> when OpenAlex knows the work."""
    key = ""
    if key_file:
        try:
            key = re.sub(r"\s+", "", open(key_file, encoding="utf-8").read())
        except OSError:
            key = ""
    url = "https://api.openalex.org/works/doi:10.48550/arXiv." + urllib.parse.quote(aid, safe="")
    hdr = {"User-Agent": UA, **({"Authorization": "Bearer " + key} if key else {})}
    polite_wait(url)
    try:
        with OPENER.open(urllib.request.Request(url, headers=hdr), timeout=timeout) as r:
            w = json.loads(r.read())
    except Exception:  # noqa: BLE001
        return ""
    finally:
        _last["api.openalex.org"] = time.time()
    return f"https://arxiv.org/pdf/{aid}" if w.get("id") else ""


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--sources", default=os.path.join(PAPER, "sources.json"))
    ap.add_argument("--out", default=DEFAULT_OUT, help="target folder (default docs/lab/pdf)")
    ap.add_argument("--dry-run", action="store_true", help="show what would be fetched; no network")
    ap.add_argument("--verify", action="store_true", help="hash-check existing files only; no network")
    ap.add_argument("--only", nargs="+", metavar="WORK_KEY")
    ap.add_argument("--claim", nargs="+", metavar="CNN")
    ap.add_argument("--retries", type=int, default=2)
    ap.add_argument("--timeout", type=float, default=90.0)
    ap.add_argument("--report", default=DEFAULT_REPORT)
    ap.add_argument("--openalex-key-file", default=os.environ.get("OPENALEX_KEY_FILE"),
                    help="optional OpenAlex key file (bearer header only) for arXiv works without a recorded URL")
    a = ap.parse_args()

    src = json.load(open(a.sources, encoding="utf-8"))
    out = os.path.abspath(a.out)
    works = select(src["works"], a)
    report = {"tool": "downloads.py", "date": time.strftime("%Y-%m-%d %H:%M:%S"), "out": out,
              "mode": "verify" if a.verify else ("dry-run" if a.dry_run else "download"), "items": []}
    counts = {}

    def add(item):
        report["items"].append(item)
        counts[item["status"]] = counts.get(item["status"], 0) + 1

    for w in works:
        base = {"work_key": w["work_key"], "pdf_url": w.get("pdf_url") or "", "method": w.get("pdf_url_method"),
                "expected_sha256": w.get("expected_sha256")}
        if not w.get("pdf_url") and w.get("arxiv") and not (a.verify or a.dry_run):
            w = {**w, "pdf_url": openalex_arxiv(w["arxiv"], a.openalex_key_file, a.timeout),
                 "pdf_url_method": "arxiv-via-openalex"}
            base.update(pdf_url=w["pdf_url"], method=w["pdf_url_method"])
        if not w.get("pdf_url"):
            add({**base, "status": "no-pdf-url", "note": w.get("pdf_url_none_reason", "")})
            continue
        if not w["pdf_url"].lower().startswith("https://"):
            add({**base, "status": "refused-non-https"})
            continue
        st, name, h = local_state(w, out)
        base["file"] = name
        if a.verify:
            add({**base, "status": st, "sha256": h})
            continue
        if st == "verified" or st == "present-unverified":
            add({**base, "status": "skip-" + st})
            continue
        if a.dry_run:
            add({**base, "status": "would-download" + ("" if st == "missing" else "-" + st)})
            continue
        if not os.path.isdir(out):
            os.makedirs(out, exist_ok=True)
        dest = os.path.join(out, name)
        os.makedirs(os.path.dirname(dest), exist_ok=True)
        part = dest + ".part"
        err, body = None, None
        for attempt in range(a.retries + 1):
            try:
                code, body, ctype = fetch(w["pdf_url"], a.timeout)
                err = None
                break
            except urllib.error.HTTPError as e:
                err = f"HTTP {e.code}"
                if e.code in (401, 402, 403, 404, 410, 451):
                    break
                if e.code == 429:
                    time.sleep(60)
                    continue
            except Exception as e:  # noqa: BLE001
                err = type(e).__name__ + (f": {e.reason}" if isinstance(e, urllib.error.URLError) else "")
            time.sleep(min(30, 3 * (attempt + 1)))
        if err:
            add({**base, "status": "failed", "error": err})
            continue
        if not body.startswith(b"%PDF"):
            add({**base, "status": "not-pdf", "bytes": len(body)})
            continue
        with open(part, "wb") as f:
            f.write(body)
        got = hashlib.sha256(body).hexdigest()
        exp = w.get("expected_sha256")
        stem = dest[:-4] if dest.lower().endswith(".pdf") else dest
        if exp and got == exp:
            if os.path.exists(dest):  # an older file with the wrong hash: keep it aside, never delete
                os.replace(dest, f"{stem}.prev-{(h or 'x')[:8]}.pdf")
            os.replace(part, dest)
            add({**base, "status": "downloaded-verified", "sha256": got, "bytes": len(body)})
        elif exp:
            os.replace(part, stem + ".mismatch.pdf")
            add({**base, "status": "downloaded-mismatch", "sha256": got, "bytes": len(body),
                 "kept_as": os.path.basename(stem) + ".mismatch.pdf"})
        else:
            final = dest if not os.path.exists(dest) else stem + ".unverified.pdf"
            os.replace(part, final)
            add({**base, "status": "downloaded-unverified", "sha256": got, "bytes": len(body),
                 "kept_as": os.path.relpath(final, out).replace(os.sep, "/")})

    report["counts"] = counts
    report["selected"] = len(works)
    os.makedirs(os.path.dirname(os.path.abspath(a.report)), exist_ok=True)
    json.dump(report, open(a.report, "w", encoding="utf-8"), indent=1, ensure_ascii=False)
    print(f"{report['mode']}: {len(works)} works selected; " + ", ".join(f"{k} {v}" for k, v in sorted(counts.items())))
    for it in report["items"]:
        if it["status"] in ("mismatch", "missing", "failed", "not-pdf", "downloaded-mismatch") \
                or it["status"].startswith("would-download"):
            print(f"  {it['status']}: {it['work_key']} -> {it.get('file', '')} ({it['pdf_url']}) {it.get('error', '')}")
    print(f"report: {a.report}")
    return 1 if counts.get("failed") or counts.get("downloaded-mismatch") else 0


if __name__ == "__main__":
    sys.exit(main())
