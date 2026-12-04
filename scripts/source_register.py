#!/usr/bin/env python3
"""Research source register: one-file-per-entry layout, converter and reader shim (RP-174 port).

Layout below docs/lab/engineering/research/register/ (UTF-8, LF, final newline, json indent 2, ensure_ascii off):
  header.json                 {"schema_version": 2, "access_date": ..., "description": ...}
  excluded.json               the excluded-candidate list
  sources/S001.json           one source; file name == "id"
  feature-map/MG-137.json     {"sources": [...], "rationale": ...}; file name == feature id
One file per entry removes the append-at-the-end merge conflicts of the former single sources.json (spec:
docs/lab/eng-support/source-register-validator-spec.md). Every reader goes through load_register(), which returns
the legacy dict shape {schema_version, access_date, description, sources: [...], feature_map: {...}, excluded: [...]}
with sources in numeric id order and feature_map in numeric feature order.

Usage
  python -I scripts/source_register.py to-dir IN.json OUTDIR      legacy sources.json -> register/ directory
  python -I scripts/source_register.py from-dir REGDIR OUT.json   rollback: register/ -> legacy file (indent 2)
  python -I scripts/source_register.py roundtrip IN.json          legacy -> register/ -> legacy must be data-equal
"""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
RESEARCH_DIR = ROOT / "docs" / "lab" / "engineering" / "research"
REGISTER_DIR = RESEARCH_DIR / "register"
SPECIAL = ("sources", "feature_map", "excluded")


def _num(s):
    m = re.search(r"(\d+)", s)
    return (int(m.group(1)) if m else 0, s)


def dump_bytes(obj):
    """Canonical bytes of one register file."""
    return (json.dumps(obj, ensure_ascii=False, indent=2) + "\n").encode("utf-8")


def to_files(data, bump_schema=True):
    """Legacy dict -> {relative path below register/: bytes}."""
    head = {k: v for k, v in data.items() if k not in SPECIAL}
    if bump_schema and "schema_version" in head:
        head["schema_version"] = 2
    files = {"header.json": dump_bytes(head), "excluded.json": dump_bytes(data.get("excluded", []))}
    for e in data.get("sources", []):
        files[f"sources/{e['id']}.json"] = dump_bytes(e)
    for fid, v in (data.get("feature_map") or {}).items():
        files[f"feature-map/{fid}.json"] = dump_bytes(v)
    return files


def from_files(files):
    """{relative path: bytes} -> legacy dict shape."""
    head = json.loads(files["header.json"])
    srcs = [json.loads(files[p]) for p in sorted((p for p in files if p.startswith("sources/")), key=_num)]
    fmap = {p[len("feature-map/"):-len(".json")]: json.loads(files[p])
            for p in sorted((p for p in files if p.startswith("feature-map/")), key=_num)}
    exc = json.loads(files["excluded.json"]) if "excluded.json" in files else []
    return {**head, "sources": srcs, "feature_map": fmap, "excluded": exc}


def read_dir(root):
    root = Path(root)
    return {p.relative_to(root).as_posix(): p.read_bytes() for p in root.rglob("*.json") if p.is_file()}


def write_dir(data, out, bump_schema=True):
    out = Path(out)
    for rel, b in to_files(data, bump_schema).items():
        (out / rel).parent.mkdir(parents=True, exist_ok=True)
        (out / rel).write_bytes(b)


def load_register(path=None):
    """Reader shim for every script and test.

    path may be the research directory, the register/ directory or a legacy sources.json file (default: the
    repository's research directory). A directory with a register/ subdirectory wins; otherwise <dir>/sources.json
    or the given legacy file is read, which keeps temporary test roots that write a legacy file working. A missing
    sources.json beside a register/ directory resolves to the register. Raises OSError or ValueError like json.loads
    of a file would."""
    p = Path(path) if path is not None else RESEARCH_DIR
    if p.is_dir() and (p / "register").is_dir():
        p = p / "register"
    if p.is_dir() and (p / "header.json").exists():
        return from_files(read_dir(p))
    if p.is_dir():
        p = p / "sources.json"
    if p.name == "sources.json" and not p.exists() and (p.parent / "register").is_dir():
        return from_files(read_dir(p.parent / "register"))
    return json.loads(p.read_text(encoding="utf-8"))


def roundtrip(data):
    """(equal, sources_order_kept, file_count) for legacy -> files -> legacy."""
    files = to_files(data, bump_schema=False)
    back = from_files(files)
    order = [e["id"] for e in back["sources"]] == [e["id"] for e in data["sources"]]
    return back == data, order, files


def main(argv):
    if len(argv) >= 3 and argv[0] == "to-dir":
        write_dir(json.loads(Path(argv[1]).read_text(encoding="utf-8")), argv[2])
        return 0
    if len(argv) >= 3 and argv[0] == "from-dir":
        Path(argv[2]).write_bytes(dump_bytes(from_files(read_dir(argv[1]))))
        return 0
    if len(argv) >= 2 and argv[0] == "roundtrip":
        orig = json.loads(Path(argv[1]).read_text(encoding="utf-8"))
        equal, order, files = roundtrip(orig)
        print(f"dir roundtrip {'equal' if equal else 'DIFFERENT'} (sources order {'kept' if order else 'CHANGED'}): "
              f"{len(files)} files ({sum(1 for p in files if p.startswith('sources/'))} sources, "
              f"{sum(1 for p in files if p.startswith('feature-map/'))} feature-map)")
        return 0 if equal and order else 1
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
