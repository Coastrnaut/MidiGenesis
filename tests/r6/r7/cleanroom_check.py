"""MG-953 evidence.r7_cleanroom: `mg_evidence cleanroom` against evidence.py cleanroom (the oracle).

Row O7 (compare mode): bundle pairs built from the MG-791 synthetic fixture run folder (identical, one planted content
byte, volatile fields only, an edited bundle) and the usage and input failures; both tools' report files byte for
byte, the same exit codes. Commit mode: the development clean room on a planted git root (MG-786 entry E81, the
repository's scripts/experiments copied in, committed) with the slot binaries, run by both tools one after the other
(the clean-room folder removed between them); the reports must be equal apart from the run-id timestamp in `worktree`
(declared volatile). Planted failures: a commit that does not exist, a reference with one changed content byte, a
committed broken registry (run_all fails), registered mode on a root whose CMakePresets.json has no matching preset
(configure exit 5, nothing built) and a missing reference (exit 3). One planted failing verdict (a changed report byte)
must be reported. Planted roots and synthetic fixtures only; never registered inputs, never out/r6-holdout. Prints
`r7_cleanroom: OK` only when everything held."""
import argparse
import json
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
sys.path.insert(0, str(REPO / "tests" / "r6" / "pipeline" / "cleanroom"))
import cleanroom_common as C  # noqa: E402
sys.path.insert(0, str(REPO / "tests" / "r6" / "runner"))
from tmpclean import cleanup_temp  # noqa: E402
import oracle_evidence  # noqa: E402

FAIL, COUNT = [], [0]
STAMP = re.compile(r"cleanroom-\d{8}T\d{6}Z-")
ENV_JSON = re.compile(r'"environment_differences": \[.*?\n  \]|"environment_differences": \[\]', re.S)
ENV_MD = re.compile(r"## Environment differences\n\n(?:- .*\n)*")


def expect(cond, what):
    COUNT[0] += 1
    if not cond:
        FAIL.append(what)
        print("FAIL", what)
    return cond


def both(name, args, ev, report_root, want_exit=None, root=None):
    """Both tools with the same arguments, each into its own report folder; returns {tool: (proc, report bytes)}."""
    res = {}
    for tool in ("python", "evidence"):
        C.TOOL["name"], C.TOOL["exe"] = tool, ev
        if root is not None and (root / "out").exists():
            shutil.rmtree(root / "out")
        rep = report_root / f"{name}-{tool}"
        extra = ["--root", str(root)] if root is not None else []
        evidence = (root / "scripts/experiments/evidence.py") if root is not None else C.EVIDENCE
        r = C.run(*args, "--report-dir", rep, *extra, evidence=evidence)
        data = b"".join((rep / n).read_bytes() for n in ("cleanroom-report.json", "cleanroom-report.md")
                        if (rep / n).is_file())
        text = STAMP.sub("cleanroom-STAMP-", data.decode("utf-8"))
        if root is not None:  # commit mode: the environment part records the driver (declared code identity)
            text = ENV_JSON.sub('"environment_differences": "ENV"', text)
            text = ENV_MD.sub("## Environment differences\n\nENV\n", text)
        res[tool] = (r, text.encode("utf-8"))
    (ro, do), (rn, dn) = res["python"], res["evidence"]
    expect(ro.returncode == rn.returncode, f"{name}: exit old {ro.returncode} new {rn.returncode}: {rn.stderr[-400:]}")
    if want_exit is not None:
        expect(rn.returncode == want_exit, f"{name}: exit {rn.returncode}, want {want_exit}: {rn.stderr[-300:]}")
    expect(do == dn, f"{name}: report files differ: {first_diff(do, dn)}")
    if ro.returncode != 0:
        expect(ro.stderr.strip().splitlines()[-1:] == rn.stderr.strip().splitlines()[-1:] or ro.returncode == 2,
               f"{name}: error line old {ro.stderr.strip()[-200:]!r} new {rn.stderr.strip()[-200:]!r}")
    return res


def first_diff(a: bytes, b: bytes) -> str:
    la, lb = a.decode("utf-8", "replace").splitlines(), b.decode("utf-8", "replace").splitlines()
    for i in range(max(len(la), len(lb))):
        x, y = (la[i] if i < len(la) else "<none>"), (lb[i] if i < len(lb) else "<none>")
        if x != y:
            return f"line {i + 1}: old {x[:200]!r} new {y[:200]!r}"
    return "same lines"


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--evidence", required=True)
    ap.add_argument("--midigenesis", required=True)
    ap.add_argument("--studio-core", required=True)
    a = ap.parse_args(argv)
    ev = a.evidence
    bins = {"midigenesis": a.midigenesis, "midigenesis_studio_core": a.studio_core}
    tmp = Path(tempfile.mkdtemp(prefix="mg953-"))
    try:
        # O7: compare mode
        ref, cand = C.pair(tmp, "identical")
        both("identical", ["--reference", ref, "--candidate", cand], ev, tmp, 0)
        ref, cand = C.pair(tmp, "byte", lambda d: C.replace(d / "E-81/result.md", b"# E81", b"# E87"))
        res = both("one content byte", ["--reference", ref, "--candidate", cand], ev, tmp, 0)
        expect(b'"outcome": "content_differs"' in res["evidence"][1], "one content byte: not content_differs")
        ref, cand = C.pair(tmp, "volatile", lambda d: C.replace(d / "run.log", b"2026-12-05T10:00:00Z",
                                                                  b"2026-12-06T23:59:59Z"))
        both("volatile only", ["--reference", ref, "--candidate", cand], ev, tmp, 0)
        ref, cand = C.pair(tmp, "invalid")
        sys.path.insert(0, str(REPO / "tests" / "r6" / "pipeline" / "cleanroom"))
        import test_cleanroom_planted_diff as PD  # noqa: E402
        edited = cand.parent / "edited.zip"
        PD.rewrite(cand, edited, change=("content/plan.json", lambda d: d.replace(b"run", b"rUn", 1)))
        res = both("edited bundle", ["--reference", ref, "--candidate", edited], ev, tmp, 0)
        expect(b'"outcome": "invalid_bundle"' in res["evidence"][1], "edited bundle: not invalid_bundle")
        for label, args, want in (("no reference", ["--candidate", cand], 2),
                                  ("candidate and commit", ["--reference", ref, "--candidate", cand, "--commit", "HEAD"], 2),
                                  ("dev-bin without commit", ["--reference", ref, "--candidate", cand, "--dev-bin", tmp], 2),
                                  ("missing bundle", ["--reference", ref, "--candidate", tmp / "absent.zip"], 3)):
            both(label, args, ev, tmp, want)
        # planted failing verdict: one changed report byte must be reported
        data = res["evidence"][1]
        expect(data != data.replace(b"invalid_bundle", b"invalid_bundlE", 1), "planted report byte not reported")

        # commit mode: the development clean room on a planted git root
        dev = C.PP.dev_bin(bins)
        with C.PP.Pipeline(["E81"], bins=bins, git=False) as p:
            root = p.root
            # MG-964: the pre-MG-964 scripts/experiments (tests/r6/runner/oracle_evidence.py), so the python pass runs
            # the old evidence.py rather than the forwarding one
            for py in oracle_evidence.library().glob("*.py"):
                shutil.copyfile(py, root / "scripts" / "experiments" / py.name)
            p.pl.commit()
            refrun = tmp / "life" / "run"
            r = subprocess.run([sys.executable, "-I", str(root / "scripts/experiments/evidence.py"), "run-all", "--root",
                                str(root), "--out", str(refrun), "--dev-bin", dev], capture_output=True, text=True,
                               timeout=900)
            if expect(r.returncode == 0 and (refrun / "bundle.zip").is_file(), f"reference run: {r.stderr[-300:]}"):
                rb = refrun / "bundle.zip"
                res = both("dev clean room", ["--commit", "HEAD", "--reference", rb, "--dev-bin", dev], ev, tmp, 0, root)
                doc = res["evidence"][0].doc or {}
                expect(doc.get("outcome") == "identical" and doc.get("worktree_removed") is True and
                       (doc.get("main_checkout") or {}).get("unchanged") is True,
                       f"dev clean room: {doc.get('outcome')} {doc.get('steps')} {doc.get('worktree_removed')}")
                res = both("missing commit", ["--commit", "0" * 40, "--reference", rb, "--dev-bin", dev], ev, tmp, 0, root)
                expect((res["evidence"][0].doc or {}).get("failed_step") == "worktree_add", "missing commit: failed_step")
                # a reference with one changed content byte
                bref = tmp / "life-byte" / "run"
                shutil.copytree(refrun, bref)
                md = bref / "E-81" / "result.md"
                md.write_bytes(md.read_bytes() + b"\nplanted content byte\n")
                (bref / "bundle.zip").unlink()
                C.bundle(bref)
                res = both("changed reference", ["--commit", "HEAD", "--reference", bref / "bundle.zip", "--dev-bin", dev],
                           ev, tmp, 0, root)
                expect((res["evidence"][0].doc or {}).get("outcome") == "content_differs", "changed reference: outcome")
                both("missing reference", ["--commit", "HEAD", "--reference", tmp / "absent.zip", "--dev-bin", dev],
                     ev, tmp, 3, root)
                # registered mode: no matching preset, so configure exits 5 before any build
                (root / "CMakePresets.json").write_text(json.dumps({"version": 6, "configurePresets": [],
                                                                    "buildPresets": []}), encoding="utf-8")
                p.pl.commit()
                res = both("no preset", ["--commit", "HEAD", "--reference", rb], ev, tmp, 0, root)
                steps = (res["evidence"][0].doc or {}).get("steps") or []
                expect({"name": "configure", "exit_code": 5} in steps, f"no preset: steps {steps}")
                # a committed broken registry: run_all fails
                (root / "scripts/experiments/evidence_registry.json").write_text("{broken", encoding="utf-8")
                p.pl.commit()
                res = both("broken registry", ["--commit", "HEAD", "--reference", rb, "--dev-bin", dev], ev, tmp, 0, root)
                expect((res["evidence"][0].doc or {}).get("failed_step") == "run_all", "broken registry: failed_step")
    finally:
        cleanup_temp(tmp)
    if FAIL:
        print(f"r7_cleanroom: FAILED ({len(FAIL)} of {COUNT[0]} checks)")
        return 1
    print(f"r7_cleanroom: OK ({COUNT[0]} checks)")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
