"""MG-795 governance.r6_cleanroom_planted_diff: a planted content byte is named with its file and first differing offset,
a removed and an added content file with the side they are missing from, an edited bundle gives `invalid_bundle`; exit
codes 2 (bad arguments), 3 (missing or non-zip bundle) and 5 (no manifest); the development clean room on a planted git
root (fresh detached worktree, pipeline run, bundle, compare) reports `identical`, removes its worktree and leaves the
main checkout's HEAD, branches, worktrees and status unchanged; a commit that does not exist gives `cleanroom_failed`
at worktree_add and leaves only the report."""
import shutil
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import cleanroom_common as C  # noqa: E402
sys.path.insert(0, str(Path(__file__).resolve().parents[4] / "tests" / "r6" / "runner"))
from tmpclean import cleanup_temp  # noqa: E402  (chore C11: temp folders removed, read-only files too)

NAME = "r6_cleanroom_planted_diff"


def rewrite(src: Path, dst: Path, change=None, drop=None):
    with zipfile.ZipFile(src) as zin, zipfile.ZipFile(dst, "w", zipfile.ZIP_STORED) as zout:
        for info in zin.infolist():
            if info.filename == drop:
                continue
            data = zin.read(info)
            if change and info.filename == change[0]:
                data = change[1](data)
            zout.writestr(info, data)


def compare(f, label, ref, cand, want, diffs=None):
    r = C.run("--reference", ref, "--candidate", cand, "--report-dir", ref.parent.parent / "report")
    doc = r.doc or {}
    if r.returncode != 0 or doc.get("outcome") != want:
        f.append(f"{label}: exit {r.returncode} outcome {doc.get('outcome')}, want {want}: {r.stderr}")
    if diffs is not None and doc.get("content_differences") != diffs:
        f.append(f"{label}: content differences {doc.get('content_differences')}, want {diffs}")
    return doc


def lifecycle(f, tmp: Path, bins):
    """The dev clean room on a planted git root that carries its own copy of scripts/experiments."""
    with C.PP.Pipeline(["E81"], bins=bins, git=False) as p:
        root = p.root
        for py in (C.REPO / "scripts" / "experiments").glob("*.py"):
            shutil.copyfile(py, root / "scripts" / "experiments" / py.name)
        p.pl.commit()
        dev = C.PP.dev_bin(bins)
        ev = root / "scripts" / "experiments" / "evidence.py"
        ref = tmp / "life" / "run"
        r = subprocess.run([sys.executable, "-I", str(ev), "run-all", "--root", str(root), "--out", str(ref),
                            "--dev-bin", dev], capture_output=True, text=True, timeout=900)
        if r.returncode != 0 or not (ref / "bundle.zip").is_file():
            f.append(f"reference run failed: exit {r.returncode}: {r.stderr[-400:]}")
            return
        git = lambda *a: subprocess.run(["git", "-C", str(root), *a], capture_output=True, text=True).stdout  # noqa
        before = (git("rev-parse", "HEAD"), git("branch", "--list"), git("worktree", "list"), git("status", "--porcelain"))
        r = C.run("--root", root, "--commit", "HEAD", "--reference", ref / "bundle.zip", "--dev-bin", dev, evidence=ev)
        doc = r.doc or {}
        if r.returncode != 0 or doc.get("outcome") != "identical":
            f.append(f"dev clean room: exit {r.returncode} outcome {doc.get('outcome')} steps {doc.get('steps')} "
                     f"diffs {doc.get('content_differences')}: {r.stderr[-400:]}")
        if doc.get("mode") != "dev" or doc.get("commit") != before[0].strip():
            f.append(f"dev clean room: mode {doc.get('mode')} commit {doc.get('commit')}")
        if not doc.get("worktree_removed") or not (doc.get("main_checkout") or {}).get("unchanged"):
            f.append(f"dev clean room: worktree_removed {doc.get('worktree_removed')} main {doc.get('main_checkout')}")
        after = (git("rev-parse", "HEAD"), git("branch", "--list"), git("worktree", "list"), git("status", "--porcelain"))
        if after != before:
            f.append(f"main checkout changed: {before} -> {after}")
        if doc.get("worktree") and (root / doc["worktree"]).exists():
            f.append("clean-room worktree folder left behind")
        cr = root / "out" / "cleanroom"
        kept = {x.name for x in cr.iterdir()}
        bad = C.run("--root", root, "--commit", "0" * 40, "--reference", ref / "bundle.zip", "--dev-bin", dev,
                    evidence=ev)
        bd = bad.doc or {}
        if bad.returncode != 0 or bd.get("outcome") != "cleanroom_failed" or bd.get("failed_step") != "worktree_add":
            f.append(f"bad commit: exit {bad.returncode} {bd.get('outcome')} {bd.get('failed_step')}: {bad.stderr}")
        left = sorted(x.name for x in cr.iterdir() if x.name not in kept and not x.name.endswith("-report"))
        if left:
            f.append(f"clean-room folders left besides reports: {left}")
        if git("status", "--porcelain") != before[3] or git("worktree", "list") != before[2]:
            f.append("bad commit changed the main checkout")


def main():
    """MG-953: the cases run once per tool (evidence.py, and mg_evidence when --evidence is given)."""
    f = []
    for tool in C.tools_from_args():
        C.TOOL["name"] = tool
        f += [f"{tool}: {x}" for x in one()]
    return C.PP.report(NAME, f, "changed byte at offset, removed/added file, invalid bundle, exits 2/3/5, dev clean "
                                "room identical with the main checkout unchanged, bad commit")


def one():
    f = []
    bins = C.PP.bins_from_args()
    tmp = Path(tempfile.mkdtemp(prefix="mg795p-"))
    try:
        ref, cand = C.pair(tmp, "byte", lambda d: C.replace(d / "E-81/result.md", b"# E81", b"# E87"))
        compare(f, "changed byte", ref, cand, "content_differs",
                [{"path": "E-81/result.md", "kind": "bytes", "offset": 4}])
        ref, cand = C.pair(tmp, "removed", lambda d: (d / "E-81/deviations.md").unlink())
        compare(f, "removed file", ref, cand, "content_differs",
                [{"path": "E-81/deviations.md", "kind": "missing_in_candidate"}])
        ref, cand = C.pair(tmp, "added", lambda d: (d / "E-81/extra.txt").write_bytes(b"planted\n"))
        compare(f, "added file", ref, cand, "content_differs",
                [{"path": "E-81/extra.txt", "kind": "missing_in_reference"}])
        ref, cand = C.pair(tmp, "invalid")
        edited = cand.parent / "edited.zip"
        rewrite(cand, edited, change=("content/plan.json", lambda d: d.replace(b"run", b"rUn", 1)))
        doc = compare(f, "edited bundle", ref, edited, "invalid_bundle")
        if not doc.get("invalid") or doc["invalid"][0].get("bundle") != "candidate":
            f.append(f"edited bundle not named: {doc.get('invalid')}")
        (tmp / "text.zip").write_text("not a zip\n", encoding="utf-8")
        rewrite(cand, tmp / "nomanifest.zip", drop="bundle-manifest.json")
        for label, args, want in (
                ("no arguments", [], 2), ("no reference", ["--candidate", cand], 2),
                ("candidate and commit", ["--reference", ref, "--candidate", cand, "--commit", "HEAD"], 2),
                ("dev-bin without commit", ["--reference", ref, "--candidate", cand, "--dev-bin", tmp], 2),
                ("missing bundle", ["--reference", ref, "--candidate", tmp / "absent.zip"], 3),
                ("not a zip", ["--reference", ref, "--candidate", tmp / "text.zip"], 3),
                ("no manifest", ["--reference", ref, "--candidate", tmp / "nomanifest.zip"], 5)):
            r = C.run(*args, "--report-dir", tmp / "rep")
            if r.returncode != want:
                f.append(f"{label}: exit {r.returncode}, want {want}")
        dev = Path(C.PP.dev_bin(bins)) if bins.get("midigenesis_studio_core") else None
        if dev is None:
            f.append("no --studio-core binary given: the clean-room lifecycle was not run")
        elif not any((dev / n).is_file() for n in ("midigenesis_ws.exe", "midigenesis_ws")):
            # the Qt-free core build has no midigenesis_ws; the pipeline run of the lifecycle needs the studio CLI
            print("skip: the dev clean-room lifecycle needs midigenesis_ws, which this build (Qt-free core) does not have")
        else:
            lifecycle(f, tmp, bins)
    finally:
        cleanup_temp(tmp)
    return f


if __name__ == "__main__":
    sys.exit(main())
