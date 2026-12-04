#!/usr/bin/env python3
"""The one front end for regenerating golden classes (MG-651, RP-170 P2/P3). Standard library only; run with python -I.

    python -I scripts/update_goldens.py --reason TEXT [--class mcp,regression,journeys,pins] [--build-dir DIR]
           [--config Release] [--report PATH] [--root DIR] [--mcp-server "exe|arg|..."] [--cmake PATH] [--version X]
    python -I scripts/update_goldens.py --check-pins [--root DIR]

Classes (default: all, in this order):
  mcp        MCP stdio interop goldens: tests/fixtures/mcp/interop/<session>.expected.jsonl and the shared tool catalogue
             tools.catalog.txt, written by tests/cmake/mcp_stdio_test.cmake in write mode from the built midigenesis_mcp.
  regression the musical regression library: `regression_tool check`; only when it fails `regression_tool repin`
             writes a new tests/fixtures/regression/library_v(N+1).txt with the reason (never overwrites a version).
  journeys   Round 5 journey oracles: `round5_journeys_check --write-oracles`.
  pins       tests/fixtures/pins-manifest.json (pin classes; a determinism value can never change in place).
Refusals exit 2 and write nothing: missing or empty --reason, an unknown class, a dirty tree (git status --porcelain),
a missing binary or one whose last build (link time or MSBuild's last-build stamp) is older than a tracked file of
its input set (stale build). --mcp-server replaces the command that
serves MCP (planted tests); staleness is still judged on the build directory's midigenesis_mcp. On success the JSON
diff report (schema mg.goldens.report/1) goes to --report (default out/goldens-report.json under the root). Offline:
no network, no provider, no credentials; the report holds paths, hashes, counts, tool names, the reason and revision.
--check-pins verifies the manifest against the tree (exit 0 OK, 1 problems).
"""
import argparse
import difflib
import fnmatch
import hashlib
import json
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import repo_files  # noqa: E402

CLASSES = ("mcp", "regression", "journeys", "pins")
INTEROP = "tests/fixtures/mcp/interop"
CATALOG = f"{INTEROP}/tools.catalog.txt"
OVERSIZED_SESSIONS = {"noise"}
MANIFEST = "tests/fixtures/pins-manifest.json"
HEX64 = re.compile(r"(?<![0-9A-Fa-f])[0-9a-f]{64}(?![0-9A-Fa-f])")
PIN_CLASSES = ("determinism", "behaviour", "input")
EXIT_OK, EXIT_FAIL, EXIT_REFUSED = 0, 1, 2


class Refused(Exception):
    pass


def norm(data: bytes) -> bytes:
    return data.replace(b"\r\n", b"\n")


def sha(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def run(argv, cwd=None, timeout=1800):
    r = subprocess.run([str(a) for a in argv], cwd=cwd, capture_output=True, timeout=timeout)
    return r.returncode, r.stdout.decode("utf-8", "replace"), r.stderr.decode("utf-8", "replace")


# ---------------------------------------------------------------- refusals

def git_dirty(root: Path):
    rc, out, err = run(["git", "-C", root, "status", "--porcelain", "--untracked-files=all"])
    if rc != 0:
        raise Refused(f"not a git work tree: {root} ({err.strip()})")
    return [line[3:] for line in out.splitlines() if line.strip()]


def tracked(root: Path):
    rc, out, _ = run(["git", "-C", root, "-c", "core.quotepath=off", "ls-files"])
    return [p for p in out.splitlines() if p] if rc == 0 else []


def input_set(files, with_tests: bool):
    for p in files:
        if p.startswith(("src/", "include/")) or p == "CMakeLists.txt" or p.endswith("/CMakeLists.txt"):
            yield p
        elif with_tests and p.startswith("tests/") and p.endswith((".cpp", ".h", ".hpp")):
            yield p


def binary(build_dir: Path, config: str, name: str) -> Path:
    for cand in (build_dir / config / f"{name}.exe", build_dir / config / name, build_dir / f"{name}.exe",
                 build_dir / "tests" / config / f"{name}.exe"):
        if cand.is_file():
            return cand
    return build_dir / config / f"{name}.exe"


def check_fresh(root: Path, exe: Path, with_tests: bool):
    if not exe.is_file():
        raise Refused(f"binary {exe.name} not found at {exe}; build first")
    # The last build of the target counts, not only the last link: MSBuild leaves an up-to-date binary untouched but
    # stamps <target>.tlog/<target>.lastbuildstate on every build of the project.
    t = exe.stat().st_mtime
    name = exe.stem
    build_dir = exe.parent.parent
    for stamp in list(build_dir.glob(f"{name}.dir/*/{name}.tlog/{name}.lastbuildstate")) + \
            list(build_dir.glob(f"*/{name}.dir/*/{name}.tlog/{name}.lastbuildstate")):
        if stamp.parent.parent.name == exe.parent.name:
            t = max(t, stamp.stat().st_mtime)
    newer = [p for p in input_set(tracked(root), with_tests) if (root / p).is_file() and (root / p).stat().st_mtime > t]
    if newer:
        raise Refused(f"stale build: {exe.name} ({exe}) is older than {len(newer)} tracked input(s), e.g. {newer[0]}; "
                      "rebuild first")


# ---------------------------------------------------------------- snapshots and report

def snapshot(root: Path, rels):
    out = {}
    for rel in rels:
        p = root / rel
        if p.is_file():
            out[rel] = p.read_bytes()
    return out


def catalog_names(data: bytes):
    out = {}
    for line in norm(data).decode("utf-8").splitlines():
        if line.strip():
            name, _, digest = line.partition(" ")
            out[name] = digest
    return out


def file_entry(rel, old, new):
    old_lines = norm(old).decode("utf-8", "replace").splitlines() if old is not None else []
    new_lines = norm(new).decode("utf-8", "replace").splitlines()
    changed = 0
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(a=old_lines, b=new_lines, autojunk=False).get_opcodes():
        if tag != "equal":
            changed += max(i2 - i1, j2 - j1)
    entry = {"path": rel, "old_sha256": sha(old) if old is not None else None, "new_sha256": sha(new),
             "changed_lines": changed, "tools_added": [], "tools_removed": [], "tools_changed": []}
    if rel.endswith("tools.catalog.txt"):
        a = catalog_names(old) if old is not None else {}
        b = catalog_names(new)
        entry["tools_added"] = sorted(set(b) - set(a))
        entry["tools_removed"] = sorted(set(a) - set(b))
        entry["tools_changed"] = sorted(n for n in set(a) & set(b) if a[n] != b[n])
    return entry


# ---------------------------------------------------------------- classes

def cmake_version(build_dir: Path):
    cache = build_dir / "CMakeCache.txt"
    if cache.is_file():
        for line in cache.read_text(encoding="utf-8", errors="replace").splitlines():
            if line.startswith("CMAKE_PROJECT_VERSION:"):
                return line.split("=", 1)[1].strip()
    return None


def class_mcp(root: Path, a, server):
    interop = root / INTEROP
    sessions = sorted(p.name[: -len(".in.jsonl")] for p in interop.glob("*.in.jsonl"))
    if not sessions:
        raise RuntimeError(f"no session inputs in {interop}")
    exe, args = server[0], server[1:]
    with tempfile.TemporaryDirectory(prefix="mg_goldens_") as td:
        td = Path(td)
        catalogs = {}
        for name in sessions:
            argv = [a.cmake, f"-DEXE={exe}", f"-DINPUT={interop / (name + '.in.jsonl')}", f"-DVERSION={a.version}",
                    f"-DSERVER_ARGS={'|'.join(args)}", f"-DHEADER_DIR={root / 'include'}",
                    f"-DWRITE_EXPECTED={td / (name + '.expected.jsonl')}", f"-DWRITE_TOOLS={td / (name + '.tools')}"]
            if name in OVERSIZED_SESSIONS:
                argv.append("-DMAKE_OVERSIZED=1")
            argv += ["-P", root / "tests" / "cmake" / "mcp_stdio_test.cmake"]
            rc, out, err = run(argv, cwd=td)
            if rc != 0:
                raise RuntimeError(f"mcp session {name} failed:\n{out}{err}")
            if (td / (name + ".tools")).is_file():
                catalogs[name] = (td / (name + ".tools")).read_bytes()
        if len(set(catalogs.values())) > 1:
            raise RuntimeError(f"sessions list different tools: {sorted(catalogs)}")
        outputs = {f"{INTEROP}/{n}.expected.jsonl": (td / (n + ".expected.jsonl")).read_bytes() for n in sessions}
        if catalogs:
            outputs[CATALOG] = next(iter(catalogs.values()))
        for rel, data in outputs.items():
            p = root / rel
            if not p.is_file() or norm(p.read_bytes()) != norm(data):
                p.write_bytes(norm(data))
    return list(outputs)


def class_regression(root: Path, a, tests_exe):
    reg = root / "tests" / "fixtures" / "regression"
    rc, out, err = run([tests_exe, "regression_tool", "check", root])
    if rc == 0:
        return sorted(f"tests/fixtures/regression/{p.name}" for p in reg.glob("library_v*.txt"))
    rc, out, err = run([tests_exe, "regression_tool", "repin", root, "--out-dir", reg, "--reason", a.reason])
    if rc != 0:
        raise RuntimeError(f"regression_tool repin failed (exit {rc}):\n{out}{err}")
    return sorted(f"tests/fixtures/regression/{p.name}" for p in reg.glob("library_v*.txt"))


def class_journeys(root: Path, a, tests_exe):
    fixtures = root / "tests" / "fixtures" / "round5_journeys"
    oracles = fixtures / "oracles"
    rc, out, err = run([tests_exe, "round5_journeys_check", fixtures, "--write-oracles", oracles], cwd=root)
    if rc != 0:
        raise RuntimeError(f"round5_journeys_check --write-oracles failed (exit {rc}):\n{out}{err}")
    return sorted(f"tests/fixtures/round5_journeys/oracles/{p.name}" for p in oracles.glob("*.json"))


# ---------------------------------------------------------------- pin manifest (P3)

def scan_literals(root: Path, roots):
    """{rel: [64-hex literals in order]} for repository files under roots (git-listed, or a walk for planted trees)."""
    out = {}
    for rel in repo_files.repo_files(root):
        if not rel.startswith(tuple(r.rstrip("/") + "/" for r in roots)) or rel == MANIFEST:
            continue
        try:
            text = (root / rel).read_bytes().decode("utf-8")
        except (UnicodeDecodeError, OSError):
            continue
        hits = HEX64.findall(text)
        if hits:
            out[rel] = hits
    return out


def registered_tests(root: Path):
    """Text in which every registered test name occurs: the tests' CMake files plus the names of the globbed Qt unit
    tests (tests/unit/test_*.cpp registers a test named after the file stem)."""
    names = set()
    for rel in repo_files.repo_files(root):
        if rel.startswith("tests/") and (rel.endswith("CMakeLists.txt") or rel.endswith(".cmake")):
            names.add((root / rel).read_text(encoding="utf-8", errors="replace"))
        elif rel.startswith("tests/unit/test_") and rel.endswith(".cpp"):
            names.add(" " + rel.rsplit("/", 1)[1][: -len(".cpp")] + " ")
    return "\n".join(names)


def load_manifest(root: Path):
    p = root / MANIFEST
    if not p.is_file():
        return None
    return json.loads(p.read_text(encoding="utf-8"))


def check_pins(root: Path):
    problems = []
    m = load_manifest(root)
    if m is None:
        return [f"{MANIFEST}: missing"], 0, 0
    if m.get("schema") != "mg.pins.manifest/1":
        problems.append(f"{MANIFEST}: schema must be mg.pins.manifest/1")
    lits = scan_literals(root, m.get("roots", ["tests", "include"]))
    entries = {e["path"]: e for e in m.get("files", [])}
    cmake_text = registered_tests(root)
    for rel in sorted(set(lits) - set(entries)):
        problems.append(f"{rel}: unlisted ({len(lits[rel])} SHA-256 literal(s) without a class)")
    for rel, e in sorted(entries.items()):
        cls = e.get("class")
        if cls not in PIN_CLASSES:
            problems.append(f"{rel}: class {cls!r} not in {PIN_CLASSES}")
        if not (root / rel).is_file():
            problems.append(f"{rel}: missing file")
            continue
        found = lits.get(rel, [])
        if cls != "behaviour" and len(found) != e.get("count"):  # behaviour counts are informational
            problems.append(f"{rel}: count {e.get('count')} != {len(found)}")
        if cls == "determinism":
            have = set(found)
            for v in e.get("values", []):
                if v not in have:
                    problems.append(f"{rel}: determinism value {v} changed in place (add a new version with a reason "
                                    "and keep the old value)")
            if not e.get("values"):
                problems.append(f"{rel}: determinism entry without recorded values")
        if cls == "behaviour":
            pc = e.get("property_check") or {}
            test = pc.get("test", "").strip()
            if not test or not pc.get("what", "").strip():
                problems.append(f"{rel}: behaviour without property check")
            elif test not in cmake_text:
                problems.append(f"{rel}: property check test {test} not registered")
        if not str(e.get("why", "")).strip():
            problems.append(f"{rel}: entry without why")
    return problems, len(entries), sum(len(v) for v in lits.values())


def regen_pins(root: Path):
    m = load_manifest(root)
    if m is None:
        raise RuntimeError(f"{MANIFEST} missing: create it with rules first")
    lits = scan_literals(root, m.get("roots", ["tests", "include"]))
    old = {e["path"]: e for e in m.get("files", [])}
    files = []
    errors = []
    for rel in sorted(set(lits) | set(old)):
        found = lits.get(rel, [])
        e = dict(old.get(rel) or {})
        if not e:
            rule = next((r for r in m.get("rules", []) if fnmatch.fnmatch(rel, r["glob"])), None)
            if rule is None:
                errors.append(f"{rel}: no rule classifies it; add a rule or an entry to {MANIFEST}")
                continue
            e = {"path": rel, "class": rule["class"], "why": rule["why"]}
            if rule.get("property_check"):
                e["property_check"] = rule["property_check"]
        if not found:
            if e.get("class") == "determinism":
                errors.append(f"{rel}: determinism file lost all its values")
            continue
        if e["class"] == "determinism":
            lost = [v for v in e.get("values", []) if v not in set(found)]
            if lost:
                errors.append(f"{rel}: determinism value {lost[0]} changed in place")
            e["values"] = sorted(set(found))
        e["count"] = len(found)
        files.append({k: e[k] for k in ("path", "class", "count", "values", "property_check", "why") if k in e})
    if errors:
        raise RuntimeError("\n".join(errors))
    m["files"] = files
    (root / MANIFEST).write_bytes((json.dumps(m, indent=2, ensure_ascii=True) + "\n").encode("utf-8"))
    return [MANIFEST]


# ---------------------------------------------------------------- main

def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--root", default=str(ROOT))
    ap.add_argument("--class", dest="classes", default=",".join(CLASSES))
    ap.add_argument("--reason")
    ap.add_argument("--build-dir")
    ap.add_argument("--config", default="Release")
    ap.add_argument("--report")
    ap.add_argument("--mcp-server", help='command serving MCP, "|"-separated (default: <build>/<config>/midigenesis_mcp --verbose)')
    ap.add_argument("--cmake", default="cmake")
    ap.add_argument("--version", help="server version masked as @VERSION@ (default: CMAKE_PROJECT_VERSION of the build)")
    ap.add_argument("--check-pins", action="store_true")
    a = ap.parse_args(argv)
    root = Path(a.root).resolve()

    if a.check_pins:
        problems, nfiles, nlits = check_pins(root)
        for p in problems:
            print(f"pins: {p}")
        print(f"pins: FAIL {len(problems)} problems" if problems else f"pins: OK {nfiles} files {nlits} literals")
        return EXIT_FAIL if problems else EXIT_OK

    try:
        if a.reason is None or not a.reason.strip():
            raise Refused("--reason is required and must not be empty (it is recorded in the diff report)")
        classes = [c.strip() for c in a.classes.split(",") if c.strip()]
        unknown = [c for c in classes if c not in CLASSES]
        if unknown or not classes:
            raise Refused(f"unknown class {unknown or a.classes!r}; known classes: {', '.join(CLASSES)}")
        dirty = git_dirty(root)
        if dirty:
            raise Refused(f"dirty tree ({len(dirty)} path(s)): {', '.join(dirty[:10])}; commit or remove them first")
        build = Path(a.build_dir).resolve() if a.build_dir else root / "build" / "windows-msvc"
        mcp_exe = binary(build, a.config, "midigenesis_mcp")
        tests_exe = binary(build, a.config, "mg_core_tests")
        if "mcp" in classes:
            check_fresh(root, mcp_exe, with_tests=False)
            a.version = a.version or cmake_version(build)
            if not a.version:
                raise Refused(f"server version unknown: no CMakeCache.txt in {build}; pass --version")
        if "regression" in classes or "journeys" in classes:
            check_fresh(root, tests_exe, with_tests=True)
    except Refused as e:
        print(f"update_goldens: REFUSED {e}")
        return EXIT_REFUSED

    server = a.mcp_server.split("|") if a.mcp_server else [str(mcp_exe), "--verbose"]
    targets = {"mcp": [f"{INTEROP}/{p.name}" for p in (root / INTEROP).glob("*.expected.jsonl")] + [CATALOG],
               "regression": [f"tests/fixtures/regression/{p.name}" for p in
                              (root / "tests/fixtures/regression").glob("library_v*.txt")],
               "journeys": [f"tests/fixtures/round5_journeys/oracles/{p.name}" for p in
                            (root / "tests/fixtures/round5_journeys/oracles").glob("*.json")],
               "pins": [MANIFEST]}
    before = snapshot(root, sorted({r for c in classes for r in targets[c]}))
    written = set()
    try:
        for c in classes:
            if c == "mcp":
                written |= set(class_mcp(root, a, server))
            elif c == "regression":
                written |= set(class_regression(root, a, tests_exe))
            elif c == "journeys":
                written |= set(class_journeys(root, a, tests_exe))
            elif c == "pins":
                written |= set(regen_pins(root))
    except (RuntimeError, OSError, subprocess.SubprocessError) as e:
        print(f"update_goldens: FAIL {e}")
        return EXIT_FAIL
    after = snapshot(root, sorted(written | set(before)))
    files = [file_entry(rel, before.get(rel), after[rel]) for rel in sorted(after)
             if rel not in before or norm(before[rel]) != norm(after[rel])]
    rc, head, _ = run(["git", "-C", root, "rev-parse", "HEAD"])
    report = {"schema": "mg.goldens.report/1", "reason": a.reason, "revision": head.strip() if rc == 0 else None,
              "dirty": False, "classes": classes, "files": files, "changed_files": len(files)}
    out = Path(a.report) if a.report else root / "out" / "goldens-report.json"
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_bytes((json.dumps(report, indent=2, ensure_ascii=True) + "\n").encode("utf-8"))
    for f in files:
        extra = "".join(f" {k}={','.join(f[k])}" for k in ("tools_added", "tools_removed", "tools_changed") if f[k])
        print(f"update_goldens: {f['path']} {f['changed_lines']} line(s){extra}")
    print(f"update_goldens: OK {len(files)} changed (report {out})")
    return EXIT_OK


if __name__ == "__main__":
    sys.exit(main())
