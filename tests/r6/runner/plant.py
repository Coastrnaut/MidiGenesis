"""MG-666 planted roots for the runner tests: a temporary tree laid out like the repository (planted experiment
registry with computed Index hashes, frozen file, claim-table rules, validated methods, analyses, fixture manifest,
optional evidence-build record) plus an optional bin-root with copies of the built CLIs. Nothing here touches the
repository itself."""
import argparse
import json
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
FIX = HERE / "fixtures"
RUNNER = REPO / "scripts" / "experiments" / "run_experiment.py"
sys.path.insert(0, str(REPO / "scripts" / "experiments"))
import freeze  # noqa: E402
sys.path.insert(0, str(HERE))
from tmpclean import cleanup_temp  # noqa: E402  (chore C11: temp folders removed, read-only files too)

GIT_ID = ["-c", "user.name=fixture", "-c", "user.email=fixture@example.invalid", "-c", "core.autocrlf=false",
          "-c", "commit.gpgsign=false"]
VALIDATED = {"schema": "midigenesis.r6.validated_methods.v1", "methods": {
    "wilcoxon_signed_rank_exact": {"status": "validated", "evidence": "planted"},
    "percentile_bootstrap_ci": {"status": "validated", "evidence": "planted"},
    "sign_test": {"status": "validated", "evidence": "planted"}}}


def bins_from_args(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--midigenesis")
    ap.add_argument("--studio-core")
    a, _ = ap.parse_known_args(argv)
    return {"midigenesis": a.midigenesis, "midigenesis_studio_core": a.studio_core}


def exe_name(name):
    return name + ".exe" if os.name == "nt" else name


def version_json(path):
    out = subprocess.run([str(path), "--version", "--json"], capture_output=True, text=True, timeout=60).stdout
    return json.loads(out.strip().splitlines()[-1])


def write(path: Path, data, binary=False):
    path.parent.mkdir(parents=True, exist_ok=True)
    if isinstance(data, (dict, list)):
        data = json.dumps(data, indent=2, sort_keys=True) + "\n"
    path.write_bytes(data if binary else data.encode("utf-8"))


class Planted:
    """A planted root under a temporary folder; use as a context manager."""

    def __init__(self, bins=None, evidence=False, git=False, validated=True, rules=True, record_overrides=None):
        self.tmp = Path(tempfile.mkdtemp(prefix="mg666-"))
        self.root = self.tmp / "root"
        self.bin_root = self.tmp / "bin"
        self.bins = bins or {}
        r = self.root
        text = (FIX / "entries.md").read_text(encoding="utf-8").replace("\r\n", "\n")
        for eid, body in freeze.entry_texts(text).items():
            text = text.replace("{" + eid + "}", freeze.sha256_text(body))
        write(r / "docs/lab/round6/experiments-r6.md", text)
        if rules:
            shutil.copyfile(REPO / "docs/lab/engineering/rounds/round6/claim-table-rules.md",
                            self._mk(r / "docs/lab/engineering/rounds/round6/claim-table-rules.md"))
        # MG-2084: the guard of run and run-all fails closed without the dated sealed list
        shutil.copyfile(REPO / "docs/lab/engineering/rounds/round6/results/sealed-entries-2026-12-20.json", self._mk(r / "docs/lab/engineering/rounds/round6/results/sealed-entries-2026-12-20.json"))
        if validated:
            write(r / "scripts/experiments/validated_methods.json", VALIDATED)
        for a in FIX.glob("analyses/e*.py"):
            d = r / "scripts/experiments" / a.stem
            shutil.copyfile(a, self._mk(d / "analysis.py"))
            shutil.copyfile(FIX / "analyses/_common.py", d / "_common.py")
        shutil.copyfile(REPO / "tests/fixtures/r6/manifest.json", self._mk(r / "tests/fixtures/r6/manifest.json"))
        shutil.copyfile(REPO / "tests/fixtures/mgl/valid/reference_plan.json", r / "song.json")
        code, msgs = freeze.write(r)
        if code != 0:
            raise RuntimeError(f"planted freeze failed: {msgs}")
        if self.bins.get("midigenesis") and self.bins.get("midigenesis_studio_core"):
            rel = self.bin_root / "release"
            rel.mkdir(parents=True)
            for name, src in self.bins.items():
                shutil.copy(src, rel / exe_name(name))  # content and mode bits: the copies stay executable on POSIX
            # MG-769 amendment 001 (FZ-01 F2/F3): a registered run takes only <bin-root>/release/mg_evidence and its
            # poller, so the planted frozen folder holds copies of the built ones (beside the studio core)
            built = Path(self.bins["midigenesis_studio_core"]).parent
            for tool in ("mg_evidence", "mg_evidence_poll", "mg_repo_check"):
                if (built / exe_name(tool)).is_file() and not (rel / exe_name(tool)).exists():
                    shutil.copy(built / exe_name(tool), rel / exe_name(tool))
        if evidence:
            v = version_json(self.bin_root / "release" / exe_name("midigenesis"))
            fm = json.loads((REPO / "tests/fixtures/r6/manifest.json").read_text(encoding="utf-8"))
            record = {"schema": "midigenesis.r6.evidence_build.v1", "source_commit": v["sourceCommit"],
                      "fixture_set_sha256": fm["set_sha256"], "bin_root": str(self.bin_root),
                      "configurations": {"release": {"preset": "windows-msvc-release", "build_type": v["buildType"],
                                                     "fp_mode": v["fpMode"], "qt": v["qt"], "compiler": v["compiler"],
                                                     "engine_version": v["engineVersion"],
                                                     "clis": ["midigenesis", "midigenesis_studio_core"]}}}
            for k, val in (record_overrides or {}).items():
                if k.startswith("release."):
                    record["configurations"]["release"][k.split(".", 1)[1]] = val
                else:
                    record[k] = val
            write(r / "docs/lab/engineering/rounds/round6/evidence-build.json", record)
        if git:
            self.commit()

    @staticmethod
    def _mk(p: Path) -> Path:
        p.parent.mkdir(parents=True, exist_ok=True)
        return p

    def git(self, *args):
        # MG-950: fixed commit dates, so two plantings of the same tree get the same commit (the two tools' resume
        # runs then share driving_commit and can compare content roots)
        env = dict(os.environ, GIT_AUTHOR_DATE="2026-12-01T00:00:00Z", GIT_COMMITTER_DATE="2026-12-01T00:00:00Z")
        return subprocess.run(["git", *GIT_ID, "-C", str(self.root), *args], capture_output=True, text=True,
                              timeout=120, env=env)

    def commit(self):
        if not (self.root / ".git").is_dir():
            self.git("init", "-q")
            write(self.root / ".gitignore", "out/\n__pycache__/\n")
        self.git("add", "-A")
        self.git("commit", "-q", "-m", "planted")

    def run(self, *args, cwd=None):
        """Run the repository's runner on this root; returns CompletedProcess (text)."""
        cmd = [sys.executable, "-I", str(RUNNER), *args, "--root", str(self.root)]
        return subprocess.run(cmd, capture_output=True, text=True, timeout=600, cwd=cwd or str(self.tmp))

    def dry_dir(self, eid):
        return self.root / "out/r6-dry" / f"E-{eid[1:]}"

    def result_dir(self, eid):
        return self.root / "docs/lab/engineering/rounds/round6/results" / f"E-{eid[1:]}"

    def read(self, folder: Path, name: str):
        p = folder / name
        if name.endswith(".json"):
            return json.loads(p.read_text(encoding="utf-8"))
        return p.read_text(encoding="utf-8")

    def __enter__(self):
        return self

    def __exit__(self, *exc):
        cleanup_temp(self.tmp)
        return False


def report(name, failures, detail=""):
    for f in failures:
        print("error:", f)
    if failures:
        print(f"{name}: FAILED ({len(failures)})")
        return 1
    print(f"{name}: OK{(' (' + detail + ')') if detail else ''}")
    return 0


def main(argv):
    """`python -I tests/r6/runner/plant.py --write-root DIR`: write a planted root (no bins, no git) into DIR (MG-729)."""
    ap = argparse.ArgumentParser(prog="plant.py")
    ap.add_argument("--write-root", required=True)
    a = ap.parse_args(argv)
    dest = Path(a.write_root).resolve()
    if dest.exists() and any(dest.iterdir()):
        print(f"error: {dest} is not empty", file=sys.stderr)
        return 1
    with Planted() as p:
        shutil.copytree(p.root, dest, dirs_exist_ok=True)
    print(f"planted root: {dest}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
