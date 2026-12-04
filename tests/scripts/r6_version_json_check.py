"""cli.r6_version_json (MG-645, R6-003): build provenance from `--version --json` of every CLI the Round 6 runner calls.

usage: r6_version_json_check.py MIDIGENESIS CMAKE SOURCE_DIR WORK_DIR [MIDIGENESIS_WS MIDIGENESIS_WS_MCP]

- Each program prints one JSON object with exactly compiler, fpMode, buildType, engineVersion, sourceCommit and qt,
  exits 0, and the programs of one tree print identical objects; plain --version is unchanged; --version followed by
  another argument exits 2 with no JSON; no value holds a path separator or the user name.
- The configure-time source commit capture (cmake/MidiGenesisBuildProvenance.cmake in script mode) gives the exact
  commit for a clean temporary git repository, `<commit>-dirty` after an uncommitted change and `unknown` outside git.
- An exported bundle's reproducibility manifest carries `build` equal to midigenesis --version --json, and a manifest
  without it still reproduces.
Offline: local processes and a local temporary git repository only.
"""
import getpass
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

KEYS = {"compiler", "fpMode", "buildType", "engineVersion", "sourceCommit", "qt"}
COMMIT = re.compile(r"^([0-9a-f]{40}(-dirty)?|unknown)$")
FAILS = []


def check(cond, msg):
    if not cond:
        FAILS.append(msg)
        print("FAIL:", msg)


def run(args, **kw):
    return subprocess.run([str(a) for a in args], capture_output=True, text=True, timeout=120, **kw)


def version_json(exe):
    name = Path(exe).stem
    r = run([exe, "--version", "--json"])
    check(r.returncode == 0, f"{name} --version --json exit {r.returncode}: {r.stderr.strip()[:200]}")
    lines = [ln for ln in r.stdout.splitlines() if ln.strip()]
    check(len(lines) == 1, f"{name} --version --json prints one line (got {len(lines)})")
    try:
        obj = json.loads(lines[0]) if lines else {}
    except json.JSONDecodeError as e:
        check(False, f"{name} --version --json is not JSON: {e}")
        return {}
    check(set(obj) == KEYS, f"{name} keys {sorted(obj)} != {sorted(KEYS)}")
    check(isinstance(obj.get("qt"), bool), f"{name} qt is a boolean")
    for k in KEYS - {"qt"}:
        check(isinstance(obj.get(k), str) and 0 < len(obj.get(k, "")) <= 64, f"{name} {k} is a 1..64 byte string")
    check(bool(COMMIT.match(str(obj.get("sourceCommit", "")))), f"{name} sourceCommit format: {obj.get('sourceCommit')}")
    check(obj.get("fpMode") in {"precise", "fast", "strict", "unknown"}, f"{name} fpMode {obj.get('fpMode')}")
    check(obj.get("buildType") in {"Debug", "Release", "RelWithDebInfo", "MinSizeRel", "unknown"}, f"{name} buildType {obj.get('buildType')}")
    check(str(obj.get("engineVersion", "")).startswith("midigenesis "), f"{name} engineVersion {obj.get('engineVersion')}")
    try:
        user = getpass.getuser().lower()
    except Exception:  # noqa: BLE001 - no user name available means nothing to compare
        user = ""
    for k, v in obj.items():
        if isinstance(v, str):
            check("/" not in v and "\\" not in v, f"{name} {k} holds a path separator")
            check(not user or len(user) < 3 or user not in v.lower(), f"{name} {k} holds the user name")
    # Plain --version stays one non-JSON line; another argument after --version is a usage error without JSON.
    plain = run([exe, "--version"])
    check(plain.returncode == 0 and plain.stdout.strip() and not plain.stdout.strip().startswith("{"), f"{name} plain --version unchanged")
    bad = run([exe, "--version", "--yaml"])
    check(bad.returncode == 2, f"{name} --version --yaml exit {bad.returncode} (want 2)")
    check("{" not in bad.stdout, f"{name} --version --yaml prints no JSON")
    print(f"{name}: {lines[0] if lines else ''}")
    return obj


def capture(cmake, source, directory, env):
    git = os.environ.get("MG_GIT") or shutil.which("git")
    pre = [f"-DGIT_EXECUTABLE={git}"] if git else []  # the git the build found; ctest's PATH may not list it
    r = run([cmake, *pre, f"-DMG_PROVENANCE_DIR={directory}", "-P", Path(source) / "cmake" / "MidiGenesisBuildProvenance.cmake"], env=env)
    m = re.search(r"MG_SOURCE_COMMIT=(\S+)", r.stdout + r.stderr)
    check(r.returncode == 0 and m is not None, f"capture script failed: {r.returncode} {r.stderr.strip()[:200]}")
    return m.group(1) if m else ""


def check_capture(cmake, source, work):
    git = os.environ.get("MG_GIT") or shutil.which("git")  # MG_GIT: the git CMake found (ctest PATH may not list it)
    base = Path(tempfile.mkdtemp(prefix="r6vj-", dir=work))
    repo = base / "repo"
    repo.mkdir()
    outside = base / "outside"
    outside.mkdir()
    env = dict(os.environ, GIT_CONFIG_NOSYSTEM="1", GIT_AUTHOR_NAME="t", GIT_AUTHOR_EMAIL="t@invalid",
               GIT_COMMITTER_NAME="t", GIT_COMMITTER_EMAIL="t@invalid", GIT_CEILING_DIRECTORIES=str(base))
    check(capture(cmake, source, outside, env) == "unknown", "outside git -> unknown")
    if not git:
        check(False, "git not found: clean and -dirty capture cannot be checked")
        return
    for args in (["init", "-q"], ["config", "commit.gpgsign", "false"]):
        run([git, *args], cwd=repo, env=env)
    (repo / "a.txt").write_text("one\n", encoding="utf-8")
    run([git, "add", "a.txt"], cwd=repo, env=env)
    r = run([git, "commit", "-q", "-m", "one"], cwd=repo, env=env)
    check(r.returncode == 0, f"git commit in temp repo: {r.stderr.strip()[:200]}")
    head = run([git, "rev-parse", "HEAD"], cwd=repo, env=env).stdout.strip()
    clean = capture(cmake, source, repo, env)
    check(clean == head and len(head) == 40, f"clean capture {clean} != {head}")
    (repo / "a.txt").write_text("two\n", encoding="utf-8")
    dirty = capture(cmake, source, repo, env)
    check(dirty == head + "-dirty", f"dirty capture {dirty} != {head}-dirty")
    print(f"capture: clean={clean} dirty={dirty} outside=unknown")


def check_manifest(midigenesis, work, expected):
    out = Path(tempfile.mkdtemp(prefix="r6vj-bundle-", dir=work))
    proj = out / "song.mgproj"
    r = run([midigenesis, "generate", "--preset", "pop", "--seed", "7", "--out", out / "song.mid", "--project", proj])
    check(r.returncode == 0, f"generate exit {r.returncode}: {r.stderr.strip()[:200]}")
    r = run([midigenesis, "export", proj, "--dir", out, "--name", "Bundle", "--no-audio"])
    check(r.returncode == 0, f"export exit {r.returncode}: {r.stderr.strip()[:200]}")
    settings = out / "Bundle" / "generation_settings.json"
    if not settings.exists():
        check(False, f"no {settings}")
        return
    m = json.loads(settings.read_text(encoding="utf-8"))
    check(m.get("build") == expected, f"manifest build {m.get('build')} != {expected}")
    r = run([midigenesis, "reproduce", settings])
    check(r.returncode == 0 and "identical" in r.stdout, f"reproduce with build: {r.returncode} {r.stdout.strip()[:200]}")
    old = dict(m)
    old.pop("build", None)
    legacy = out / "legacy_settings.json"
    legacy.write_text(json.dumps(old), encoding="utf-8")
    r = run([midigenesis, "reproduce", legacy])
    check(r.returncode == 0 and "identical" in r.stdout, f"reproduce without build: {r.returncode} {r.stdout.strip()[:200]}")
    print(f"manifest build: {json.dumps(m.get('build'), sort_keys=True)}")


def main(argv):
    if len(argv) not in (5, 7):
        print(__doc__)
        return 2
    argv = [argv[0]] + [str(Path(a).resolve()) if Path(a).exists() else a for a in argv[1:]]
    midigenesis, cmake, source, work = argv[1:5]
    Path(work).mkdir(parents=True, exist_ok=True)
    base = version_json(midigenesis)
    for exe in argv[5:7]:
        obj = version_json(exe)
        check(obj == base, f"{Path(exe).stem} differs from midigenesis: {obj} vs {base}")
    if len(argv) == 7:
        check(base.get("qt") is True, "Qt programs built: qt must be true")
    check_capture(cmake, source, work)
    check_manifest(midigenesis, work, base)
    if FAILS:
        print(f"r6_version_json_check: {len(FAILS)} failure(s)")
        return 1
    print("r6_version_json_check: OK")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
