#!/usr/bin/env python3
"""Duplicate-id and union-merge-damage validator for the research source register (RP-174 port).

CTest governance.source_register_duplicates runs it with the defaults. Offline, standard library only, read-only.
Spec: docs/lab/eng-support/source-register-validator-spec.md (section 3, rules and messages).

Usage: python -I scripts/source_register_check.py [--register PATH] [--markdown PATH] [--format text|json] [--strict]
  --register PATH   register/ directory (default docs/lab/engineering/research/register), or a single file: a legacy
                    sources.json or a JSON Lines sources.jsonl (auto-detected by content)
  --markdown PATH   source-register.md (default docs/lab/engineering/research/source-register.md; union-merged view)
  --format text|json, --strict (warnings fail), --self-test (built-in positive and negative fixtures)

Output: one line per finding "<SEVERITY> <rule>: <detail>", then "source register: <E> errors, <W> warnings".
Exit codes: 0 no errors (warnings allowed unless --strict), 1 findings, 2 usage or I/O error ("ERROR usage: ..." or
"ERROR io: ..." on stderr). Markdown-versus-JSON id drift stays in scripts/research_check.py.
"""
import argparse
import json
import re
import sys
import unicodedata
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_REGISTER = ROOT / "docs" / "lab" / "engineering" / "research" / "register"
DEFAULT_MARKDOWN = ROOT / "docs" / "lab" / "engineering" / "research" / "source-register.md"

DOI_PREFIXES = ("https://doi.org/", "http://doi.org/", "https://dx.doi.org/", "http://dx.doi.org/", "doi:")
NO_DOI = {"", "none", "n/a", "na", "-", "null"}
ARXIV_NEW = re.compile(r"(?:arxiv\.org/(?:abs|pdf)/|10\.48550/arxiv\.|arxiv:)(\d{4}\.\d{4,5})(?:v\d+)?", re.I)
ARXIV_OLD = re.compile(r"(?:arxiv\.org/(?:abs|pdf)/|arxiv:)([a-z\-]+(?:\.[a-z]{2})?/\d{7})(?:v\d+)?", re.I)
MARKERS = re.compile(r"^(<{7}|={7}|>{7}|\|{7})( |$)")
ENTRY_HEAD = re.compile(r"^\*\*(S\d{3,4})\*\*")
HEADING = re.compile(r"^(#{1,6})\s+(.*\S)\s*$")
FIELD = re.compile(r"^- ([A-Z][A-Za-z /]+?)(?: \([^)]*\))?: ")


def norm_doi(v):
    if not isinstance(v, str):
        return None
    s = v.strip().lower()
    for p in DOI_PREFIXES:
        if s.startswith(p):
            s = s[len(p):]
    s = s.strip().rstrip(".")
    if s in NO_DOI or not s.startswith("10."):
        return None
    return s


def arxiv_id(entry):
    blob = " ".join(str(entry.get(k, "")) for k in ("doi", "url", "venue", "verified_via"))
    m = ARXIV_NEW.search(blob) or ARXIV_OLD.search(blob)
    return m.group(1).lower() if m else None


def norm_title(t):
    t = unicodedata.normalize("NFKC", str(t or "")).casefold()
    return " ".join(re.sub(r"[^\w]+", " ", t).split())


class Report:
    def __init__(self):
        self.items = []

    def add(self, sev, rule, detail):
        self.items.append({"severity": sev, "rule": rule, "detail": detail})

    def errors(self):
        return [i for i in self.items if i["severity"] == "ERROR"]

    def warnings(self):
        return [i for i in self.items if i["severity"] == "WARNING"]

    def lines(self):
        return [f"{i['severity']} {i['rule']}: {i['detail']}" for i in self.items]


# ---------------------------------------------------------------- register records
def records_from_jsonl(text, rep, name="sources.jsonl"):
    """Return [(line_no, record)]. Every non-blank line must be one JSON object with a 'kind'."""
    out = []
    for n, raw in enumerate(text.splitlines(), 1):
        line = raw.rstrip("\r")
        if not line.strip():
            rep.add("ERROR", "sources.blank_line", f"{name} line {n}")
            continue
        if MARKERS.match(line):
            rep.add("ERROR", "sources.conflict_marker", f"{name} line {n}")
            continue
        try:
            rec = json.loads(line)
        except json.JSONDecodeError as e:
            rep.add("ERROR", "sources.parse_error", f"{name} line {n}: {e.msg} at column {e.colno}")
            continue
        if not isinstance(rec, dict) or rec.get("kind") not in ("header", "source", "feature_map", "excluded"):
            rep.add("ERROR", "sources.bad_record", f"{name} line {n}: expected an object with kind header|source|feature_map|excluded")
            continue
        out.append((n, rec))
    if text and not text.endswith("\n"):
        rep.add("ERROR", "sources.no_final_newline", f"{name} ends without a newline (a union merge would join two records)")
    return out


def records_from_legacy(text, rep, name="sources.json"):
    """Legacy pretty-printed sources.json; line numbers are those of each entry's "id" line."""
    try:
        data = json.loads(text)
    except json.JSONDecodeError as e:
        rep.add("ERROR", "sources.parse_error", f"{name} line {e.lineno}: {e.msg} at column {e.colno}")
        return []
    lines = text.splitlines()
    id_lines = {}
    for n, l in enumerate(lines, 1):
        m = re.match(r'\s*"id":\s*"([^"]+)"', l)
        if m:
            id_lines.setdefault(m.group(1), []).append(n)
    seen = {}
    out = [(1, {"kind": "header", **{k: v for k, v in data.items() if k not in ("sources", "feature_map", "excluded")}})]
    for e in data.get("sources", []):
        sid = e.get("id")
        k = seen.get(sid, 0)
        seen[sid] = k + 1
        ln = id_lines.get(sid, [0])
        out.append((ln[min(k, len(ln) - 1)], {"kind": "source", **e}))
    for fid, v in (data.get("feature_map") or {}).items():
        out.append((0, {"kind": "feature_map", "feature": fid, **v}))
    for x in data.get("excluded", []):
        out.append((0, {"kind": "excluded", **x}))
    return out


def where(loc):
    return f"line {loc}" if isinstance(loc, int) else str(loc)


def pair(a, b):
    if isinstance(a, int) and isinstance(b, int):
        return f"at lines {a} and {b}"
    return f"at {where(a)} and {where(b)}"


FILE_SOURCE = re.compile(r"sources/(S\d{3,4})\.json")
FILE_FEATURE = re.compile(r"feature-map/(MG-\d{3})\.json")


def records_from_files(files, rep):
    """One-file-per-entry layout: {relative path: bytes} below register/. Locations are the relative paths."""
    out = []
    for path in sorted(files):
        raw = files[path]
        ms, mf = FILE_SOURCE.fullmatch(path), FILE_FEATURE.fullmatch(path)
        if path in (".gitattributes",):
            continue
        if not (ms or mf or path in ("header.json", "excluded.json")):
            rep.add("ERROR", "sources.bad_file", f"{path} (expected header.json, excluded.json, sources/S<3-4 digits>.json or feature-map/MG-<3 digits>.json)")
            continue
        try:
            obj = json.loads(raw.decode("utf-8-sig") if isinstance(raw, bytes) else raw)
        except (json.JSONDecodeError, UnicodeDecodeError) as e:
            rep.add("ERROR", "sources.parse_error", f"{path}: {getattr(e, 'msg', str(e))}")
            continue
        if path == "header.json":
            out.append((path, {"kind": "header", **obj}))
        elif path == "excluded.json":
            out += [(path, {"kind": "excluded", **x}) for x in obj]
        elif ms:
            if obj.get("id") != ms.group(1):
                rep.add("ERROR", "sources.id_mismatch", f"{path} holds id {obj.get('id')!r}")
            out.append((path, {"kind": "source", **obj}))
        else:
            out.append((path, {"kind": "feature_map", "feature": mf.group(1), **obj}))
    return out


def check_records(recs, rep):
    headers = [n for n, r in recs if r["kind"] == "header"]
    if len(headers) != 1:
        locs = ", ".join(str(h) for h in headers)
        rep.add("ERROR", "sources.header_count", f"{len(headers)} header records" + (f" at {'lines ' if all(isinstance(h, int) for h in headers) else ''}{locs}" if headers else ""))
    by_id, by_doi, by_arx, by_title, by_feat = {}, {}, {}, {}, {}
    for n, r in recs:
        if r["kind"] == "feature_map":
            f = r.get("feature")
            if f in by_feat:
                rep.add("ERROR", "sources.duplicate_feature", f"{f} {pair(by_feat[f], n)}")
            else:
                by_feat[f] = n
            continue
        if r["kind"] != "source":
            continue
        sid = r.get("id")
        if not isinstance(sid, str) or not re.fullmatch(r"S\d{3,4}", sid):
            rep.add("ERROR", "sources.bad_id", f"{sid!r} at {where(n)} (expected S followed by 3 or 4 digits)")
            continue
        if sid in by_id:
            rep.add("ERROR", "sources.duplicate_id", f"{sid} {pair(by_id[sid], n)}")
            continue
        by_id[sid] = n
        d = norm_doi(r.get("doi"))
        if d:
            if d in by_doi:
                o = by_doi[d]
                rep.add("ERROR", "sources.duplicate_doi", f"{d} in {o[0]} ({where(o[1])}) and {sid} ({where(n)})")
            else:
                by_doi[d] = (sid, n)
        a = arxiv_id(r)
        if a:
            if a in by_arx:
                o = by_arx[a]
                rep.add("ERROR", "sources.duplicate_arxiv", f"{a} in {o[0]} ({where(o[1])}) and {sid} ({where(n)})")
            else:
                by_arx[a] = (sid, n)
        t = norm_title(r.get("title"))
        key = (t, str(r.get("year", "")).strip())
        if t:
            if key in by_title:
                o = by_title[key]
                rep.add("WARNING", "sources.similar_title", f"\"{t}\" ({key[1]}) in {o[0]} ({where(o[1])}) and {sid} ({where(n)})")
            else:
                by_title[key] = (sid, n)
    return by_id


def validate_register_files(files, rep):
    return check_records(records_from_files(files, rep), rep)


def read_register_dir(root):
    root = Path(root)
    return {p.relative_to(root).as_posix(): p.read_bytes() for p in root.rglob("*") if p.is_file()}


def validate_register_text(text, rep, name=None):
    stripped = text.lstrip("\ufeff")
    legacy = stripped.lstrip().startswith("{") and "\n" in stripped and not stripped.splitlines()[0].rstrip().endswith("}")
    if legacy:
        recs = records_from_legacy(stripped, rep, name or "sources.json")
    else:
        recs = records_from_jsonl(stripped, rep, name or "sources.jsonl")
    return check_records(recs, rep)


# ---------------------------------------------------------------- markdown view
def cells(line):
    s = line.strip()
    return [c.strip() for c in s.strip("|").split("|")]


def validate_markdown_text(text, rep, name="source-register.md"):
    lines = text.lstrip("\ufeff").splitlines()
    entries, headings = {}, {}
    cur_entry, entry_fields = None, {}
    table_cols, table_keys, table_rows, table_start = None, {}, {}, None
    in_code = False
    for n, raw in enumerate(lines, 1):
        line = raw.rstrip("\r")
        if line.startswith("```"):
            in_code = not in_code
            continue
        if in_code:
            continue
        if MARKERS.match(line):
            rep.add("ERROR", "register.conflict_marker", f"line {n}")
            continue
        h = HEADING.match(line)
        if h:
            cur_entry = None
            key = (len(h.group(1)), h.group(2))
            if key in headings:
                rep.add("ERROR", "register.duplicate_heading", f"\"{h.group(2)}\" at lines {headings[key]} and {n}")
            else:
                headings[key] = n
        m = ENTRY_HEAD.match(line)
        if m:
            sid = m.group(1)
            if sid in entries:
                rep.add("ERROR", "register.duplicate_entry", f"{sid} at lines {entries[sid]} and {n}")
            else:
                entries[sid] = n
            cur_entry, entry_fields = sid, {}
        f = FIELD.match(line)
        if f and cur_entry:
            lab = f.group(1).strip()
            if lab in entry_fields:
                rep.add("ERROR", "register.duplicate_field", f"{cur_entry} field \"{lab}\" at lines {entry_fields[lab]} and {n}")
            else:
                entry_fields[lab] = n
        # tables
        if line.lstrip().startswith("|"):
            c = cells(line)
            if table_cols is None:
                table_cols, table_keys, table_rows, table_start = len(c), {}, {}, n
                continue
            if all(re.fullmatch(r":?-{3,}:?", x) for x in c if x) and n == table_start + 1:
                if len(c) != table_cols:
                    rep.add("ERROR", "register.broken_row", f"line {n} has {len(c)} cells, header at line {table_start} has {table_cols}")
                continue
            if not line.rstrip().endswith("|") or len(c) != table_cols:
                rep.add("ERROR", "register.broken_row", f"line {n} has {len(c)} cells, header at line {table_start} has {table_cols}")
                continue
            if line in table_rows:
                rep.add("ERROR", "register.duplicate_row", f"line {n} repeats line {table_rows[line]}")
                continue
            table_rows[line] = n
            k = c[0]
            if k in table_keys:
                rep.add("ERROR", "register.duplicate_row_key", f"{k} at lines {table_keys[k]} and {n} (table at line {table_start})")
            else:
                table_keys[k] = n
        else:
            table_cols = None
    return entries


# ---------------------------------------------------------------- self-test fixtures
def _src(i, **kw):
    e = {"kind": "source", "id": i, "title": f"Title {i}", "year": "2020", "doi": "none", "url": f"https://example.org/{i}"}
    e.update(kw)
    return json.dumps(e, ensure_ascii=False)


HDR = json.dumps({"kind": "header", "schema_version": 2, "access_date": "2026-11-30"})
FIXTURES = {
    "pos_clean": ("reg", "\n".join([HDR, _src("S001", doi="10.1/a"), _src("S002", url="https://arxiv.org/abs/2101.00001v2"),
                                    json.dumps({"kind": "feature_map", "feature": "MG-1", "sources": ["S001"], "rationale": ""})]) + "\n", []),
    "neg_dup_id": ("reg", "\n".join([HDR, _src("S001"), _src("S001", title="Other")]) + "\n",
                   ["ERROR sources.duplicate_id: S001 at lines 2 and 3"]),
    "neg_dup_doi": ("reg", "\n".join([HDR, _src("S001", doi="10.1525/MP.2001.19.1.1"), _src("S002", doi="https://doi.org/10.1525/mp.2001.19.1.1")]) + "\n",
                    ["ERROR sources.duplicate_doi: 10.1525/mp.2001.19.1.1 in S001 (line 2) and S002 (line 3)"]),
    "neg_dup_arxiv": ("reg", "\n".join([HDR, _src("S001", url="https://arxiv.org/abs/2008.01951v1"), _src("S002", doi="10.48550/arXiv.2008.01951")]) + "\n",
                      ["ERROR sources.duplicate_arxiv: 2008.01951 in S001 (line 2) and S002 (line 3)"]),
    "warn_title": ("reg", "\n".join([HDR, _src("S001", title="Tonal Pitch Space"), _src("S002", title="Tonal pitch-space")]) + "\n",
                   ["WARNING sources.similar_title: \"tonal pitch space\" (2020) in S001 (line 2) and S002 (line 3)"]),
    "neg_joined": ("reg", HDR + "\n" + _src("S001") + _src("S002") + "\n",
                   ["ERROR sources.parse_error: sources.jsonl line 2: Extra data at column {col}"]),
    "neg_two_headers": ("reg", "\n".join([HDR, HDR.replace("11-30", "12-01"), _src("S001")]) + "\n",
                        ["ERROR sources.header_count: 2 header records at lines 1, 2"]),
    "neg_dup_feature": ("reg", "\n".join([HDR, json.dumps({"kind": "feature_map", "feature": "MG-9", "sources": []}),
                                          json.dumps({"kind": "feature_map", "feature": "MG-9", "sources": ["S001"]})]) + "\n",
                        ["ERROR sources.duplicate_feature: MG-9 at lines 2 and 3"]),
    "pos_md": ("md", "# R\n\n## A\n\n**S001** X.\n\n- Claim: a\n- Decision: b\n\n**S002** Y.\n\n- Claim: c\n\n| Feature | Sources |\n|---|---|\n| MG-1 | S001 |\n| MG-2 | S002 |\n", []),
    "neg_md_dup_entry": ("md", "**S001** X.\n\n**S001** X again.\n", ["ERROR register.duplicate_entry: S001 at lines 1 and 3"]),
    "neg_md_dup_row": ("md", "| Feature | Sources |\n|---|---|\n| MG-1 | S001 |\n| MG-1 | S001 |\n", ["ERROR register.duplicate_row: line 4 repeats line 3"]),
    "neg_md_row_key": ("md", "| Feature | Sources |\n|---|---|\n| MG-1 | S001 |\n| MG-1 | S001, S002 |\n",
                       ["ERROR register.duplicate_row_key: MG-1 at lines 3 and 4 (table at line 1)"]),
    "neg_md_broken": ("md", "| Feature | Sources |\n|---|---|\n| MG-1 | S001 | S002 |\n", ["ERROR register.broken_row: line 3 has 3 cells, header at line 1 has 2"]),
    "neg_md_field": ("md", "**S001** X.\n\n- Decision: a\n- Decision: b\n", ["ERROR register.duplicate_field: S001 field \"Decision\" at lines 3 and 4"]),
    "neg_md_heading": ("md", "## Totals\n\n## Totals\n", ["ERROR register.duplicate_heading: \"Totals\" at lines 1 and 3"]),
}


def _f(i, **kw):
    e = {"id": i, "title": f"Title {i}", "year": "2020", "doi": "none", "url": f"https://example.org/{i}"}
    e.update(kw)
    return (json.dumps(e, ensure_ascii=False, indent=2) + "\n").encode()


_H = {"header.json": b'{"schema_version": 2, "access_date": "2026-11-30"}\n'}
DIR_FIXTURES = {
    "dir_pos_clean": ({**_H, "sources/S001.json": _f("S001", doi="10.1/a"), "sources/S002.json": _f("S002", url="https://arxiv.org/abs/2101.00001v2"),
                       "feature-map/MG-612.json": b'{"sources": ["S001"], "rationale": ""}\n', "excluded.json": b"[]\n"}, []),
    "dir_neg_dup_id": ({**_H, "sources/S001.json": _f("S001"), "sources/S002.json": _f("S001", title="Copied")},
                       ["ERROR sources.id_mismatch: sources/S002.json holds id 'S001'",
                        "ERROR sources.duplicate_id: S001 at sources/S001.json and sources/S002.json"]),
    "dir_neg_dup_doi": ({**_H, "sources/S001.json": _f("S001", doi="10.1525/MP.2001.19.1.1"), "sources/S002.json": _f("S002", doi="https://doi.org/10.1525/mp.2001.19.1.1")},
                        ["ERROR sources.duplicate_doi: 10.1525/mp.2001.19.1.1 in S001 (sources/S001.json) and S002 (sources/S002.json)"]),
    "dir_neg_dup_arxiv": ({**_H, "sources/S001.json": _f("S001", url="https://arxiv.org/abs/2008.01951v1"), "sources/S002.json": _f("S002", doi="10.48550/arXiv.2008.01951")},
                          ["ERROR sources.duplicate_arxiv: 2008.01951 in S001 (sources/S001.json) and S002 (sources/S002.json)"]),
    "dir_warn_title": ({**_H, "sources/S001.json": _f("S001", title="Tonal Pitch Space"), "sources/S002.json": _f("S002", title="Tonal pitch-space")},
                       ["WARNING sources.similar_title: \"tonal pitch space\" (2020) in S001 (sources/S001.json) and S002 (sources/S002.json)"]),
    "dir_neg_bad_file": ({**_H, "sources/s003.json": _f("S003")},
                         ["ERROR sources.bad_file: sources/s003.json (expected header.json, excluded.json, sources/S<3-4 digits>.json or feature-map/MG-<3 digits>.json)"]),
    "dir_neg_parse": ({**_H, "sources/S001.json": b'{"id": "S001",\n<<<<<<< ours\n'}, None),
    "dir_neg_no_header": ({"sources/S001.json": _f("S001")}, ["ERROR sources.header_count: 0 header records"]),
}


def self_test():
    bad = 0
    for name, (kind, text, want) in FIXTURES.items():
        rep = Report()
        (validate_register_text if kind == "reg" else validate_markdown_text)(text, rep)
        got = rep.lines()
        if name == "neg_joined":
            ok = len(got) == 1 and got[0].startswith("ERROR sources.parse_error: sources.jsonl line 2: Extra data")
        else:
            ok = got == want
        print(("PASS " if ok else "FAIL ") + name + ("" if ok else f": got {got}, want {want}"))
        bad += not ok
    for name, (files, want) in DIR_FIXTURES.items():
        rep = Report()
        validate_register_files(files, rep)
        got = rep.lines()
        ok = (len(got) == 1 and got[0].startswith("ERROR sources.parse_error: sources/S001.json: ")) if want is None else got == want
        print(("PASS " if ok else "FAIL ") + name + ("" if ok else f": got {got}, want {want}"))
        bad += not ok
    total = len(FIXTURES) + len(DIR_FIXTURES)
    print(f"self-test: {total - bad}/{total} fixtures pass")
    return 1 if bad else 0


class _Parser(argparse.ArgumentParser):
    def error(self, message):
        print(f"ERROR usage: {message}", file=sys.stderr)
        raise SystemExit(2)


def main(argv=None):
    ap = _Parser(description=__doc__.splitlines()[1])
    ap.add_argument("--register", type=Path)
    ap.add_argument("--markdown", type=Path)
    ap.add_argument("--format", choices=("text", "json"), default="text")
    ap.add_argument("--strict", action="store_true", help="warnings also fail (exit 1)")
    ap.add_argument("--self-test", action="store_true")
    a = ap.parse_args(argv)
    if a.self_test:
        return self_test()
    if not a.register and not a.markdown:
        a.register, a.markdown = DEFAULT_REGISTER, DEFAULT_MARKDOWN
    rep = Report()
    try:
        if a.register and a.register.is_dir():
            legacy = a.register.parent / "sources.json"
            if legacy.exists():
                rep.add("ERROR", "sources.legacy_file_present", f"{legacy.as_posix()} exists beside {a.register.name}/ (remove it after migration)")
            validate_register_files(read_register_dir(a.register), rep)
        elif a.register:
            validate_register_text(a.register.read_text(encoding="utf-8"), rep, a.register.name)
        if a.markdown:
            validate_markdown_text(a.markdown.read_text(encoding="utf-8"), rep, a.markdown.name)
    except (OSError, UnicodeDecodeError) as e:
        print(f"ERROR io: {e}", file=sys.stderr)
        return 2
    if a.format == "json":
        print(json.dumps({"errors": len(rep.errors()), "warnings": len(rep.warnings()), "findings": rep.items}, indent=1))
    else:
        for l in rep.lines():
            print(l)
        print(f"source register: {len(rep.errors())} errors, {len(rep.warnings())} warnings")
    return 1 if rep.errors() or (a.strict and rep.warnings()) else 0


if __name__ == "__main__":
    sys.exit(main())
