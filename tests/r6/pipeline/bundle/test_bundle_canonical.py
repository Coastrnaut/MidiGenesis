"""MG-791 governance.r6_bundle_canonical: the committed synthetic run folder bundles to byte-identical zips whose
content part equals golden-manifest.json; two planted pipeline runs in folders of the same name under different parents
give equal content roots; zip entries are sorted, dated 1980-01-01, stored and 0644; JSON content has sorted keys and LF.
`--write-golden` re-records golden-manifest.json (commit it with the reason)."""
import json
import shutil
import sys
import tempfile
import zipfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "orchestrator"))
import pipeline_plant as PP  # noqa: E402
sys.path.insert(0, str(Path(__file__).resolve().parents[4] / "tests" / "r6" / "runner"))
from tmpclean import cleanup_temp  # noqa: E402  (chore C11: temp folders removed, read-only files too)

NAME = "r6_bundle_canonical"
GOLDEN = HERE / "golden-manifest.json"


def golden_of(manifest):
    return {"run_id": manifest["run_id"], "content_root": manifest["content_root"],
            "content": [r for r in manifest["files"] if r["part"] == "content"]}


def main():
    bins = PP.bins_from_args()
    f = []
    tmp = Path(tempfile.mkdtemp(prefix="mg791-"))
    try:
        run = tmp / "fixture-run"
        shutil.copytree(HERE / "fixture-run", run)
        with PP.Pipeline(["E81"], git=False) as p:  # any root: bundle reads only the run folder
            a = p.run("bundle", str(run), "--out", str(tmp / "a.zip"))
            b = p.run("bundle", str(run), "--out", str(tmp / "b.zip"))
            c = p.run("bundle", str(run))
        if a.returncode or b.returncode or c.returncode:
            f.append(f"bundle exits {a.returncode} {b.returncode} {c.returncode}: {a.stderr} {c.stderr}")
            return PP.report(NAME, f)
        za, zb, zc = (tmp / "a.zip").read_bytes(), (tmp / "b.zip").read_bytes(), (run / "bundle.zip").read_bytes()
        if not za == zb == zc:
            f.append("two bundles of the same run folder differ")
        manifest = json.loads((run / "bundle-manifest.json").read_text(encoding="utf-8"))
        if "--write-golden" in sys.argv:
            GOLDEN.write_bytes((json.dumps(golden_of(manifest), indent=2, sort_keys=True) + "\n").encode("utf-8"))
        elif json.loads(GOLDEN.read_text(encoding="utf-8")) != golden_of(manifest):
            f.append(f"content part differs from golden-manifest.json: {manifest['content_root']}")
        with zipfile.ZipFile(tmp / "a.zip") as z:
            infos = z.infolist()
            names = [i.filename for i in infos]
            if names != sorted(names, key=lambda s: s.encode("utf-8")):
                f.append(f"entries not in sorted order: {names}")
            odd = [i.filename for i in infos if i.date_time != (1980, 1, 1, 0, 0, 0) or i.compress_type != zipfile.ZIP_STORED
                   or (i.external_attr >> 16) != 0o100644]
            if odd:
                f.append(f"entries with another date, compression or mode: {odd}")
            for n in names:
                if n.startswith("content/") and n.endswith(".json"):
                    data = z.read(n)
                    canon = (json.dumps(json.loads(data), sort_keys=True, indent=2, ensure_ascii=False) + "\n").encode()
                    if b"\r" in data or data != canon:
                        f.append(f"{n}: not sorted-key LF JSON")
            if z.read("content/E-81/song.mid") != (HERE / "fixture-run/E-81/song.mid").read_bytes():
                f.append("MIDI bytes changed in the content part")
        roots = []
        with PP.three(bins) as p:
            for parent in ("first", "second"):
                out = p.tmp / parent / "run"
                r = p.run("run-all", "--dev-bin", PP.dev_bin(bins), "--out", str(out))
                if r.returncode or (r.doc or {}).get("outcome") != "complete":
                    f.append(f"planted run {parent}: exit {r.returncode} {r.stdout[-300:]} {r.stderr[-300:]}")
                roots.append(PP.content_root(out))
        if roots[0] is None or roots[0] != roots[1]:
            f.append(f"content roots of two uninterrupted runs differ: {roots}")
    finally:
        cleanup_temp(tmp)
    return PP.report(NAME, f, "byte-identical bundles, golden content, equal roots across runs, zip form")


if __name__ == "__main__":
    sys.exit(main())
