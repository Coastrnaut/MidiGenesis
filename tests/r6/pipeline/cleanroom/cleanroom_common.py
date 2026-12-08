"""MG-795 helpers for the clean-room tests: bundle pairs built from the MG-791 synthetic run folder (the candidate's
copy changed by a planted edit) and a runner for `evidence.py cleanroom`. Everything lives in a temporary folder."""
import json
import shutil
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[3]
FIXTURE_RUN = HERE.parent / "bundle" / "fixture-run"
sys.path.insert(0, str(HERE.parent / "orchestrator"))
import pipeline_plant as PP  # noqa: E402,F401  (report, bins_from_args, Pipeline)
EVIDENCE = PP.EVIDENCE  # MG-964: the pre-MG-964 evidence.py (tests/r6/runner/oracle_evidence.py)


# MG-953: `cleanroom` goes to evidence.py (TOOL "python") or to `mg_evidence cleanroom` (TOOL "evidence", the
# --evidence EXE argument). evidence.py's root defaults to its own repository, mg_evidence's to the current folder, so
# the new tool gets `--root` of the repository when the call names none.
TOOL = {"name": "python", "exe": None}


def tools_from_args(argv=None):
    """["python"], plus "evidence" when --evidence EXE is given."""
    import argparse
    ap = argparse.ArgumentParser()
    ap.add_argument("--evidence")
    a, _ = ap.parse_known_args(argv)
    TOOL["exe"] = a.evidence
    return ["python"] + (["evidence"] if a.evidence else [])


def run(*args, evidence=EVIDENCE, cwd=None):
    """Run `evidence.py cleanroom ...` (or `mg_evidence cleanroom ...`); returns CompletedProcess with .doc (the JSON on
    stdout or None)."""
    args = [str(x) for x in args]
    if TOOL["name"] == "evidence":
        cmd = [TOOL["exe"], "cleanroom", *args] + ([] if "--root" in args else ["--root", str(REPO)])
    else:
        cmd = [sys.executable, "-I", str(evidence), "cleanroom", *args]
    r = subprocess.run(cmd, capture_output=True, text=True, timeout=900, cwd=cwd)
    try:
        r.doc = json.loads(r.stdout) if r.stdout.strip() else None
    except ValueError:
        r.doc = None
    return r


def bundle(folder: Path) -> Path:
    r = subprocess.run([sys.executable, "-I", str(EVIDENCE), "bundle", str(folder)], capture_output=True, text=True,
                       timeout=300)
    if r.returncode != 0:
        raise RuntimeError(f"bundle {folder}: {r.stderr}")
    return folder / "bundle.zip"


def pair(tmp: Path, label: str, plant=None):
    """Two bundles of the fixture run folder (same folder name, different parents); `plant(run_dir)` edits the
    candidate's copy first. Returns (reference zip, candidate zip)."""
    out = []
    for side in ("ref", "cand"):
        d = tmp / label / side / "fixture-run"
        shutil.copytree(FIXTURE_RUN, d)
        if side == "cand" and plant:
            plant(d)
        out.append(bundle(d))
    return out[0], out[1]


def replace(path: Path, old: bytes, new: bytes):
    data = path.read_bytes()
    if old not in data:
        raise RuntimeError(f"{path.name}: {old!r} not found")
    path.write_bytes(data.replace(old, new, 1))


def summary(doc) -> dict:
    """The part of a report the golden file pins."""
    return {k: doc.get(k) for k in ("outcome", "content_differences", "environment_differences")}
