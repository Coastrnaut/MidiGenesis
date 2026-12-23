"""RP-791: count works without a usable licence note, choose up to 60, and ask arXiv, Crossref and DataCite for their licence field.
Run from the repository root: python -I licence_records.py choose | ask CACHE_FOLDER | table CACHE_FOLDER
Only "ask" uses the network (one request at a time, 3 seconds apart); answers are kept in CACHE_FOLDER."""
import ast
import csv
import json
import os
import random
import re
import sys
import time
import urllib.error
import urllib.parse
import urllib.request

AUDIT = "docs/lab/research-review-audit/"
TOOL = "docs/lab/paper/tools/build_sources.py"
NAMES = {"by/": "CC BY ", "by-sa/": "CC BY-SA ", "by-nc/": "CC BY-NC ", "by-nc-sa/": "CC BY-NC-SA ",
         "by-nc-nd/": "CC BY-NC-ND ", "by-nd/": "CC BY-ND "}


def label(address):
    """A readable name for a licence address; an address without a known name is kept as it is."""
    found = re.search(r"creativecommons\.org/licenses/([a-z-]+/)([0-9.]+)", address)
    if found and found[1] in NAMES:
        return NAMES[found[1]] + found[2]
    if "creativecommons.org/publicdomain/zero" in address:
        return "CC0 1.0"
    if "arxiv.org/licenses/nonexclusive-distrib" in address:
        return "arXiv non-exclusive distribution 1.0"
    return address


def choose():
    """Rows (group, work_key, note now, title) in the fixed order."""
    text = open(TOOL, encoding="utf-8").read()
    start = text.index("CITED_ONLY = [") + len("CITED_ONLY = ")
    cited = ast.literal_eval(text[start:text.index("\n]", start) + 2])
    works = json.load(open("docs/lab/paper/sources.json", encoding="utf-8"))["works"]
    table = list(csv.DictReader(open(AUDIT + "doc3-licences.tsv", encoding="utf-8"), delimiter="\t"))
    in_table = {r["work_key"] for r in table}
    print("works in the register:", len(works), " without any note:", sum(not w.get("license") for w in works))
    rows = [("cited only", c["id"], "", c["cited_as"]) for c in cited]
    rows.append(("cited only", "doi:10.1002/(sici)1097-0258(19981130)17:22<2635::aid-sim954>3.0.co;2-c", "", "Newcombe 1998"))
    rows += [("none found", r["work_key"], r["licence"], "") for r in table if r["licence"] == "none found"]
    label_only = [w for w in works if w["work_key"] not in in_table]
    arxiv = sorted(w["work_key"] for w in label_only if "at arxiv.org" in w["license"] and w.get("arxiv"))
    doi = sorted(w["work_key"] for w in label_only if "doi.org" in w["license"] and w["work_key"].startswith("doi:"))
    print("OpenAlex label only:", len(label_only), " arXiv copies:", len(arxiv), " publisher copies:", len(doi))
    draw = random.Random(20261223)
    left = 60 - len(rows)
    many = round(left * 3 / 5)
    by_key = {w["work_key"]: w for w in works}
    for key in draw.sample(arxiv, many) + draw.sample(doi, left - many):
        rows.append(("OpenAlex label", key, by_key[key]["license"], by_key[key].get("arxiv") or ""))
    for source, start, licence in (("arXiv", "arxiv:", "arXiv non-exclusive distribution 1.0"), ("arXiv", "arxiv:", "CC BY 4.0"),
                                   ("Crossref", "doi:", "CC BY 4.0")):  # the first row of each kind, licence known from there
        key = next(r["work_key"] for r in table if r["licence"] == licence and r["license_from"] == source
                   and r["work_key"].startswith(start))
        rows.insert(0, ("known", key, licence + ", from " + source, ""))
    return rows


def record_address(key, arxiv_id=""):
    if key.startswith("arxiv:") or arxiv_id:
        return ("https://oaipmh.arxiv.org/oai?verb=GetRecord&metadataPrefix=arXiv&identifier=oai:arXiv.org:"
                + (arxiv_id or key[6:]))
    if key.startswith("doi:10.5281/"):
        return "https://api.datacite.org/dois/" + key[4:]
    if key.startswith("doi:"):
        return "https://api.crossref.org/works/" + urllib.parse.quote(key[4:], safe="")
    return ""


def cache_name(folder, address):
    return os.path.join(folder, re.sub(r"[^A-Za-z0-9.]", "_", address)[-120:])


def ask(folder):
    os.makedirs(folder, exist_ok=True)
    for group, key, note, extra in choose():
        address = record_address(key, extra if group == "OpenAlex label" and "arxiv.org" in note else "")
        if not address or os.path.exists(cache_name(folder, address)):
            continue
        try:
            request = urllib.request.Request(address, headers={"User-Agent": "licence-check/1.0"})
            body = urllib.request.urlopen(request, timeout=40).read()
        except urllib.error.HTTPError as error:
            body = b"HTTP %d" % error.code
        except OSError as error:
            print("no answer", key, error)
            time.sleep(3)
            continue
        open(cache_name(folder, address), "wb").write(body)
        print(key, len(body), flush=True)
        time.sleep(3)


def read_record(address, body):
    """The licence in one record: (text, what the record says)."""
    if body.startswith("HTTP "):
        return "no record", body
    if "arxiv.org" in address:
        found = re.search(r"<license>([^<]*)</license>", body)
        if "<metadata>" not in body:
            return "no record", "no metadata"
        return (label(found[1]), found[1]) if found else ("not stated", "no licence field")
    if "datacite.org" in address:
        rights = json.loads(body)["data"]["attributes"].get("rightsList") or []
        said = sorted({label(one.get("rightsUri") or one.get("rights") or "") for one in rights})
        return "; ".join(said) or "not stated", str(len(said)) + " statement(s)"
    licences = json.loads(body)["message"].get("license") or []
    if not licences:
        return "not stated", "no licence field"
    said = sorted({(one.get("content-version", ""), one["URL"]) for one in licences})
    return "; ".join(f"{label(url)} ({version})" for version, url in said), str(len(said)) + " statement(s)"


def table(folder):
    print("group\twork_key\tnote before\tlicence in the record\taddress")
    for group, key, note, extra in choose():
        address = record_address(key, extra if group == "OpenAlex label" and "arxiv.org" in note else "")
        if not address:
            print(group, key, note, "no identifier to ask by", "", sep="\t")
            continue
        path = cache_name(folder, address)
        body = open(path, encoding="utf-8", errors="replace").read() if os.path.exists(path) else "HTTP not asked"
        print(group, key, note, read_record(address, body)[0], address, sep="\t")


if __name__ == "__main__":
    if sys.argv[1] == "choose":
        for row in choose():
            print("\t".join(row))
    else:
        {"ask": ask, "table": table}[sys.argv[1]](sys.argv[2])
