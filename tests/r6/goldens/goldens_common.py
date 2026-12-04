"""MG-651 shared helpers for the governance.r6_* golden tests (stdlib only, offline, python -I)."""
import difflib
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
STDIO_SCRIPT = ROOT / "tests" / "cmake" / "mcp_stdio_test.cmake"
FAKE_SERVER = HERE / "fake_mcp_server.py"
REGISTRY = HERE / "planted_registry.json"
MODEL_REF_A = "a" * 63 + "1"
SCHEMA_A = "b" * 63 + "2"


class Failure(Exception):
    pass


def check(cond, msg):
    if not cond:
        raise Failure(msg)


def run(argv, cwd=None, env=None, timeout=300):
    r = subprocess.run([str(a) for a in argv], cwd=cwd, env=env, capture_output=True, timeout=timeout)
    return r.returncode, r.stdout.decode("utf-8", "replace"), r.stderr.decode("utf-8", "replace")


def sha256_file(p) -> str:
    return hashlib.sha256(Path(p).read_bytes()).hexdigest()


def read_lines(p):
    return Path(p).read_text(encoding="utf-8").replace("\r", "").splitlines()


def changed_lines(a_lines, b_lines) -> int:
    """Number of changed lines between two line lists (an added, removed or replaced line counts once)."""
    n = 0
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(a=a_lines, b=b_lines, autojunk=False).get_opcodes():
        if tag != "equal":
            n += max(i2 - i1, j2 - j1)
    return n


def changed_lines_dirs(a_dir, b_dir) -> int:
    names = sorted({p.name for p in Path(a_dir).iterdir()} | {p.name for p in Path(b_dir).iterdir()})
    total = 0
    for name in names:
        a = Path(a_dir) / name
        b = Path(b_dir) / name
        total += changed_lines(read_lines(a) if a.exists() else [], read_lines(b) if b.exists() else [])
    return total


def planted_header(include_dir, model_ref=MODEL_REF_A, schema=SCHEMA_A):
    d = Path(include_dir) / "midigenesis" / "mgl"
    d.mkdir(parents=True, exist_ok=True)
    (d / "examples.h").write_text(
        f'// planted\ninline constexpr const char* kModelReferenceSha256 = "{model_ref}";\n', encoding="utf-8")
    (d / "schema.h").write_text(
        f'// planted\ninline constexpr const char* kMglSchemaSha256 = "{schema}";\n', encoding="utf-8")


def write_registry(path, mutate=None):
    data = json.loads(REGISTRY.read_text(encoding="utf-8"))
    if mutate:
        mutate(data["tools"])
    Path(path).write_text(json.dumps(data, indent=1, sort_keys=True), encoding="utf-8")
    return Path(path)


def server_args(registry, version="9.9.9", model_ref=MODEL_REF_A, schema=SCHEMA_A, extra=()):
    args = ["-I", str(FAKE_SERVER), "--registry", str(registry), "--version", version, "--model-ref-sha", model_ref,
            "--schema-sha", schema, "--verbose", *extra]
    return "|".join(args)


def stdio_script(cmake, inp, sargs, version="9.9.9", header_dir=None, expected=None, catalog=None,
                 write_expected=None, write_tools=None, expect_lines=None, script=STDIO_SCRIPT):
    argv = [cmake, f"-DEXE={sys.executable}", f"-DINPUT={inp}", f"-DSERVER_ARGS={sargs}", f"-DVERSION={version}",
            "-DMIN_STDERR_LINES=2"]
    if header_dir:
        argv.append(f"-DHEADER_DIR={header_dir}")
    if expected:
        argv.append(f"-DEXPECTED={expected}")
    if catalog:
        argv.append(f"-DTOOLS_CATALOG={catalog}")
    if write_expected:
        argv.append(f"-DWRITE_EXPECTED={write_expected}")
    if write_tools:
        argv.append(f"-DWRITE_TOOLS={write_tools}")
    if expect_lines is not None:
        argv.append(f"-DEXPECT_LINES={expect_lines}")
    argv += ["-P", str(script)]
    return run(argv)


def tempdir(prefix):
    return Path(tempfile.mkdtemp(prefix=prefix))


def rmtree(p):
    shutil.rmtree(p, ignore_errors=True)


def git(repo, *args, env=None):
    e = dict(os.environ)
    e.update({"GIT_AUTHOR_NAME": "planted", "GIT_AUTHOR_EMAIL": "planted@example.invalid",
              "GIT_COMMITTER_NAME": "planted", "GIT_COMMITTER_EMAIL": "planted@example.invalid",
              "GIT_CONFIG_NOSYSTEM": "1"})
    if env:
        e.update(env)
    rc, out, err = run(["git", "-C", repo, "-c", "core.autocrlf=false", "-c", "commit.gpgsign=false", *args], env=e)
    if rc != 0:
        raise Failure(f"git {' '.join(args)} failed: {err.strip()}")
    return out.strip()


def init_repo(repo):
    Path(repo).mkdir(parents=True, exist_ok=True)
    git(repo, "init", "-q", "-b", "main")
    return Path(repo)


def commit_all(repo, message):
    git(repo, "add", "-A")
    git(repo, "commit", "-q", "--allow-empty", "-m", message)
    return git(repo, "rev-parse", "HEAD")


def main_wrapper(name, body):
    try:
        body()
    except Failure as e:
        print(f"{name}: FAIL {e}")
        return 1
    except Exception as e:  # noqa: BLE001 - any crash is a failure of the check, reported on one line
        print(f"{name}: FAIL {type(e).__name__}: {e}")
        return 1
    print(f"{name}: OK")
    return 0
