"""MG-786 planted roots for the pipeline tests: a temporary tree laid out like the repository (built with the MG-666
plant helper from this folder's fixtures, keeping only the selected planted entries), a registry for them, and helpers
to run scripts/experiments/evidence.py on it. Nothing here touches the repository itself."""
import json
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[3]
FIX = HERE / "fixtures"
sys.path.insert(0, str(REPO / "tests" / "r6" / "runner"))
import oracle_evidence  # noqa: E402
# MG-964: the Python side is the pre-MG-964 evidence.py (tests/r6/runner/oracle_evidence.py); the repository's
# evidence.py forwards to mg_evidence, so running it here would compare mg_evidence with itself.
EVIDENCE = oracle_evidence.launcher()
sys.path.insert(0, str(REPO / "scripts" / "experiments"))
import freeze  # noqa: E402
import plant as P  # noqa: E402
sys.path.insert(0, str(Path(__file__).resolve().parents[4] / "tests" / "r6" / "runner"))
from tmpclean import cleanup_temp  # noqa: E402  (chore C11: temp folders removed, read-only files too)

bins_from_args = P.bins_from_args
report = P.report
RUNNER = REPO / "scripts" / "experiments" / "run_experiment.py"
# MG-950: `run-all` goes to evidence.py (TOOL "python") or to `mg_evidence run-all` (TOOL "evidence", the --evidence EXE
# argument); every other command stays evidence.py.
TOOL = {"name": "python", "exe": None}


def tools_from_args(argv=None):
    """["python"], plus "evidence" when --evidence EXE is given (the exe is kept in TOOL)."""
    import argparse
    ap = argparse.ArgumentParser()
    ap.add_argument("--evidence")
    a, _ = ap.parse_known_args(argv)
    TOOL["exe"] = a.evidence
    return ["python"] + (["evidence"] if a.evidence else [])


def tool_cmd(*args):
    if TOOL["name"] == "evidence" and args and args[0] == "run-all":
        return [TOOL["exe"], *args, "--python", sys.executable, "--runner", str(RUNNER)]
    return [sys.executable, "-I", str(EVIDENCE), *args]


def entries_subset(ids) -> str:
    """fixtures/entries.md with only the given entries (Index rows and sections)."""
    text = (FIX / "entries.md").read_text(encoding="utf-8").replace("\r\n", "\n")
    keep = set(ids)
    head, _, rest = text.partition("\n## E")
    lines = [ln for ln in head.split("\n") if not ln.startswith("| [E") or ln[3:6] in keep]
    sections = [s for s in ("## E" + rest).split("\n## E") if s]
    body = []
    for s in sections:
        s = s if s.startswith("## E") else "## E" + s
        if s[3:6] in keep:
            body.append(s.rstrip("\n"))
    return "\n".join(lines).rstrip("\n") + "\n\n" + "\n\n".join(body) + "\n"


class Pipeline:
    """A planted root with the selected entries; `deps` maps an entry to its dependencies in the registry."""

    def __init__(self, ids, deps=None, bins=None, evidence=False, git=True):
        self.ids, self.deps = list(ids), dict(deps or {})
        self.fix = Path(tempfile.mkdtemp(prefix="mg786-fix-"))
        (self.fix / "entries.md").write_bytes(entries_subset(self.ids).encode("utf-8"))
        shutil.copytree(FIX / "analyses", self.fix / "analyses")
        for a in (self.fix / "analyses").glob("e*.py"):
            if a.stem.upper() not in self.ids:
                a.unlink()
        saved, P.FIX = P.FIX, self.fix
        try:
            self.pl = P.Planted(bins=bins, evidence=evidence, git=False)
        finally:
            P.FIX = saved
        self.root, self.tmp = self.pl.root, self.pl.tmp
        self.write_registry(self.registry())
        if git:
            self.pl.commit()

    def registry(self):
        text = (self.root / freeze.EXPERIMENTS).read_text(encoding="utf-8")
        texts = freeze.entry_texts(text.replace("\r\n", "\n"))
        cost = {ln.split("](")[0][3:]: ln.split("|")[7].strip() for ln in text.split("\n") if ln.startswith("| [E")}
        return {"schema": "midigenesis.r6.evidence_registry.v1", "entries": [
            {"id": e, "r6": "R6-076", "feature": "MG-786", "cost": cost[e], "entry_sha256": freeze.sha256_text(texts[e]),
             "runner": [e], "studio_steps": ["studio info"], "inputs": [], "outputs": [],
             "depends_on": self.deps.get(e, []), "depends_reason": "planted"} for e in self.ids]}

    def write_registry(self, reg, name="scripts/experiments/evidence_registry.json"):
        p = self.root / name
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes((json.dumps(reg, indent=2, sort_keys=True) + "\n").encode("utf-8"))
        return p

    def run(self, *args, cwd=None):
        cmd = tool_cmd(*args, "--root", str(self.root))
        r = subprocess.run(cmd, capture_output=True, text=True, timeout=900, cwd=cwd or str(self.tmp))
        try:
            r.doc = json.loads(r.stdout) if r.stdout.strip() else None
        except ValueError:
            r.doc = None
        return r

    def __enter__(self):
        return self

    def __exit__(self, *exc):
        cleanup_temp(self.fix)
        cleanup_temp(self.tmp)
        return False


def dev_bin(bins) -> str:
    return str(Path(bins["midigenesis_studio_core"]).resolve().parent)


# MG-789/790/791 helpers (the bundle, resume and selfcheck tests import this module from ../orchestrator)
def content_root(out: Path):
    """The content root recorded beside a run folder's bundle, or None."""
    m = out / "bundle-manifest.json"
    return json.loads(m.read_text(encoding="utf-8"))["content_root"] if m.is_file() else None


def three(bins, **kw):
    """A planted root with E81, E82 and E83 (after E81 and E82)."""
    return Pipeline(["E81", "E82", "E83"], deps={"E83": ["E81", "E82"]}, bins=bins, **kw)
