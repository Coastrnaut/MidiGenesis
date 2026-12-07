"""MG-769 (R6-230) planted repositories for the evidence-build checks.

Builds small git repositories under the --scratch folder: a `main` branch with commits touching chosen paths, a
planted ledger whose MG-769 entry has N predecessors with gated revisions, the freeze-preconditions and parser-inputs
records, and planted evidence-build records shaped as data-model.md says. Helpers run
`python -I scripts/experiments/evidence.py build-freeze|build-check ... --root <planted repo>` and parse the JSON.
Stdlib only; offline; the real sealed holdout is never opened.
"""
import argparse
import json
import shutil
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
EVIDENCE = REPO / "scripts" / "experiments" / "evidence.py"
RECORD = "docs/lab/engineering/rounds/round6/evidence-build.json"
PRECONDITIONS = "docs/lab/engineering/rounds/round6/evidence-build-preconditions.json"
PARSER_INPUTS = "docs/lab/engineering/rounds/round6/parser-inputs.json"
LEDGER = ".autonomy/ledger.json"
LATER = ("MG-890", "MG-891", "MG-894", "MG-895")
CLIS = {"release": ["midigenesis", "midigenesis_ws", "midigenesis_ws_mcp", "midigenesis_studio_core"],
        "core-release": ["midigenesis", "midigenesis_studio_core"],
        "fp-fast-probe": ["midigenesis", "midigenesis_ws", "midigenesis_ws_mcp", "midigenesis_studio_core"]}
COMPILER = "MSVC 19.51.36260.0"


def args(argv=None, bins=False):
    ap = argparse.ArgumentParser()
    ap.add_argument("--scratch", required=True)
    if bins:
        ap.add_argument("--midigenesis", required=True)
        ap.add_argument("--studio-core", required=True)
    return ap.parse_args(argv)


def git(root: Path, *a, check=True):
    r = subprocess.run(["git", "-C", str(root), *a], capture_output=True, text=True, timeout=120)
    if check and r.returncode != 0:
        raise RuntimeError(f"git {' '.join(a)}: {r.stderr.strip()}")
    return r.stdout.strip()


class Repo:
    """A planted git repository on branch main."""

    def __init__(self, scratch: Path, name: str):
        self.root = scratch / name
        if self.root.exists():
            shutil.rmtree(self.root, onerror=lambda f, p, e: (Path(p).chmod(0o666), f(p)))
        self.root.mkdir(parents=True)
        git(self.root, "init", "-q", "-b", "main")
        for k, v in (("user.name", "planted"), ("user.email", "planted@example.invalid"), ("core.autocrlf", "false"),
                     ("commit.gpgsign", "false")):
            git(self.root, "config", k, v)

    def write(self, rel: str, text):
        p = self.root / rel
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes(text.encode("utf-8") if isinstance(text, str) else text)

    def write_json(self, rel: str, doc):
        self.write(rel, json.dumps(doc, indent=2, sort_keys=True) + "\n")

    def commit(self, files=None, msg="planted") -> str:
        for rel, text in (files or {}).items():
            self.write(rel, text)
        git(self.root, "add", "-A")
        git(self.root, "commit", "-q", "--allow-empty", "-m", msg)
        return git(self.root, "rev-parse", "HEAD")

    def head(self) -> str:
        return git(self.root, "rev-parse", "HEAD")

    def side_commit(self, branch="side") -> str:
        """A commit on another branch, never merged into main; main stays checked out."""
        git(self.root, "checkout", "-q", "-b", branch)
        sha = self.commit({f"docs/{branch}.md": "side\n"}, "side commit")
        git(self.root, "checkout", "-q", "main")
        return sha

    def run(self, *a):
        return run(self.root, *a)


def run(root: Path, *a):
    """(exit code, parsed JSON stdout or None, stdout, stderr) of evidence.py with --root."""
    r = subprocess.run([sys.executable, "-I", str(EVIDENCE), *a, "--root", str(root)], capture_output=True,
                       text=True, timeout=300)
    try:
        doc = json.loads(r.stdout[:r.stdout.rfind("}") + 1]) if "{" in r.stdout else None
    except ValueError:
        doc = None
    return r.returncode, doc, r.stdout, r.stderr


def ledger(preds, revisions: dict, states=None, extra=()) -> dict:
    """A ledger whose MG-769 lists `preds`; revisions[id] is its source_revision (None: none), states[id] its state
    (default pass). `extra` adds ids (the later preconditions) that are not predecessors."""
    states = states or {}
    feats = [{"id": i, "state": states.get(i, "pass"), "source_revision": revisions.get(i)}
             for i in list(preds) + [e for e in extra if e not in preds]]
    feats.append({"id": "MG-769", "state": "pending", "source_revision": None, "predecessors": list(preds)})
    return {"schema": "planted", "features": feats}


def preds(n: int) -> list:
    return [f"MG-{600 + k:03d}" for k in range(1, n + 1)]


def preconditions(ids=LATER) -> dict:
    return {"schema": "midigenesis.r6.evidence_build_preconditions.v1", "source": "planted",
            "ids": [{"id": i, "why": "planted"} for i in ids]}


def parser_inputs(merge_commit: str, tempo="merged") -> dict:
    return {"schema": "midigenesis.r6.parser_inputs/1",
            "prompt_key_parser_fix": {"branch": "fix/key", "decision": "merged", "merge_commit": merge_commit,
                                      "commit_checked": merge_commit},
            "prompt_tempo_parser_fix": {"branch": "fix/tempo", "decision": tempo,
                                        "merge_commit": merge_commit if tempo == "merged" else None,
                                        "commit_checked": merge_commit}}


def config(name: str, commit: str) -> dict:
    fast = name == "fp-fast-probe"
    return {"preset": "windows-msvc-core" if name == "core-release" else "windows-msvc",
            "named_as": {"release": "windows-msvc-release", "core-release": "windows-msvc-core-release",
                         "fp-fast-probe": "windows-msvc-release with /fp:fast"}[name],
            "configure_command": f"cmake -S src --preset windows-msvc -B trees/{name}",
            "build_command": f"cmake --build trees/{name} --config Release -j 8 --target midigenesis",
            "extra_flags": "CXXFLAGS=/fp:fast" if fast else "",
            "compile_flags": ("/fp:fast " if fast else "") + "/DWIN32 /D_WINDOWS /EHsc /O2 /Ob2 /DNDEBUG",
            "build_type": "Release", "fp_mode": "fast" if fast else "precise", "qt": name != "core-release",
            "compiler": COMPILER, "engine_version": "midigenesis 0.1.0", "clis": CLIS[name],
            "bin_dir": f"out/r6-evidence/{commit}/{name}", "build_tree": f"out/r6-evidence/{commit}/trees/{name}",
            "binary_sha256": {c: "0" * 64 for c in CLIS[name]}}


def record(commit: str, checked_ids, revision: str, merge_commit=None) -> dict:
    """A complete planted evidence-build record for `commit`."""
    mc = merge_commit or revision
    return {"schema": "midigenesis.r6.evidence_build.v1", "feature": "MG-769", "source_commit": commit,
            "recorded_utc": "2026-12-06T00:00:00Z", "bin_root": f"out/r6-evidence/{commit}",
            "source_worktree": f"out/r6-evidence/{commit}/src",
            "fixture_set": {"path": "tests/fixtures/r6/manifest.json", "sha256": "1" * 64, "set_sha256": "2" * 64},
            "fixture_set_sha256": "2" * 64,
            "holdout_hash_file": {"path": "tests/fixtures/r6/holdout/sealed.sha256", "sha256": "3" * 64},
            "parser_inputs": {k: {f: v[f] for f in ("decision", "merge_commit", "commit_checked")}
                              for k, v in parser_inputs(mc).items() if k != "schema"},
            "checked": [{"id": i, "state": "pass", "revision": revision} for i in sorted(checked_ids)],
            "supersedes": None, "binary_sha256_note": "informational only",
            "configurations": {n: config(n, commit) for n in CLIS}}


class Checks:
    """Collects expectations; prints `FAIL ...` lines and, only when every one held, `evidence build <check>: OK`."""

    def __init__(self, check: str):
        self.check, self.failed, self.n = check, [], 0

    def expect(self, cond, what: str, detail=""):
        self.n += 1
        if not cond:
            self.failed.append(f"FAIL {what}: {detail}")

    def outcome(self, res, want: str, what: str, names=()):
        code, doc, out, err = res
        got = (doc or {}).get("outcome")
        text = json.dumps((doc or {}).get("problems"))
        ok = code == 0 and got == want and all(n in text for n in names)
        self.expect(ok, what, f"exit {code}, outcome {got!r}, want {want!r} naming {list(names)}; problems {text}; "
                              f"stderr {err.strip()[:300]}")
        return doc or {}

    def finish(self) -> int:
        for f in self.failed:
            print(f)
        print(f"{self.n - len(self.failed)}/{self.n} expectations held")
        if self.failed:
            return 1
        print(f"evidence build {self.check}: OK")
        return 0
