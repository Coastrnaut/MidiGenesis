"""MG-652: private temporary git repositories with planted ledgers, specs and branches (stdlib only, offline)."""
from __future__ import annotations

import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "tests" / "r6" / "runner"))
from tmpclean import cleanup_temp  # noqa: E402  (chore C11: temp folders removed, read-only files too)

ROOT = Path(__file__).resolve().parents[3]
SCRIPTS = ROOT / "scripts"
ENV = dict(os.environ, GIT_AUTHOR_NAME="planted", GIT_AUTHOR_EMAIL="planted@example.invalid",
           GIT_COMMITTER_NAME="planted", GIT_COMMITTER_EMAIL="planted@example.invalid", GIT_CONFIG_NOSYSTEM="1")


class Repo:
    def __init__(self):
        self.path = Path(tempfile.mkdtemp(prefix="mg652-"))
        self.git("init", "-q", "-b", "main")
        self.git("config", "core.autocrlf", "false")
        self.git("config", "commit.gpgsign", "false")

    def git(self, *args: str) -> str:
        p = subprocess.run(["git", *args], cwd=self.path, capture_output=True, text=True, env=ENV)
        if p.returncode:
            raise RuntimeError(f"git {args}: {p.stderr}")
        return p.stdout.strip()

    def write(self, rel: str, text: str) -> None:
        p = self.path / rel
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(text, encoding="utf-8", newline="\n")

    def remove(self, rel: str) -> None:
        (self.path / rel).unlink()

    def commit(self, msg: str = "c") -> str:
        self.git("add", "-A")
        self.git("commit", "-q", "--allow-empty", "-m", msg)
        return self.git("rev-parse", "HEAD")

    def ledger(self, features: list[dict]) -> None:
        self.write(".autonomy/ledger.json", json.dumps({"features": features}, indent=2) + "\n")

    def spec(self, fid: str, checklist: str = "- [x] CHK001 ok\n") -> str:
        sp = f"specs/{fid[3:]}-{fid.lower()}-planted"
        self.write(f"{sp}/spec.md", f"# {fid}\n\n- **FR-001**: planted.\n")
        self.write(f"{sp}/plan.md", f"# plan {fid}\n")
        self.write(f"{sp}/tasks.md", "- [x] T001 done\n")
        self.write(f"{sp}/checklists/requirements.md", checklist)
        return sp

    def run(self, script: str, *args: str, env: dict | None = None) -> subprocess.CompletedProcess:
        return subprocess.run([sys.executable, "-I", str(SCRIPTS / script), *args], cwd=self.path, capture_output=True,
                              text=True, env=env or ENV)

    def close(self) -> None:
        cleanup_temp(self.path)


def feature(fid: str, sp: str, state: str = "pass", rev: str | None = None, **over) -> dict:
    f = {"id": fid, "state": state, "spec_path": sp, "source_revision": rev, "attempts": 1 if state == "pass" else 0,
         "checks": [{"name": "test-release", "run_id": "20261201T000000Z", "exit_code": 0}] if state == "pass" else [],
         "notes": [], "started_utc": None}
    f.update(over)
    return f


def gated_repo(fid: str = "MG-700") -> tuple[Repo, str, str]:
    """A repo whose main has one pass feature gated at its first commit; returns (repo, spec_path, gated revision)."""
    r = Repo()
    sp = r.spec(fid)
    r.write("src/a.txt", "a\n")
    rev = r.commit("feature")
    r.ledger([feature(fid, sp, rev=rev)])
    r.commit("ledger: record")
    return r, sp, rev
