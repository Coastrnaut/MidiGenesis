"""MG-796 helpers for the lineage tests: the committed synthetic run folder (fixtures/run, entries E-81 and E-82) copied
to a temporary folder and bundled with `evidence.py bundle`, a runner for `evidence.py lineage ...`, the expected
hashes of the fixture, and an independent PROV-JSON structure validator."""
import hashlib
import json
import shutil
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[3]
EVIDENCE = REPO / "scripts" / "experiments" / "evidence.py"
FIX = HERE / "fixtures"
TABLES = FIX / "tables.json"
sys.path.insert(0, str(REPO / "tests" / "r6" / "runner"))
import plant as P  # noqa: E402

report = P.report
PROV_SECTIONS = {"prefix", "entity", "activity", "agent", "used", "wasGeneratedBy", "wasDerivedFrom",
                 "wasAssociatedWith", "wasAttributedTo", "wasInformedBy", "bundle"}
ENDPOINTS = {"used": ("prov:activity", "prov:entity"), "wasGeneratedBy": ("prov:entity", "prov:activity"),
             "wasDerivedFrom": ("prov:generatedEntity", "prov:usedEntity")}


def h(text: str) -> str:
    """The fixture's planted hashes are sha256 of short labels."""
    return hashlib.sha256(text.encode()).hexdigest()


def run(*args):
    r = subprocess.run([sys.executable, "-I", str(EVIDENCE), *map(str, args)], capture_output=True, text=True,
                       timeout=300)
    try:
        r.doc = json.loads(r.stdout) if r.stdout.strip() else None
    except ValueError:
        r.doc = None
    return r


def make_run(tmp: Path, name="run") -> Path:
    """A bundled copy of the fixture run folder; returns the run folder (bundle.zip inside)."""
    d = tmp / name
    shutil.copytree(FIX / "run", d)
    rebundle(d)
    return d


def rebundle(d: Path):
    r = run("bundle", d)
    if r.returncode != 0:
        raise RuntimeError(f"bundle failed: {r.stderr}")


def records(folder: Path) -> dict:
    return {p.name: json.loads(p.read_text(encoding="utf-8")) for p in sorted(folder.glob("*.prov.json"))}


def validate_prov(doc) -> list:
    """Independent PROV-JSON structure check: known sections only, every entity and activity typed, every relation's
    endpoints defined in the record."""
    bad = [f"unknown section {k}" for k in doc if k not in PROV_SECTIONS]
    for k in ("prefix", "entity", "activity", "used", "wasGeneratedBy", "wasDerivedFrom"):
        if not isinstance(doc.get(k), dict) or not doc[k]:
            bad.append(f"section {k} missing or empty")
    ents, acts = doc.get("entity") or {}, doc.get("activity") or {}
    for i, attrs in list(ents.items()) + list(acts.items()):
        if not isinstance(attrs, dict) or "prov:type" not in attrs:
            bad.append(f"{i} has no prov:type")
    for rel, (a, b) in ENDPOINTS.items():
        for rid, r in (doc.get(rel) or {}).items():
            for key in (a, b):
                ref = r.get(key) if isinstance(r, dict) else None
                pool = acts if key == "prov:activity" else ents
                if ref not in pool:
                    bad.append(f"{rel} {rid}: {key} {ref} not defined")
    return bad
