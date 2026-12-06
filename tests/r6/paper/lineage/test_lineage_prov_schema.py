"""MG-796 governance.r6_lineage_prov_schema: every record `evidence.py lineage write` produces passes an independent
PROV-JSON structure validator (known sections, typed entities and activities, every relation endpoint defined); a
planted relation to an undefined entity and a planted unknown section are rejected by the validator and reported by
`lineage check` as `structure` defects naming the table."""
import json
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import lineage_common as L  # noqa: E402
sys.path.insert(0, str(Path(__file__).resolve().parents[4] / "tests" / "r6" / "runner"))
from tmpclean import cleanup_temp  # noqa: E402  (chore C11: temp folders removed, read-only files too)

NAME = "r6_lineage_prov_schema"


def main():
    f = []
    tmp = Path(tempfile.mkdtemp(prefix="mg796s-"))
    try:
        d = L.make_run(tmp)
        r = L.run("lineage", "write", d / "bundle.zip", "--tables", L.TABLES)
        if r.returncode != 0:
            f.append(f"write: exit {r.returncode}: {r.stderr}")
        recs = L.records(d / "lineage")
        if len(recs) != 3:
            f.append(f"{len(recs)} records")
        for name, doc in recs.items():
            for b in L.validate_prov(doc):
                f.append(f"{name}: {b}")
            if doc.get("prefix", {}).get("prov") != "http://www.w3.org/ns/prov#":
                f.append(f"{name}: prov prefix missing")
        plants = {
            "T1.prov.json": lambda doc: doc["used"].update(
                {"_:planted": {"prov:activity": "r6:render/T1", "prov:entity": "r6:result/E-99"}}),
            "T2.prov.json": lambda doc: doc.update({"wasPlanted": {}}),
        }
        for name, plant in plants.items():
            p = d / "lineage" / name
            doc = json.loads(p.read_text(encoding="utf-8"))
            plant(doc)
            if not L.validate_prov(doc):
                f.append(f"{name}: the test validator accepts the planted defect")
            p.write_text(json.dumps(doc, indent=2, sort_keys=True) + "\n", encoding="utf-8")
        c = L.run("lineage", "check", d / "bundle.zip")
        got = {b["id"]: b["reason"] for b in (c.doc or {}).get("broken", [])}
        if c.returncode != 0 or (c.doc or {}).get("outcome") != "lineage_broken" or sorted(got) != ["T1", "T2"] \
                or not all(v.startswith("structure") for v in got.values()):
            f.append(f"check of planted defects: exit {c.returncode} {got}: {c.stderr}")
    finally:
        cleanup_temp(tmp)
    return L.report(NAME, f, "3 records valid PROV-JSON; undefined endpoint and unknown section rejected")


if __name__ == "__main__":
    sys.exit(main())
