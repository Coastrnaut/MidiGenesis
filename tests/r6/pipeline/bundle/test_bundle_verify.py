"""MG-791 governance.r6_bundle_verify: `evidence.py verify` passes an untouched bundle; a changed run-folder byte changes
the content root; a changed, removed or added zip entry and an edited content root are each named with outcome
bundle_mismatch (exit 0); a missing path or a file that is not a zip exits 3, a zip without bundle-manifest.json 5."""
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

NAME = "r6_bundle_verify"


def rewrite(src: Path, dst: Path, change=None, drop=None, add=None):
    """A copy of a bundle zip with one entry changed (bytes -> bytes), dropped or added."""
    with zipfile.ZipFile(src) as zin, zipfile.ZipFile(dst, "w", zipfile.ZIP_STORED) as zout:
        for info in zin.infolist():
            if info.filename == drop:
                continue
            data = zin.read(info)
            if change and info.filename == change[0]:
                data = change[1](data)
            zout.writestr(info, data)
        if add:
            zout.writestr(add, b"planted\n")


def main():
    f = []
    tmp = Path(tempfile.mkdtemp(prefix="mg791v-"))
    try:
        run = tmp / "fixture-run"
        shutil.copytree(HERE / "fixture-run", run)
        with PP.Pipeline(["E81"], git=False) as p:
            r = p.run("bundle", str(run))
            first = (r.doc or {}).get("content_root")
            z = run / "bundle.zip"

            def verify(path, want_exit=0):
                v = p.run("verify", str(path))
                if v.returncode != want_exit:
                    f.append(f"verify {path.name}: exit {v.returncode}, want {want_exit}: {v.stderr}")
                return v.doc or {}

            if verify(z).get("outcome") != "verified":
                f.append("untouched bundle not verified")
            plan = run / "plan.json"
            plan.write_bytes(plan.read_bytes().replace(b'"E81"', b'"E82"', 1))
            if p.run("bundle", str(run), "--out", str(tmp / "changed.zip")).doc.get("content_root") == first:
                f.append("a changed content byte left the content root unchanged")
            cases = {
                "changed": (dict(change=("content/plan.json", lambda d: d.replace(b"run", b"rUn", 1))),
                            {"path": "content/plan.json", "reason": "sha256"}),
                "removed": (dict(drop="content/E-81/result.json"),
                            {"path": "content/E-81/result.json", "reason": "missing"}),
                "added": (dict(add="content/extra.txt"), {"path": "content/extra.txt", "reason": "unlisted"}),
                "root": (dict(change=("bundle-manifest.json", lambda d: json.dumps(
                    dict(json.loads(d), content_root="0" * 64)).encode())), {"path": "content_root", "reason": "root"}),
            }
            for label, (kw, want) in cases.items():
                dst = tmp / f"{label}.zip"
                rewrite(z, dst, **kw)
                doc = verify(dst)
                if doc.get("outcome") != "bundle_mismatch" or want not in doc.get("mismatches", []):
                    f.append(f"{label}: {doc.get('outcome')} {doc.get('mismatches')}")
            verify(tmp / "absent.zip", 3)
            (tmp / "text.zip").write_text("not a zip\n", encoding="utf-8")
            verify(tmp / "text.zip", 3)
            rewrite(z, tmp / "nomanifest.zip", drop="bundle-manifest.json")
            verify(tmp / "nomanifest.zip", 5)
            if p.run("verify").returncode != 2:
                f.append("verify without a bundle is not a usage error")
            # spec edge cases: empty folder and a file path are io errors; odd files are kept, never dropped
            (tmp / "empty").mkdir()
            for bad in (tmp / "empty", tmp / "text.zip"):
                if p.run("bundle", str(bad)).returncode != 3:
                    f.append(f"bundle {bad.name}: not exit 3")
            odd = tmp / "odd"
            odd.mkdir()
            raw = b"\xff\xfe\x00latin\xe9\r\n"
            (odd / "blob.txt").write_bytes(raw)
            (odd / "broken.json").write_bytes(b"{not json\r\n")
            (odd / "näme.md").write_bytes(b"x\n")
            b = p.run("bundle", str(odd))
            if b.returncode != 0:
                f.append(f"bundle odd: exit {b.returncode}: {b.stderr}")
            else:
                with zipfile.ZipFile(odd / "bundle.zip") as zz:
                    if zz.read("content/blob.txt") != raw:
                        f.append("non-UTF-8 file not stored byte-for-byte")
                    if zz.read("content/broken.json") != b"{not json\n":
                        f.append("unparsable JSON not kept as canonical text")
                    info = zz.getinfo("content/näme.md")
                    if not info.flag_bits & 0x800:
                        f.append("non-ASCII name stored without the UTF-8 flag")
    finally:
        cleanup_temp(tmp)
    return PP.report(NAME, f, "verified, changed/removed/added entry and edited root named, exit 3/3/5/2")


if __name__ == "__main__":
    sys.exit(main())
