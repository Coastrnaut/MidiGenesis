"""Planted roots for the Round 6 experiment-feature tests (MG-777 E14, MG-778 E13, MG-779 E15).

A temporary tree laid out like the repository that holds ONE real preregistered entry verbatim (its section of
docs/lab/round6/experiments-r6.md and an Index row with its real sha256, frozen with scripts/experiments/freeze.py),
a copy of the entry's analysis folder scripts/experiments/eNN/, the fixture manifest and any extra files the test
names. The repository's runner runs on it in dry mode with the slot's binaries (`--dev-bin`), never of record.
Nothing here writes to the repository.
"""
import argparse
import json
import os
import shutil
import stat
import subprocess
import sys
import tempfile
from pathlib import Path

REPO = Path(__file__).resolve().parents[3]
RUNNER = REPO / "scripts" / "experiments" / "run_experiment.py"
EXPERIMENTS = "docs/lab/round6/experiments-r6.md"
sys.path.insert(0, str(REPO / "scripts" / "experiments"))
import freeze  # noqa: E402


def args(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--midigenesis")
    ap.add_argument("--studio-core")
    a, _ = ap.parse_known_args(argv)
    a.dev_bin = str(Path(a.studio_core).resolve().parent) if a.studio_core else None
    return a


def real_entry(eid: str):
    """(entry text, Index row) of a preregistered entry, byte-for-byte from the repository."""
    text = freeze.read_text_lf(REPO / EXPERIMENTS)
    row = next(ln for ln in text.split("\n") if ln.startswith(f"| [{eid}](#"))
    return freeze.entry_texts(text)[eid], row


class EntryRoot:
    """A planted root with one real entry; `files` maps repository-relative paths to copy (or bytes to write)."""

    def __init__(self, eid: str, files=None, analysis=True, recorded=False):
        self.eid, self.nn = eid, eid[1:].zfill(2)
        self.tmp = Path(tempfile.mkdtemp(prefix=f"r6-{eid.lower()}-"))
        self.root = self.tmp / "root"
        body, row = real_entry(eid)
        self.entry_sha256 = freeze.sha256_text(body)
        head = "# Planted experiments file\n\n## Index\n\n| Entry | Title | Weight | Family | Moves | Features | Cost | sha256 |\n" \
               "|---|---|---|---|---|---|---|---|\n"
        self.write(EXPERIMENTS, (head + row + "\n\n" + body + "\n").encode("utf-8"))
        for rel in ("docs/lab/engineering/rounds/round6/claim-table-rules.md", "tests/fixtures/r6/manifest.json"):
            self.copy(rel)
        if analysis:
            src = REPO / "scripts" / "experiments" / f"e{self.nn}"
            for f in sorted(src.glob("*.py")):
                self.copy(f.relative_to(REPO).as_posix())
        for rel, data in (files or {}).items():
            if isinstance(data, (bytes, str)):
                self.write(rel, data.encode("utf-8") if isinstance(data, str) else data)
            else:
                self.copy(rel)
        if recorded:  # the entry's hash as the repository recorded it: freeze never re-judges a recorded entry (MG-809)
            rec = json.loads((REPO / freeze.FROZEN).read_text(encoding="utf-8"))
            self.write(freeze.FROZEN, json.dumps({"schema": rec["schema"], "runner_version": rec["runner_version"],
                                                  "entries": {eid: rec["entries"][eid]},
                                                  "claim_table_rules": {"path": freeze.RULES, "sha256": None}},
                                                 indent=2, sort_keys=True).encode("utf-8"))
        code, msgs = freeze.write(self.root)
        if code != 0:
            raise RuntimeError(f"planted freeze failed: {msgs}")

    def write(self, rel, data: bytes):
        p = self.root / rel
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes(data)
        return p

    def copy(self, rel):
        p = self.root / rel
        p.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(REPO / rel, p)
        return p

    def run(self, *extra, dev_bin=None, timeout=900):
        """Dry run of the entry through the repository's runner; returns (CompletedProcess, result dict or None)."""
        cmd = [sys.executable, "-I", str(RUNNER), self.eid, "--root", str(self.root)]
        if dev_bin:
            cmd += ["--dev-bin", str(dev_bin)]
        r = subprocess.run(cmd + list(extra), capture_output=True, text=True, timeout=timeout, cwd=str(self.tmp))
        res = self.out / "result.json"
        return r, (json.loads(res.read_text(encoding="utf-8")) if res.is_file() else None)

    @property
    def out(self) -> Path:
        return self.root / "out" / "r6-dry" / f"E-{self.nn}"

    def attempts(self) -> list:
        p = self.out / "attempts.jsonl"
        return [json.loads(x) for x in p.read_text(encoding="utf-8").splitlines() if x.strip()] if p.is_file() else []

    def close(self):
        def writable(func, path, _exc):
            os.chmod(path, stat.S_IWRITE)
            func(path)
        if sys.version_info >= (3, 12):
            shutil.rmtree(self.tmp, onexc=writable)
        else:
            shutil.rmtree(self.tmp, onerror=writable)

    def __enter__(self):
        return self

    def __exit__(self, *exc):
        self.close()
        return False


class Checks:
    def __init__(self, name):
        self.name, self.failures, self.count = name, [], 0

    def expect(self, cond, what):
        self.count += 1
        if not cond:
            self.failures.append(what)
            print("FAIL:", what)
        return cond

    def done(self) -> int:
        if self.failures:
            print(f"{self.name}: {len(self.failures)} of {self.count} checks failed")
            return 1
        print(f"{self.name}: OK ({self.count} checks)")
        return 0
