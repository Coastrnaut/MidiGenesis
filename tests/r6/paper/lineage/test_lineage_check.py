"""MG-796 governance.r6_lineage_check: `evidence.py lineage check` passes untouched records (`lineage_ok`) and names the
table for every planted broken link (`lineage_broken`): a bundle without a run manifest, an edited record hash, a
changed result file in a re-made bundle, a removed `used` relation, a run whose command lines were removed; a missing
bundle or lineage folder exits 3."""
import json
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import lineage_common as L  # noqa: E402
sys.path.insert(0, str(Path(__file__).resolve().parents[4] / "tests" / "r6" / "runner"))
from tmpclean import cleanup_temp  # noqa: E402  (chore C11: temp folders removed, read-only files too)

NAME = "r6_lineage_check"


def check(d: Path, lineage=None):
    args = ["lineage", "check", d / "bundle.zip"] + (["--lineage", lineage] if lineage else [])
    return L.run(*args)


def broken(f, label, r, want_ids, reason):
    doc = r.doc or {}
    got = {b["id"]: b["reason"] for b in doc.get("broken", [])}
    if r.returncode != 0 or doc.get("outcome") != "lineage_broken":
        f.append(f"{label}: exit {r.returncode} outcome {doc.get('outcome')}: {r.stderr}")
    if sorted(got) != sorted(want_ids) or not all(reason in got[i] for i in want_ids if i in got):
        f.append(f"{label}: broken {got}, want {want_ids} with '{reason}'")


def edit(path: Path, change):
    doc = json.loads(path.read_text(encoding="utf-8"))
    change(doc)
    path.write_text(json.dumps(doc, indent=2, sort_keys=True) + "\n", encoding="utf-8")


def fresh(tmp, name):
    d = L.make_run(tmp, name)
    r = L.run("lineage", "write", d / "bundle.zip", "--tables", L.TABLES)
    if r.returncode != 0:
        raise RuntimeError(r.stderr)
    return d


def main():
    f = []
    tmp = Path(tempfile.mkdtemp(prefix="mg796k-"))
    try:
        d = fresh(tmp, "ok")
        r = check(d)
        if r.returncode != 0 or (r.doc or {}).get("outcome") != "lineage_ok" or r.doc.get("records") != 3:
            f.append(f"untouched: exit {r.returncode} {r.doc}: {r.stderr}")
        d = fresh(tmp, "nomanifest")
        (d / "E-82" / "manifest.json").unlink()
        L.rebundle(d)
        broken(f, "missing manifest", check(d), ["T2", "E-82/primary"], "missing E-82/manifest.json")
        d = fresh(tmp, "edited")
        edit(d / "lineage" / "T1.prov.json",
             lambda doc: doc["entity"]["r6:result/E-81"].update({"r6:sha256": "0" * 64}))
        broken(f, "edited record hash", check(d), ["T1"], "hash")
        d = fresh(tmp, "changed")
        p = d / "E-81" / "result.json"
        p.write_bytes(p.read_bytes().replace(b"0.42", b"0.43"))
        L.rebundle(d)
        broken(f, "changed result file", check(d), ["T1", "T2"], "hash")
        d = fresh(tmp, "unused")

        def drop_entry(doc):
            for k in [k for k, u in doc["used"].items() if u["prov:entity"].startswith("r6:entry/")]:
                del doc["used"][k]
        edit(d / "lineage" / "T1.prov.json", drop_entry)
        broken(f, "removed used relation", check(d), ["T1"], "incomplete")
        d = fresh(tmp, "nocmd")
        edit(d / "lineage" / "E-82__primary.prov.json",
             lambda doc: doc["activity"]["r6:run/E-82"].update({"r6:commands": []}))
        broken(f, "run without command lines", check(d), ["E-82/primary"], "incomplete")
        if L.run("lineage", "check", tmp / "absent.zip").returncode != 3:
            f.append("missing bundle is not exit 3")
        if check(tmp / "ok", tmp / "no-lineage").returncode != 3:
            f.append("missing lineage folder is not exit 3")
    finally:
        cleanup_temp(tmp)
    return L.report(NAME, f, "ok; missing manifest, edited hash, changed result, removed relation, no command lines "
                             "named; exit 3")


if __name__ == "__main__":
    sys.exit(main())
