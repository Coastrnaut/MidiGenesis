"""MG-776 synthetic stand-in holdout (R6-235 tests). Never touches the real sealed set.

Builds, inside a scratch folder (the build tree's r6_holdout_standin/ or a temporary folder):
  sealed/      30 briefs, 30 target sidecars and 12 MGL songs, all synthetic, in the R6-245 layout
  repo/        a planted repository root (git) with tests/fixtures/r6/holdout/sealed.sha256 listing the sealed
               folder in the R6-245 format and, on request, an evidence-build record naming a source commit
Helpers run `python -I scripts/experiments/corpus.py holdout ...` on that root and parse the JSON answer.
"""
import argparse
import hashlib
import json
import os
import shutil
import stat
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
CORPUS = REPO / "scripts" / "experiments" / "corpus.py"
HASH_FILE = "tests/fixtures/r6/holdout/sealed.sha256"
HOLDOUT = "tests/fixtures/r6/holdout"
UNSEAL = HOLDOUT + "/unseal.json"
EVIDENCE_BUILD = "docs/lab/engineering/rounds/round6/evidence-build.json"
SONG = "MGL 1\nTEMPO {tempo}\nSECTION A 2 BARS {{ TYPE verse; ENERGY 0.5 }}\n"
BAD_SONG = "MGL 1\nTRACK A { ENGINE \n"  # unclosed block: `mgl validate` exits 4 with mgl.parse.*


def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def standin_files(invalid_song=None) -> dict:
    files = {}
    for n in range(1, 31):
        files[f"briefs/brief-{n:02d}.md"] = f"Synthetic stand-in brief {n}: a short piece in D minor.\n".encode()
        files[f"sidecars/brief-{n:02d}.targets.json"] = (json.dumps(
            {"schema": "midigenesis.r6.brief_targets.v1", "brief_id": f"brief-{n:02d}",
             "tempo_bpm": {"value": 90 + n, "stated_in_text": False}}, sort_keys=True) + "\n").encode()
    for n in range(1, 13):
        text = BAD_SONG if n == invalid_song else SONG.format(tempo=100 + n)
        files[f"songs/song-{n:02d}.mgl"] = text.encode()
    return files


def render_hash_file(files: dict) -> str:
    lines = [f"{sha256(d)}  {rel}" for rel, d in sorted(files.items())]
    return "\n".join(lines + ["set " + sha256("\n".join(lines).encode())]) + "\n"


def git(root: Path, *args, check=True):
    r = subprocess.run(["git", "-C", str(root), *args], capture_output=True, text=True, timeout=120)
    if check and r.returncode != 0:
        raise RuntimeError(f"git {' '.join(args)}: {r.stderr.strip()}")
    return r.stdout.strip()


class StandIn:
    """A scratch stand-in: `sealed` (the folder to unseal from) and `repo` (planted root, a git repository)."""

    def __init__(self, scratch=None, invalid_song=None, evidence_build=True):
        base = Path(scratch) if scratch else Path(tempfile.gettempdir())
        base.mkdir(parents=True, exist_ok=True)
        self.tmp = Path(tempfile.mkdtemp(prefix="mg776-", dir=str(base)))
        self.sealed, self.repo = self.tmp / "sealed", self.tmp / "repo"
        self.files = standin_files(invalid_song)
        for rel, data in self.files.items():
            (self.sealed / rel).parent.mkdir(parents=True, exist_ok=True)
            (self.sealed / rel).write_bytes(data)
        self.write(HASH_FILE, render_hash_file(self.files).encode())
        self.write("README.md", b"planted MG-776 root\n")
        git(self.repo, "init", "-q")
        git(self.repo, "config", "user.email", "standin@example.invalid")
        git(self.repo, "config", "user.name", "standin")
        git(self.repo, "config", "core.autocrlf", "false")
        self.source_commit = self.commit("planted root before the freeze")
        if evidence_build:
            self.freeze()

    def write(self, rel, data: bytes):
        p = self.repo / rel
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes(data)
        return p

    def commit(self, message) -> str:
        git(self.repo, "add", "-A")
        git(self.repo, "commit", "-q", "--allow-empty", "-m", message)
        return git(self.repo, "rev-parse", "HEAD")

    def freeze(self, source_commit=None):
        """Record the evidence build (MG-769 stand-in) naming the current commit as its source commit."""
        self.source_commit = source_commit or self.source_commit
        self.write(EVIDENCE_BUILD, (json.dumps({"schema": "midigenesis.r6.evidence_build.v1",
                                                "source_commit": self.source_commit}, indent=1) + "\n").encode())
        return self.commit("evidence build record")

    def run(self, *args):
        cmd = [sys.executable, "-I", str(CORPUS), "holdout", *args, "--root", str(self.repo)]
        r = subprocess.run(cmd, capture_output=True, text=True, timeout=300, cwd=str(self.tmp))
        try:
            r.doc = json.loads(r.stdout) if r.stdout.strip() else None
        except ValueError:
            r.doc = None
        return r

    def unseal(self, midigenesis, source=None):
        return self.run("unseal", "--from", str(source or self.sealed), "--midigenesis", str(midigenesis))

    def holdout_files(self):
        root = self.repo / HOLDOUT
        return sorted(p.relative_to(root).as_posix() for p in root.rglob("*") if p.is_file())

    def close(self):
        def writable(func, path, _exc):  # git object files are read-only on Windows
            os.chmod(path, stat.S_IWRITE)
            func(path)
        shutil.rmtree(self.tmp, onexc=writable) if sys.version_info >= (3, 12) else shutil.rmtree(self.tmp, onerror=writable)

    def __enter__(self):
        return self

    def __exit__(self, *exc):
        self.close()
        return False


def args(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--midigenesis", required=True)
    ap.add_argument("--studio-core")
    ap.add_argument("--scratch")
    a = ap.parse_args(argv)
    a.midigenesis = str(Path(a.midigenesis).resolve())
    a.scratch = str(Path(a.scratch).resolve()) if a.scratch else None
    return a


class Checks:
    def __init__(self, name):
        self.name, self.failures, self.count = name, [], 0

    def expect(self, cond, what):
        self.count += 1
        if not cond:
            self.failures.append(what)
            print("FAIL:", what)

    def done(self) -> int:
        if self.failures:
            print(f"{self.name}: {len(self.failures)} of {self.count} checks failed")
            return 1
        print(f"{self.name}: OK ({self.count} checks)")
        return 0


def plant_unsealed(root: Path, files: dict, excluded=()):
    """MG-800/MG-817 dry runs: make `root` (a planted entry root) a git repository whose holdout folder holds `files`
    ({"songs/x.mgl" | "briefs/..." | "sidecars/...": bytes}, synthetic stand-ins only) as `corpus.py holdout verify`
    accepts them: sealed.sha256, an evidence-build record naming the first commit, the copied files and an unseal
    record committed after it. `excluded` lists unseal-record exclusions ({"file", "code"})."""
    root = Path(root)

    def put(rel, data: bytes):
        p = root / rel
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes(data)

    put(HASH_FILE, render_hash_file(files).encode())
    git(root, "init", "-q")
    git(root, "config", "user.email", "standin@example.invalid")
    git(root, "config", "user.name", "standin")
    git(root, "config", "core.autocrlf", "false")
    git(root, "add", "-A")
    git(root, "commit", "-q", "-m", "planted root before the freeze")
    source = git(root, "rev-parse", "HEAD")
    put(EVIDENCE_BUILD, (json.dumps({"schema": "midigenesis.r6.evidence_build.v1", "source_commit": source},
                                    indent=1) + "\n").encode())
    for rel, data in files.items():
        put(f"{HOLDOUT}/{rel}", data)
    set_hash = render_hash_file(files).split()[-1]
    put(UNSEAL, (json.dumps({"schema": "midigenesis.r6.holdout_unseal.v1", "feature": "MG-776", "files": len(files),
                             "set_sha256": set_hash, "evidence_source_commit": source, "excluded": list(excluded)},
                            indent=1) + "\n").encode())
    git(root, "add", "-A")
    git(root, "commit", "-q", "-m", "unseal the stand-in holdout")
    return source
