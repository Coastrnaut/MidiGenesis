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
        for rel in ("docs/lab/engineering/rounds/round6/claim-table-rules.md", "tests/fixtures/r6/manifest.json",
                    "docs/lab/engineering/rounds/round6/results/sealed-entries-2026-12-20.json"):  # MG-2084: the guard fails closed without the sealed list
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


# ------------------------------------------------------------------- condition 9: real studio captures (FR-017 class)
# the platform plan M4/M5 (MG-940/941 T006/T031/T005/T024, MG-942 T015, MG-944 T020): real `midigenesis_ws studio` replies on
# development inputs (the slot build, offline, mock provider only), harvested from the MG-909 recorded files of a
# bounded dry run (or one direct call) into a checked-in folder with a sha256 manifest; absolute folders are replaced by
# <capture>, the help catalog is reduced to command ids (and the output or parameter schemas of the commands named). A harness then
# checks that every studio key its C++ entry reads is in a capture: (prefix, dotted path) in a reply whose file name is
# the prefix or prefix-N (`*` is any list item or object key), or ("schema", command, path) in that command's output
# schema in the help capture, for a key only a defect emits.
def has_path(node, parts):
    if not parts:
        return True
    head, rest = parts[0], parts[1:]
    if head == "*":
        items = node.values() if isinstance(node, dict) else node if isinstance(node, list) else []
        return any(has_path(x, rest) for x in items)
    return isinstance(node, dict) and head in node and has_path(node[head], rest)


def schema_has(schema, parts):
    if not parts:
        return True
    if not isinstance(schema, dict):
        return False
    head, rest = parts[0], parts[1:]
    if head == "*":
        subs = [schema.get("items"), schema.get("additionalProperties")] + list((schema.get("properties") or {}).values())
        return any(schema_has(s, rest) for s in subs if isinstance(s, dict))
    props = schema.get("properties") or {}
    return (head in props and schema_has(props[head], rest)) or \
        any(schema_has(s, parts) for s in (schema.get("oneOf") or []) + (schema.get("anyOf") or []) if isinstance(s, dict))


def key_paths(node, prefix=""):
    out = set()
    if isinstance(node, dict):
        for k, v in node.items():
            out.add(prefix + k)
            out |= key_paths(v, prefix + k + ".")
    elif isinstance(node, list):
        for v in node:
            out |= key_paths(v, prefix + "*.")
    return out


def capture_slug(argv):
    """The capture name of a studio call: its command words, plus --mode's value or (theory check) its first option."""
    args = list(argv[2:]) if len(argv) > 1 and argv[1] == "studio" else list(argv)
    words = []
    for a in args:
        if a.startswith("--"):
            break
        words.append(a)
    if not words:
        return "help"
    opts = [a[2:] for a in args if a.startswith("--") and a not in ("--json", "--overwrite")]
    name = "-".join(words)
    if "mode" in opts:
        name += "-mode-" + args[args.index("--mode") + 1]
    elif words[:2] == ["theory", "check"] and opts:
        name += "-" + opts[0]
    return name


def scrub(data: bytes, paths) -> bytes:
    """Absolute folder names replaced by <capture> (longest first, native, JSON-escaped and / spellings)."""
    text = data.decode("utf-8")
    forms = set()
    for p in paths:
        s = str(Path(p).resolve())
        forms |= {s, s.replace("\\", "\\\\"), Path(s).as_posix()}
    for f in sorted(forms, key=len, reverse=True):
        text = text.replace(f, "<capture>")
    return text.encode("utf-8")


class Captures:
    """One checked-in capture folder: `sub` folders (or the folder itself), calls.json per folder, manifest.json."""

    def __init__(self, folder, schema_commands=(), keep=("output_schema",)):
        self.folder, self.schema_commands, self.keep = Path(folder), set(schema_commands), tuple(keep)

    def reduce_help(self, env):
        res = dict(env.get("result") or {})
        res["commands"] = [{"id": x["id"], **({k: x[k] for k in self.keep if k in x}
                                              if x["id"] in self.schema_commands else {})}
                           for x in res.get("commands", [])]
        return dict(env, result={k: res[k] for k in ("schema", "commands") if k in res})

    def write(self, sub, name, argv, code, data, paths):
        d = self.folder / sub if sub else self.folder
        d.mkdir(parents=True, exist_ok=True)
        (d / f"{name}.json").write_bytes(scrub(data, paths))
        index = d / "calls.json"
        calls = json.loads(index.read_text(encoding="utf-8")) if index.is_file() else {}
        calls[f"{name}.json"] = {"argv": [scrub(str(a).encode("utf-8"), paths).decode("utf-8") for a in argv],
                                 "exit": code}
        index.write_bytes((json.dumps(calls, indent=1, sort_keys=True) + "\n").encode("utf-8"))  # LF on every OS

    def harvest(self, sub, run_dir, paths, cap=3, limit=400_000):
        """Per capture name the recorded replies of one run that add key paths (smallest first, at most `cap`)."""
        import run_experiment as RX
        groups = {}
        for ln in RX.read_listing(Path(run_dir) / RX.RECORDED_INDEX):
            groups.setdefault(capture_slug(ln["argv"]), []).append(ln)
        for name, rows in sorted(groups.items()):
            seen, kept = set(), 0
            for ln in sorted(rows, key=lambda x: ((Path(run_dir) / x["path"]).stat().st_size, x["call"])):
                data = (Path(run_dir) / ln["path"]).read_bytes()
                if name == "help" and data.strip():
                    data = json.dumps(self.reduce_help(json.loads(data)), indent=1, sort_keys=True).encode("utf-8")
                if not data.strip() or len(data) > limit or kept >= cap:
                    continue
                new = key_paths(json.loads(data).get("result")) - seen
                if not new and kept:
                    continue
                seen |= new
                self.write(sub, name if not kept else f"{name}-{kept + 1}", ln["argv"], ln["exit"], data, paths)
                kept += 1

    def direct(self, sub, dev_bin, name, args, paths, timeout=1800):
        """One real studio call (`midigenesis_ws studio ARGS --json`) captured as it is; returns (exit, envelope)."""
        import run_experiment as RX
        cmd = [str(Path(dev_bin) / ("midigenesis_ws.exe" if os.name == "nt" else "midigenesis_ws")), "studio", *map(str, args), "--json"]
        r = subprocess.run(cmd, capture_output=True, timeout=timeout, env=RX.qt_path_env(Path(dev_bin)))
        self.write(sub, name, ["midigenesis_ws", "studio", *map(str, args)], r.returncode, r.stdout, paths)
        return r.returncode, (json.loads(r.stdout) if r.stdout.strip() else None)

    def write_manifest(self, note):
        import hashlib
        files = {p.relative_to(self.folder).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest()
                 for p in sorted(self.folder.rglob("*")) if p.is_file() and p.name != "manifest.json"}
        doc = {"schema": "mg.r7.captures/1", "files": files, "note": note}
        (self.folder / "manifest.json").write_bytes((json.dumps(doc, indent=1, sort_keys=True) + "\n").encode("utf-8"))

    def check(self, c, tag, sub, keys):
        """The manifest holds (every file listed, every hash equal) and every key is in a real capture."""
        import hashlib
        man = json.loads((self.folder / "manifest.json").read_text(encoding="utf-8"))
        disk = {p.relative_to(self.folder).as_posix() for p in self.folder.rglob("*")
                if p.is_file() and p.name != "manifest.json"}
        bad = [n for n, h in man["files"].items()
               if not (self.folder / n).is_file() or hashlib.sha256((self.folder / n).read_bytes()).hexdigest() != h]
        c.expect(not bad and disk == set(man["files"]),
                 f"{tag} condition 9: capture manifest ({bad[:3]}, unlisted {sorted(disk - set(man['files']))[:3]})")
        d = self.folder / sub if sub else self.folder
        docs = {p.stem: json.loads(p.read_bytes()) for p in sorted(d.glob("*.json"))
                if p.name not in ("calls.json", "manifest.json")}
        for key in keys:
            if key[0] == "schema":
                cmds = [x for doc in docs.values() for x in ((doc.get("result") or {}).get("commands") or [])
                        if x.get("id") == key[1] and "output_schema" in x]
                c.expect(any(schema_has(x["output_schema"], key[2].split(".")) for x in cmds),
                         f"{tag} condition 9: {key[2]} in the real output schema of {key[1]}")
                continue
            prefix, path = key
            ok = any(has_path(doc.get("result"), path.split(".")) for n, doc in docs.items()
                     if n == prefix or (n.startswith(prefix + "-") and n[len(prefix) + 1:].isdigit()))
            c.expect(ok, f"{tag} condition 9: {path} in a real {prefix} capture")

    def check_planted(self, c, tag, sub, keys):
        """The key check fails on a planted key no capture holds (without printing a FAIL line)."""
        class Quiet(Checks):
            def expect(self, cond, what):
                self.count += 1
                if not cond:
                    self.failures.append(what)
                return cond
        probe = Quiet("planted")
        self.check(probe, tag, sub, [(keys[-1][0] if keys[-1][0] != "schema" else "help", "no_such_key")])
        c.expect(any("no_such_key" in f for f in probe.failures), f"{tag} condition 9: a planted absent key fails")
