"""RP-174 reference prototype: register layouts, converter and reader shim.

For engineering to port (spec: docs/lab/eng-support/source-register-validator-spec.md); not wired into tests.

Proposed layout: one file per entry, below docs/lab/engineering/research/register/ (UTF-8, LF, final newline,
json.dumps(ensure_ascii=False, indent=2)):
  register/header.json                 {"schema_version": 2, "access_date": ..., "description": ...}
  register/sources/S001.json           one source; file name == "id"
  register/feature-map/MG-137.json     {"sources": [...], "rationale": ...}; file name == feature id
  register/excluded.json               the excluded-candidate list (24 entries, rarely edited)
Readers rebuild the legacy dict: sources in numeric id order (the legacy order: the current file is already sorted),
feature_map in numeric feature order (legacy order was insertion order; only key order differs).

Alternative measured by the replay: JSON Lines (sources.jsonl, one {"kind": ...} record per line, merge=union).

Usage
  python -I rp174_layout.py to-dir IN.json OUTDIR            legacy -> register/ directory
  python -I rp174_layout.py from-dir REGDIR OUT.json         rollback: register/ -> legacy file (indent 2)
  python -I rp174_layout.py roundtrip IN.json                legacy -> dir -> legacy and legacy -> jsonl -> legacy
  python -I rp174_layout.py to-jsonl IN.json OUT.jsonl       alternative layout
"""
import json
import re
import sys
from pathlib import Path

SPECIAL = ("sources", "feature_map", "excluded")


def _num(s):
    m = re.search(r"(\d+)", s)
    return (int(m.group(1)) if m else 0, s)


def _dump(obj):
    return (json.dumps(obj, ensure_ascii=False, indent=2) + "\n").encode("utf-8")


# ---- one file per entry (proposed)
def to_files(data, bump_schema=True):
    """Legacy dict -> {relative path below register/: bytes}."""
    head = {k: v for k, v in data.items() if k not in SPECIAL}
    if bump_schema and "schema_version" in head:
        head["schema_version"] = 2
    files = {"header.json": _dump(head), "excluded.json": _dump(data.get("excluded", []))}
    for e in data.get("sources", []):
        files[f"sources/{e['id']}.json"] = _dump(e)
    for fid, v in (data.get("feature_map") or {}).items():
        files[f"feature-map/{fid}.json"] = _dump(v)
    return files


def from_files(files):
    """Reader shim core: {relative path: bytes} -> legacy dict shape."""
    head = json.loads(files["header.json"])
    srcs = [json.loads(files[p]) for p in sorted((p for p in files if p.startswith("sources/")), key=_num)]
    fmap = {p[len("feature-map/"):-len(".json")]: json.loads(files[p])
            for p in sorted((p for p in files if p.startswith("feature-map/")), key=_num)}
    exc = json.loads(files["excluded.json"]) if "excluded.json" in files else []
    return {**head, "sources": srcs, "feature_map": fmap, "excluded": exc}


def read_dir(root):
    root = Path(root)
    return {p.relative_to(root).as_posix(): p.read_bytes() for p in root.rglob("*.json") if p.is_file()}


def load_register(path):
    """Reader shim for every script and test.

    path may be the research directory, the register/ directory, or a legacy sources.json file. A directory with a
    register/ subdirectory wins; otherwise a sources.json file is read as before (keeps temporary test roots that
    still write a legacy file working)."""
    p = Path(path)
    if p.is_dir() and (p / "register").is_dir():
        p = p / "register"
    if p.is_dir() and (p / "header.json").exists():
        return from_files(read_dir(p))
    if p.is_dir():
        p = p / "sources.json"
    if p.name == "sources.json" and not p.exists() and (p.parent / "register").is_dir():
        return from_files(read_dir(p.parent / "register"))
    text = p.read_text(encoding="utf-8")
    return loads_jsonl(text) if p.suffix == ".jsonl" else json.loads(text)


# ---- JSON Lines (alternative, measured by the replay)
def dumps_jsonl(data, bump_schema=True):
    head = {"kind": "header", **{k: v for k, v in data.items() if k not in SPECIAL}}
    if bump_schema and "schema_version" in head:
        head["schema_version"] = 2
    recs = [head]
    recs += [{"kind": "source", **e} for e in data.get("sources", [])]
    recs += [{"kind": "feature_map", "feature": f, **v} for f, v in (data.get("feature_map") or {}).items()]
    recs += [{"kind": "excluded", **x} for x in data.get("excluded", [])]
    return "".join(json.dumps(r, ensure_ascii=False) + "\n" for r in recs)


def loads_jsonl(text):
    data, sources, fmap, excluded = {}, [], {}, []
    for line in text.splitlines():
        if not line.strip():
            continue
        r = json.loads(line)
        kind = r.pop("kind")
        if kind == "header":
            data.update(r)
        elif kind == "source":
            sources.append(r)
        elif kind == "feature_map":
            fmap[r.pop("feature")] = r
        elif kind == "excluded":
            excluded.append(r)
        else:
            raise ValueError(f"unknown record kind {kind!r}")
    data["sources"], data["feature_map"], data["excluded"] = sources, fmap, excluded
    return data


def main(argv):
    if len(argv) >= 3 and argv[0] == "to-dir":
        out = Path(argv[2])
        for rel, b in to_files(json.loads(Path(argv[1]).read_text(encoding="utf-8"))).items():
            (out / rel).parent.mkdir(parents=True, exist_ok=True)
            (out / rel).write_bytes(b)
        return 0
    if len(argv) >= 3 and argv[0] == "from-dir":
        d = from_files(read_dir(argv[1]))
        Path(argv[2]).write_bytes(_dump(d))
        return 0
    if len(argv) >= 3 and argv[0] == "to-jsonl":
        Path(argv[2]).write_text(dumps_jsonl(json.loads(Path(argv[1]).read_text(encoding="utf-8"))), encoding="utf-8", newline="\n")
        return 0
    if len(argv) >= 2 and argv[0] == "roundtrip":
        orig = json.loads(Path(argv[1]).read_text(encoding="utf-8"))
        files = to_files(orig, bump_schema=False)
        back_dir = from_files(files)
        same_dir = back_dir == orig
        same_dir_order = json.dumps(back_dir["sources"]) == json.dumps(orig["sources"])
        back_l = loads_jsonl(dumps_jsonl(orig, bump_schema=False))
        same_l = json.dumps(back_l) == json.dumps(orig)
        print(f"dir roundtrip {'equal' if same_dir else 'DIFFERENT'} (sources order {'kept' if same_dir_order else 'CHANGED'}): "
              f"{len(files)} files ({sum(1 for p in files if p.startswith('sources/'))} sources, "
              f"{sum(1 for p in files if p.startswith('feature-map/'))} feature-map)")
        print(f"jsonl roundtrip {'identical' if same_l else 'DIFFERENT'}: {len(dumps_jsonl(orig).splitlines())} lines")
        return 0 if same_dir and same_dir_order and same_l else 1
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
