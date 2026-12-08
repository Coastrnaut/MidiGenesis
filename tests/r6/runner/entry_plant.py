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


def exe(folder, name: str) -> Path:
    """The program `name` in `folder` (a build's single bin folder): name.exe on Windows, name elsewhere."""
    return Path(folder) / (name + ".exe" if os.name == "nt" else name)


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


def oracle_python_not_run(name) -> bool:
    """Chore C48-2 rule (F4), for the equivalence tests whose oracle is the pinned stats.py: the oracle side runs under
    the CPython of tests/r6/stats/r7/pins/crt.json (major.minor). Under another CPython (3.15 changed math.lgamma, so
    binomial, sign-test and McNemar p-values move in the last digits, beyond the pins' 1e-12 relative) prints
    `<name>: Not Run (<reason>)` and returns True; the test is then never passed, failed or re-pinned (CTest
    SKIP_REGULAR_EXPRESSION). The C++ side ports CPython 3.12's lgamma (src/core/python_math.cpp), so it is unchanged."""
    import platform
    crt = json.loads((REPO / "tests/r6/stats/r7/pins/crt.json").read_text(encoding="utf-8"))
    pinned = ".".join(crt["python"].split(".")[:2])
    running = ".".join(platform.python_version().split(".")[:2])
    if running == pinned:
        return False
    print(f"{name}: Not Run (oracle CPython {platform.python_version()} differs from pinned {pinned})")
    return True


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


def raw_table_checks(c, entry, scenario, failed=(), unknown=()):
    """C13 (amendment (h)): E39's raw table of a source entry, on one dev-fixture scenario. scenario() runs it and returns
    (result, raw.json content or None). Checks: (1) the result is identical without the table; (2) E39's declaration of
    the table, on the preregistered specification, gives the frozen estimate (1e-12); (3) the listed failed units have
    technical_failure rows and the unknown units null values (kept, never dropped)."""
    import hashlib
    import importlib.util
    import stats
    res, raw = scenario()
    saved = stats.write_raw_table
    stats.write_raw_table = lambda *a, **k: None
    try:
        res0, raw0 = scenario()
    finally:
        stats.write_raw_table = saved
    canon = lambda r: json.dumps(r, sort_keys=True, allow_nan=True)  # noqa: E731
    c.expect(raw is not None and raw0 is None and canon(res) == canon(res0),
             f"C13 {entry}: raw.json written, and the result is identical with and without it "
             f"(outcome {res.get('outcome')} vs {res0.get('outcome')})")
    if raw is None:
        return
    # MG-942 moved E39's analysis to C++; its declaration() stays in the oracle export (MG_R7_ORACLE_E39, CTest
    # fixture evidence.r7_oracle_e39), the pre-migration Python
    e39_path = Path(os.environ["MG_R7_ORACLE_E39"]) / "scripts/experiments/e39/analysis.py"
    spec = importlib.util.spec_from_file_location("e39_for_raw", e39_path)
    e39 = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(e39)
    data = (json.dumps(raw, indent=1, sort_keys=True) + "\n").encode("utf-8")
    decl, info = e39.declaration(entry, f"{entry}.primary", raw, hashlib.sha256(data).hexdigest(), None)
    problems = stats.validate_multiverse(decl, raw["rows"]) if decl else [info]
    c.expect(raw.get("schema") == "mg.multiverse.raw/1" and not problems, f"C13 {entry}: raw table valid: {problems}")
    if problems:
        return
    dims = stats.multiverse_dimensions(decl, raw["rows"])
    row = stats.analyse_specification(raw["rows"], {n: d[1] for n, d in dims.items()}, decl, resamples=20)
    want = (res.get("primary") or {}).get("estimate")
    c.expect(isinstance(want, (int, float)) and row["estimate"] is not None and abs(row["estimate"] - want) <= 1e-12,
             f"C13 {entry}: baseline identity, preregistered specification {row['estimate']} vs frozen {want}")
    rows = raw["rows"]
    for u in failed:
        c.expect(any(r["unit"] == u and r["status"] == "technical_failure" for r in rows),
                 f"C13 {entry}: failed unit {u} kept as a technical_failure row")
    for u in unknown:
        c.expect(any(r["unit"] == u and r["status"] == "ok" and None in r["values"].values() for r in rows),
                 f"C13 {entry}: unknown unit {u} kept as a row with a null value")
