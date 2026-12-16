"""MG-964 (Round 7): the pre-MG-964 evidence.py, for the tests that compare against it or read its in-process names.

The repository's scripts/experiments/evidence.py forwards to mg_evidence since MG-964, so a test that ran it as the
Python side of an old-against-new comparison (or imported its functions as an oracle) would silently compare C++ with
C++. These tests use the old evidence.py instead: scripts/experiments of the `evidence.r7_oracle_runner` export
(MG_R7_ORACLE_RUNNER) when set, else a git archive of scripts/experiments at tests/r6/evidence_slim/old_rev.txt cached
in the temporary folder. evidence.py, run_experiment.py, freeze.py and stats.py of that revision are used together.
Only path lines are re-pointed (the import path to the old folder, the old default root to this repository, the
files evidence.py found beside itself, and a folder the repository has since moved); every other line is the old code.

  launcher()  the old evidence.py as a script (python -I <launcher> <form> ...)
  load()      the old evidence.py as a module (sys.path and sys.modules are restored after the load)
  python -I oracle_evidence.py   prints the launcher path (CMake drivers)
"""
import importlib.util
import io
import os
import subprocess
import sys
import tarfile
import tempfile
from pathlib import Path

REPO = Path(__file__).resolve().parents[3]
REV_FILE = REPO / "tests" / "r6" / "evidence_slim" / "old_rev.txt"
NAME = "r7_oracle_evidence"
SIBLINGS = ("freeze", "stats", "run_experiment", "validity", "corpus", "smf", "citations")
LINES = (  # (old text, new text with {lib} / {repo}, expected count or None for any)
    ("sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))", "sys.path.insert(0, {lib!r})", 1),
    ("Path(__file__).resolve().parents[2]", "Path({repo!r})", None),
    ("Path(__file__).resolve().parent / ", "Path({lib!r}) / ", None),
    # MG-1112 moved the generated metric cards out of docs/ (tests/resources/generated/...); the old constant points there.
    ('METRIC_CARDS = "docs/lab/engineering/rounds/round6/metric-cards"',
     'METRIC_CARDS = "tests/resources/generated/engineering/rounds/round6/metric-cards"', 1),
)


def old_rev() -> str:
    return REV_FILE.read_text(encoding="utf-8").split()[0]


def _remove_tree(path: Path) -> None:
    """tests/r6/runner/tmpclean.py remove_tree (read-only files too), loaded from beside this file."""
    spec = importlib.util.spec_from_file_location("mg_tmpclean", Path(__file__).resolve().parent / "tmpclean.py")
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    if not mod.remove_tree(path):
        print(f"warning: could not remove the temporary folder {path}", file=sys.stderr)


def library() -> Path:
    """scripts/experiments of the old revision."""
    folder = os.environ.get("MG_R7_ORACLE_RUNNER")
    if folder:
        return Path(folder).resolve() / "scripts" / "experiments"
    rev = old_rev()
    cache = Path(tempfile.gettempdir()) / "mg-r7-oracle" / rev
    lib = cache / "scripts" / "experiments"
    if (lib / "evidence.py").is_file():
        return lib
    cache.parent.mkdir(parents=True, exist_ok=True)
    data = subprocess.run(["git", "-C", str(REPO), "archive", "--format=tar", rev, "scripts/experiments"],
                          capture_output=True, check=True).stdout
    part = Path(tempfile.mkdtemp(prefix=rev[:12] + "-", dir=cache.parent))
    with tarfile.open(fileobj=io.BytesIO(data)) as tar:
        tar.extractall(part, filter="data")
    try:
        os.replace(part, cache)
    except OSError:  # another test process placed it first, or a stale cache is in the way
        if not (lib / "evidence.py").is_file():
            # macOS deletes files in the per-user temp folder after about 3 days unused but keeps the folders, so an
            # old cache can be a tree with no files: move it aside and put the fresh export in its place.
            stale = Path(tempfile.mkdtemp(prefix=rev[:12] + "-stale-", dir=cache.parent))
            try:
                os.replace(cache, stale / "old")
                os.replace(part, cache)
            except OSError:  # another test process replaced it first
                pass
            _remove_tree(stale)
    _remove_tree(part)  # an export that was not moved into place (gone when it was)
    if not (lib / "evidence.py").is_file():
        raise RuntimeError(f"oracle evidence.py: no scripts/experiments/evidence.py at {rev}")
    return lib


def source(lib: Path) -> str:
    text = (lib / "evidence.py").read_text(encoding="utf-8")
    for old, new, count in LINES:
        if count is not None and text.count(old) != count:
            raise RuntimeError(f"oracle evidence.py: expected {count} line(s) {old!r}")
        text = text.replace(old, new.format(lib=str(lib), repo=str(REPO)))
    return text


def launcher() -> Path:
    """The old evidence.py with its path lines re-pointed, in a folder beside the export (written atomically)."""
    lib = library()
    export = lib.parent.parent
    path = export.parent / (export.name + "-evidence-launcher") / "evidence.py"
    text = source(lib)
    if not path.is_file() or path.read_text(encoding="utf-8") != text:
        path.parent.mkdir(parents=True, exist_ok=True)
        tmp = path.with_name(f"evidence.{os.getpid()}.tmp")
        tmp.write_text(text, encoding="utf-8")
        os.replace(tmp, path)
    return path


def load():
    """The old evidence.py as a module; its freeze, stats and run_experiment are the old revision's."""
    if NAME in sys.modules:
        return sys.modules[NAME]
    path = launcher()
    saved_path = list(sys.path)
    saved = {n: sys.modules.pop(n) for n in SIBLINGS if n in sys.modules}
    spec = importlib.util.spec_from_file_location(NAME, path)
    mod = importlib.util.module_from_spec(spec)
    sys.modules[NAME] = mod
    try:
        spec.loader.exec_module(mod)
    finally:
        sys.path[:] = saved_path
        for n in SIBLINGS:
            sys.modules.pop(n, None)
        sys.modules.update(saved)
    return mod


if __name__ == "__main__":  # `python -I oracle_evidence.py`: print the launcher path (for the CMake drivers)
    print(launcher())
