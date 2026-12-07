"""MG-796 governance.r6_lineage_chain: `evidence.py lineage write` gives every table and inline number of the synthetic
table list a complete chain (render, result files, runner activity, entry, fixture set, both executables with binary
hash and version fields, seeds, studio CLI command lines) with the fixture's hashes; `lineage query` prints it; two
writes are byte-identical and equal golden-lineage.json; an unknown result file or number field exits 5 and writes
nothing."""
import json
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import lineage_common as L  # noqa: E402
sys.path.insert(0, str(Path(__file__).resolve().parents[4] / "tests" / "r6" / "runner"))
from tmpclean import cleanup_temp, remove_tree  # noqa: E402  (chore C11: temp folders removed, read-only files too)

NAME = "r6_lineage_chain"
WANT = {"T1.prov.json": ["E-81"], "T2.prov.json": ["E-81", "E-82"], "E-82__primary.prov.json": ["E-82"]}


def by_type(doc, t):
    return {i: a for i, a in doc["entity"].items() if a.get("prov:type") == t}


def walk(f, name, doc, entries):
    """The chain from the table to every input, checked by hand (independent of `check`)."""
    tables = by_type(doc, "r6:Table") or by_type(doc, "r6:Number")
    if len(tables) != 1:
        f.append(f"{name}: {len(tables)} table entities")
        return
    tid = next(iter(tables))
    gen = {g["prov:entity"]: g["prov:activity"] for g in doc["wasGeneratedBy"].values()}
    used = {}
    for u in doc["used"].values():
        used.setdefault(u["prov:activity"], []).append(u["prov:entity"])
    render = gen.get(tid)
    results = sorted(used.get(render, []))
    if [r.rsplit("/", 1)[-1] for r in results] != entries:
        f.append(f"{name}: render used {results}")
    for res in results:
        e = res.rsplit("/", 1)[-1]
        n = e.replace("E-", "E")
        runid = gen.get(res)
        inputs = {doc["entity"][x]["prov:type"]: doc["entity"][x] for x in used.get(runid, [])}
        exes = [doc["entity"][x] for x in used.get(runid, []) if doc["entity"][x]["prov:type"] == "r6:Executable"]
        if inputs.get("r6:Entry", {}).get("r6:entry_sha256") != L.h(n + "-entry"):
            f.append(f"{name}: {e} entry hash missing or wrong")
        fx = inputs.get("r6:FixtureSet", {})
        if fx.get("r6:manifest_sha256") != L.h("fixture-manifest") or fx.get("r6:set_sha256") != L.h("fixture-set"):
            f.append(f"{name}: {e} fixture hashes missing or wrong")
        if inputs.get("r6:Seeds", {}).get("r6:values") != [20261203, 20261204]:
            f.append(f"{name}: {e} seeds missing")
        got = sorted((x.get("binary_sha256_informational"), x.get("r6:version_json", {}).get("buildType")) for x in exes)
        want = sorted((L.h(p + "-bin"), "Release") for p in ("midigenesis", "midigenesis_studio_core"))
        if got != want:
            f.append(f"{name}: {e} executables {got}")
        cmds = doc["activity"].get(runid, {}).get("r6:commands", [])
        if ["midigenesis_studio_core", "info", "--input", "song.json", "--clock", "2026-01-01T00:00:00Z"] not in cmds:
            f.append(f"{name}: {e} command lines {cmds}")
        if not doc["entity"][res].get("r6:sha256"):
            f.append(f"{name}: {e} result has no sha256")


def main():
    f = []
    tmp = Path(tempfile.mkdtemp(prefix="mg796c-"))
    try:
        d = L.make_run(tmp)
        r = L.run("lineage", "write", d / "bundle.zip", "--tables", L.TABLES)
        if r.returncode != 0 or (r.doc or {}).get("outcome") != "written" or r.doc.get("records") != 3:
            f.append(f"write: exit {r.returncode} {r.doc}: {r.stderr}")
        recs = L.records(d / "lineage")
        if sorted(recs) != sorted(WANT):
            f.append(f"records {sorted(recs)}")
        for name, entries in WANT.items():
            if name in recs:
                walk(f, name, recs[name], entries)
        raw = "".join(p.read_text(encoding="utf-8") for p in (d / "lineage").glob("*.prov.json"))
        if "C:/" in raw or "C:\\" in raw or "2026-12-05T" in raw:
            f.append("a record holds an absolute path or a run timestamp")
        q = L.run("lineage", "query", "T2", "--lineage", d / "lineage")
        chain = [c.get("id") for c in (q.doc or {}).get("chain", [])]
        if q.returncode != 0 or chain[:2] != ["r6:table/T2", "r6:render/T2"] or "r6:run/E-82" not in chain \
                or "r6:entry/E82" not in chain:
            f.append(f"query T2: exit {q.returncode} chain {chain}")
        if L.run("lineage", "query", "T9", "--lineage", d / "lineage").returncode != 3:
            f.append("query of an unknown id is not exit 3")
        r2 = L.run("lineage", "write", d / "bundle.zip", "--tables", L.TABLES, "--out", tmp / "again")
        again = {p.name: p.read_bytes() for p in (tmp / "again").glob("*.prov.json")}
        first = {p.name: p.read_bytes() for p in (d / "lineage").glob("*.prov.json")}
        if r2.returncode != 0 or again != first:
            f.append("a second write is not byte-identical")
        golden = L.HERE / "golden-lineage.json"
        if "--write-golden" in sys.argv:
            golden.write_bytes((json.dumps(recs, indent=2, sort_keys=True) + "\n").encode("utf-8"))
        elif json.loads(golden.read_text(encoding="utf-8")) != recs:
            f.append("records differ from golden-lineage.json")
        lst = json.loads(L.TABLES.read_text(encoding="utf-8"))
        for label, change in (("unknown result file", lambda t: t["tables"].append({"id": "T9", "results": ["E-99/result.json"]})),
                              ("unknown number field", lambda t: t["numbers"].append(
                                  {"id": "E-81/nope", "result": "E-81/result.json", "field": "nope"})),
                              ("duplicate id", lambda t: t["tables"].append({"id": "T1", "results": ["E-81/result.json"]}))):
            t = json.loads(json.dumps(lst))
            change(t)
            p = tmp / "bad-tables.json"
            p.write_text(json.dumps(t), encoding="utf-8")
            out = tmp / "bad-out"
            remove_tree(out)
            b = L.run("lineage", "write", d / "bundle.zip", "--tables", p, "--out", out)
            if b.returncode != 5 or (out.exists() and any(out.iterdir())):
                f.append(f"{label}: exit {b.returncode}, files written {out.exists() and list(out.iterdir())}")
        if L.run("lineage", "write", tmp / "absent.zip", "--tables", L.TABLES).returncode != 3:
            f.append("write with a missing bundle is not exit 3")
        if L.run("lineage", "write", d / "bundle.zip").returncode != 2:
            f.append("write without --tables is not exit 2")
    finally:
        cleanup_temp(tmp)
    return L.report(NAME, f, "3 records with complete chains, query, deterministic, golden, exit 5/3/2")


if __name__ == "__main__":
    sys.exit(main())
