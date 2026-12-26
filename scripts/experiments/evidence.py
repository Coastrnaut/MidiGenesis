"""Evidence pipeline command line (MG-786 and its successors); since MG-964 (Round 7) a thin wrapper over mg_evidence.

Every form below is unchanged; the work is done by the mg_evidence command named beside it, and stdout, stderr and the
exit code pass through unparsed (exit codes, R6-061: 0 done with the verdict in `outcome`, 2 usage, 3 io,
5 validation, 7 refused; 1 internal).

  check [--root DIR] [--registry FILE]                      mg_evidence registry check
  registry --write [--root DIR] [--registry FILE]           mg_evidence registry write
  run-all [--out DIR | --resume RUN] [--dry-run] [--only Exx] [--rerun-all] [--jobs N] [--clock T]
          [--bin-root DIR | --dev-bin DIR] [--root DIR] [--registry FILE]       mg_evidence run-all
  bundle RUN [--out FILE] / verify BUNDLE                    mg_evidence bundle write / bundle verify
  selfcheck RUN [--phase pre|post|all] (--bin-root DIR | --dev-bin DIR)         mg_evidence selfcheck
  wording [FILE...]                                          mg_evidence result wording
  results write|check                                        mg_evidence results write|check
  validity write|check|summary-check [--studio EXE]          mg_evidence cards fold|check|check --summary-only
  lineage write|query|check ...                              mg_evidence lineage ...
  claims holm|table [--root DIR] [--out DIR]                 mg_evidence claims holm|table
  tables [--out DIR] [--family-table FILE] / drift-check     mg_evidence tables render / tables drift
  cleanroom ... / reproduce --build-dir DIR ...              mg_evidence cleanroom / reproduce
  release assemble|check ...                                 mg_evidence release assemble|check
  build-freeze --check-only [--commit REV] / build-check X   mg_evidence build freeze --check-only / build check X

Still Python (named exemptions, tests/governance/portability/thin_wrappers_retained.txt): `build-freeze` without --check-only
(the owner's freeze run), `release pins`, `results self-test|test` and `validity test`, with the functions
scripts/experiments/e26/analysis.py and the E26 tests import (bundle, compare_bundles, cleanroom_build, checkout_state,
sha256_file, step, worktree_kept, Fail) and math_runtime (tests/r6/stats/r7/make_pins.py). `cli-reference` was replaced by the
catalog page target (`mg_core_tests r6_studio_catalog_check cli_reference <cli.md> [--write]`, MG-916) and exits 2.

mg_evidence is found by --evidence-bin DIR, MG_EVIDENCE (a file or a folder), the --dev-bin / --bin-root folder, then
the repository build trees (absent: exit 3). Analyses started through it run with this interpreter (MG_EVIDENCE_PYTHON).
Offline: no provider, no network, 0 USD. Contract: specs/964-mg-964-slim-evidence-py/contracts/evidence-forwarding.md.
"""
import argparse
import concurrent.futures
import contextlib
import datetime
import decimal
import io
import json
import math
import os
import platform
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import time
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import freeze  # noqa: E402
import stats  # noqa: E402
import run_experiment as RX  # noqa: E402
from run_experiment import (RESULTS, git, read_json, scripts_sha256, sha256, sha256_lf,  # noqa: E402
                            wording_problems)

EXIT_OK, EXIT_USAGE, EXIT_IO, EXIT_VALIDATION = 0, 2, 3, 5
REGISTRY = "scripts/experiments/evidence_registry.json"
EVIDENCE_BUILD = "docs/lab/engineering/rounds/round6/evidence-build.json"
FIXTURE_MANIFEST = "tests/fixtures/r6/manifest.json"
INDEX_ROW = re.compile(r"^\| \[(E\d+)\]\(#e\d+\) \| (.*?) \| (\w+) \|.*\| (R6-\d+(?:, R6-\d+)*) \| ([\w-]+) \| "
                       r"`([0-9a-f]{64})` \|\s*$", re.M)

# ------------------------------------------------------------------------------- forwarding (MG-964, Round 7)
# evidence.py form -> (mg_evidence words, whether the command takes --root). The old default root was this file's
# repository, so --root is added when the form had it and the caller did not give it.
FORWARD = {"check": (["registry", "check"], True), "run-all": (["run-all"], True), "bundle": (["bundle", "write"], False),
           "verify": (["bundle", "verify"], False), "selfcheck": (["selfcheck"], True),
           "wording": (["result", "wording"], True), "lineage": (["lineage"], False), "claims": (["claims"], True),
           "tables": (["tables", "render"], True), "drift-check": (["tables", "drift"], True),
           "cleanroom": (["cleanroom"], True), "reproduce": (["reproduce"], True), "release": (["release"], True),
           "build-freeze": (["build", "freeze"], True), "build-check": (["build", "check"], True)}
VALIDITY = {"write": ["cards", "fold"], "check": ["cards", "check"], "summary-check": ["cards", "check", "--summary-only"]}
RENAMED = {"--test-probe-cmd": "--probe-cmd"}  # selfcheck: the test-only probe option has its plain name in mg_evidence
RUNNER_FORMS = ("run-all", "reproduce", "release")  # the old forms ran the run_experiment.py beside this file


def given(rest, name) -> bool:
    return any(a == name or a.startswith(name + "=") for a in rest)


def forward(words, rest, root) -> int:
    """Start `mg_evidence <words> <rest>` (and --root REPO when the form takes it and none was given)."""
    try:
        tool, looked, rest = RX.find_evidence(rest)
    except RX.EvidenceRefused as r:  # MG-769 amendment 001 (FZ-01 F2): a registered run takes only the frozen tool
        print(f"error: refused: {r}", file=sys.stderr)
        return 7
    if tool is None:
        print(f"error: mg_evidence not found (looked in: {', '.join(looked) or 'nothing'})", file=sys.stderr)
        return EXIT_IO
    if root and not given(rest, "--root"):
        rest = rest + ["--root", str(Path(__file__).resolve().parents[2])]
    if words[0] in RUNNER_FORMS and not given(rest, "--runner"):
        rest = rest + ["--runner", str(Path(__file__).resolve().parent / "run_experiment.py")]
    env = dict(os.environ)
    env.setdefault("MG_EVIDENCE_PYTHON", sys.executable)
    sys.stdout.flush()
    return subprocess.run([str(tool), *words, *rest], env=env).returncode


def route(argv):
    """(mg_evidence words, rest, takes --root) of a forwarded form, or None when the form stays Python."""
    cmd, rest = argv[0], argv[1:]
    if cmd == "registry":
        return (["registry", "write"] if "--write" in rest else ["registry"]), [a for a in rest if a != "--write"], True
    if cmd == "results":
        return None if rest[:1] in (["self-test"], ["test"]) else (["results"], rest, True)
    if cmd == "validity":
        if rest[:1] == ["test"]:
            return None
        return (VALIDITY[rest[0]] if rest and rest[0] in VALIDITY else ["cards"]), rest[1:] if rest else [], True
    if cmd == "release" and rest[:1] == ["pins"]:
        return None
    if cmd == "build-freeze" and "--check-only" not in rest:
        return None
    if cmd == "selfcheck":
        rest = [RENAMED.get(a, a) for a in rest]
    words, root = FORWARD[cmd]
    return words, rest, root


def main(argv=None) -> int:
    argv = sys.argv[1:] if argv is None else argv
    if argv and argv[0] in ("-h", "--help"):
        print(__doc__.strip())
        return EXIT_OK
    if argv and argv[0] == "cli-reference":
        print("error: cli-reference was replaced by the catalog page target (see MG-916): "
              "mg_core_tests r6_studio_catalog_check cli_reference <cli.md> [--write]", file=sys.stderr)
        return EXIT_USAGE
    if not argv or (argv[0] not in FORWARD and argv[0] not in ("registry", "results", "validity")):
        print(f"error: unknown form {argv[0] if argv else '(none)'}; see `evidence.py --help`", file=sys.stderr)
        return EXIT_USAGE
    routed = route(argv)
    if routed is not None:
        return forward(*routed)
    return kept_main(argv)


def kept_main(argv) -> int:
    """The forms that stay Python: build-freeze without --check-only, release pins, results self-test|test, validity
    test (their old argument handling, unchanged)."""
    root = Path(__file__).resolve().parents[2]
    try:
        if argv[0] == "results":
            fails = [f"self-test: {f}" for f in results_self_test()]
            if argv[1] == "test":
                fails += results_check(root)
            for f in fails:
                print(f"FAIL {f}")
            if fails:
                return 1
            print({"self-test": "evidence self-test: OK", "test": "r6_results_registry: OK"}[argv[1]])
            return 0
        ap = argparse.ArgumentParser(prog="evidence.py " + argv[0])
        if argv[0] == "build-freeze":
            ap.add_argument("--commit", default="main")
            ap.add_argument("--check-only", action="store_true")
            ap.add_argument("--rebuild", action="store_true")
            ap.add_argument("--rehearse", action="store_true")
        else:
            ap.add_argument("action")
        for opt in {"build-freeze": ("--root",), "validity": ("--studio", "--root"),
                    "release": ("--root", "--out", "--registry", "--bin-root", "--dev-bin", "--run", "--reproduce-build",
                                "--manuscript", "--studio", "--release", "--bundle", "--commit")}[argv[0]]:
            ap.add_argument(opt)
        try:
            a = ap.parse_args(argv[1:])
        except SystemExit as e:
            return EXIT_OK if e.code == 0 else EXIT_USAGE
        root = Path(a.root).resolve() if a.root else root
        if argv[0] == "release":
            if a.action != "pins":
                raise Fail(EXIT_USAGE, f"release {a.action}: not a Python form")
            a.registry_path = Path(a.registry).resolve() if a.registry else root / REGISTRY
        elif argv[0] == "validity" and a.action != "test":
            raise Fail(EXIT_USAGE, f"validity {a.action}: not a Python form")
        if argv[0] == "build-freeze":
            print(dumps(build_freeze(root, a)), end="")
            return EXIT_OK
        if argv[0] == "release":
            doc = release_pins(root, a)
            print(dumps(doc), end="")
            print(f"release pins: {doc['outcome']} records={doc['records']} inputs={doc['inputs']} "
                  f"defects={len(doc['defects'])}")
            return EXIT_OK if doc["outcome"] == "verified" else EXIT_VALIDATION
        if not a.studio:
            raise Fail(EXIT_USAGE, "validity test needs --studio <midigenesis_ws>")
        studio = Path(a.studio).resolve()
        if not studio.is_file():
            raise Fail(EXIT_IO, f"studio program {studio.name} missing")
        fails = validity_self_test(studio)
        for f in fails:
            print(f"FAIL {f}")
        doc = validity_check(root, studio)  # the committed state chains and is current too
        for x in doc["broken"] + doc["stale"]:
            print(f"FAIL committed: {x}")
        print("r6_validity_cards_cite_results: OK" if not fails and doc["outcome"] == "ok" else
              f"r6_validity_cards_cite_results: FAILED ({len(fails)} self-test, committed {doc['outcome']})")
        return EXIT_OK
    except Fail as f:
        print(f"error: {f}", file=sys.stderr)
        return f.code


# ------------------------------------------------------------------------------- kept Python (MG-964 named exemptions)
# BEGIN kept evidence.py
import hashlib  # noqa: E402  (the kept code only: bundle hashes)
import zipfile  # noqa: E402  (the kept code only: bundle zip)
class Fail(Exception):
    """The tool could not do its job: an exit code of 2, 3 or 5 with one diagnostic line."""

    def __init__(self, code, msg):
        super().__init__(msg)
        self.code = code


def dumps(doc) -> str:
    return json.dumps(doc, indent=2, sort_keys=True, allow_nan=False) + "\n"


# ------------------------------------------------------------------------------------------------------ registry
def index(root: Path) -> dict:
    """{Exx: {title, weight, features [R6], cost, sha256, text}} from the experiments Index and entry texts."""
    try:
        text = freeze.read_text_lf(root / freeze.EXPERIMENTS)
    except OSError as e:
        raise Fail(EXIT_IO, f"cannot read {freeze.EXPERIMENTS}: {e}")
    texts = freeze.entry_texts(text)
    out = {}
    for m in INDEX_ROW.finditer(text):
        eid, title, weight, feats, cost, sha = m.groups()
        out[eid] = {"title": title, "weight": weight, "features": [f.strip() for f in feats.split(",")],
                    "cost": cost, "sha256": sha, "text": texts.get(eid)}
    return out


# ------------------------------------------------------------------------------------------------------ atomic writes
# MG-789: the pipeline's own files are written whole or not at all; `point()` is the test-only kill point hook
# (--test-pause-file / --test-pause-at), inert unless those options are given.
HOOK = {"file": None, "at": 0, "n": 0}


def point(label):
    if HOOK["file"] is None:
        return
    HOOK["n"] += 1
    paused = HOOK["n"] == HOOK["at"]
    with open(HOOK["file"], "a", encoding="utf-8") as f:
        f.write(f"{HOOK['n']} {label}\n" + (f"PAUSED {HOOK['n']} {label}\n" if paused else ""))
    if paused:
        time.sleep(900)  # the test kills the process tree here


def atomic_write(path: Path, data: bytes):
    tmp = path.with_name(f".{path.name}.tmp")
    with open(tmp, "wb") as f:
        f.write(data)
        f.flush()
        os.fsync(f.fileno())
    point(f"atomic:{path.name}")
    os.replace(tmp, path)


def canon_json(doc) -> bytes:
    return json.dumps(doc, sort_keys=True, separators=(",", ":"), ensure_ascii=False).encode("utf-8")


# ------------------------------------------------------------------------------------------------------ bundle (MG-791)
BUNDLE_SCHEMA = "midigenesis.r6.bundle_manifest.v1"
VERIFY_SCHEMA = "midigenesis.r6.bundle_verify.v1"
ENV_FILES = ("run.log", "journal.jsonl", "resume.json", "selfcheck-probe.json")   # environment part as a whole
NOT_INPUT = ("bundle.zip", "bundle-manifest.json")
BINARY = (".mid", ".midi", ".zip", ".wav", ".png", ".gz")
VOLATILE_KEYS = frozenset((
    "started_utc", "ended_utc", "utc", "timestamp", "duration_s", "duration_ms", "elapsed_s", "elapsed_ms", "host",
    "hostname", "pid", "cwd", "binary_sha256_informational", "envelope_sha256", "manifest_sha256", "samples",
    "achieved_interval_ms", "bound_sweeps", "recorded_inputs", "run_environment"))
ISO = re.compile(r"\d{4}-\d\d-\d\dT\d\d:\d\d(?::\d\d)?(?:\.\d+)?(?:Z|[+-]\d\d:?\d\d)")
ABS = re.compile(r"(?:\b[A-Za-z]:[\\/]|\\\\[^\\\s])[^\s\"'<>|*?]*")
ZIP_DATE = (1980, 1, 1, 0, 0, 0)


def volatile_str(x) -> bool:
    return isinstance(x, str) and bool(ISO.search(x) or ABS.search(x) or re.match(r"/[A-Za-z]", x))


def strip_volatile(v):
    """A JSON value without volatile keys and strings, floats rounded to 12 significant digits."""
    if isinstance(v, dict):
        return {k: strip_volatile(x) for k, x in v.items() if k not in VOLATILE_KEYS and not volatile_str(x)}
    if isinstance(v, list):
        return [strip_volatile(x) for x in v if not volatile_str(x)]
    if isinstance(v, float):
        return float(f"{v:.12g}")
    return v


def canonical(rel: str, raw: bytes) -> bytes:
    """The content form of one run-folder file (contracts/bundle.md)."""
    if rel.lower().endswith(BINARY):
        return raw
    try:
        text = raw.decode("utf-8").replace("\r\n", "\n")
    except UnicodeDecodeError:
        return raw
    try:
        if rel.endswith(".json"):
            return (json.dumps(strip_volatile(json.loads(text)), sort_keys=True, indent=2, ensure_ascii=False)
                    + "\n").encode("utf-8")
        if rel.endswith(".jsonl"):
            lines = [json.dumps(strip_volatile(json.loads(ln)), sort_keys=True, separators=(",", ":"),
                                ensure_ascii=False) for ln in text.split("\n") if ln.strip()]
            return "".join(ln + "\n" for ln in lines).encode("utf-8")
    except ValueError:
        pass  # not JSON after all: canonical text
    return ABS.sub("<path>", ISO.sub("<utc>", text)).encode("utf-8")


def utf8_sorted(names):
    return sorted(names, key=lambda s: s.encode("utf-8"))


# ---- chore C30(b): the runtime a build or run used, recorded only (no compiler or runtime pin) ----
JOB_FALLBACK = re.compile(r"mg_job_run: no private desktop \(([^)\n]*)\)")
JOB_PRIVATE = re.compile(r"mg_job_run: (?:using a |on a )?private desktop")


def math_runtime() -> str:
    """The C runtime behind erfc/exp/log on this machine, as mg::platform::mathRuntime() prints it:
    "ucrtbase <file version>" on Windows, "glibc <version>" on Linux, "libsystem_m macOS <product version>" on macOS
    (chore C48-2; sysctl kern.osproductversion, as the C++ seam), "<library> unknown" when unreadable."""
    if sys.platform == "darwin":
        import ctypes
        libc = ctypes.CDLL("/usr/lib/libSystem.B.dylib")
        buf, size = ctypes.create_string_buffer(64), ctypes.c_size_t(63)
        if libc.sysctlbyname(b"kern.osproductversion", buf, ctypes.byref(size), None, ctypes.c_size_t(0)) == 0 and buf.value:
            return "libsystem_m macOS " + buf.value.decode("ascii", "replace")
        return "libsystem_m unknown"
    if sys.platform != "win32":
        lib, version = platform.libc_ver()
        return f"{lib} {version}" if lib else "libc unknown"
    import ctypes
    from ctypes import wintypes
    k32, ver = ctypes.WinDLL("kernel32"), ctypes.WinDLL("version")
    k32.GetModuleHandleW.restype = wintypes.HMODULE
    k32.GetModuleFileNameW.argtypes = [wintypes.HMODULE, wintypes.LPWSTR, wintypes.DWORD]
    handle = k32.GetModuleHandleW("ucrtbase.dll")
    path = ctypes.create_unicode_buffer(32768)
    if not handle or not k32.GetModuleFileNameW(handle, path, 32768):
        return "ucrtbase unknown"
    size = ver.GetFileVersionInfoSizeW(path.value, None)
    data, info, length = ctypes.create_string_buffer(max(size, 1)), ctypes.c_void_p(), wintypes.UINT()
    if not size or not ver.GetFileVersionInfoW(path.value, 0, size, data) or \
            not ver.VerQueryValueW(data, "\\", ctypes.byref(info), ctypes.byref(length)):
        return "ucrtbase unknown"
    ms, ls = struct.unpack_from("<II", ctypes.string_at(info.value, 16), 8)  # VS_FIXEDFILEINFO dwFileVersionMS/LS
    return f"ucrtbase {ms >> 16}.{ms & 0xFFFF}.{ls >> 16}.{ls & 0xFFFF}"


def crt_mode(tree: Path = None) -> str:
    """How the binaries link the C runtime, from the build tree's CMakeCache.txt: the MSVC runtime library setting or
    a /MD or /MT flag; CMake's default on MSVC is the DLL runtime (MultiThreadedDLL)."""
    if sys.platform != "win32":
        return "shared libc"
    cache = {}
    try:
        for ln in ((tree / "CMakeCache.txt").read_text(encoding="utf-8", errors="replace").splitlines() if tree else []):
            if ":" in ln and "=" in ln and not ln.startswith(("#", "//")):
                cache[ln.split(":", 1)[0]] = ln.split("=", 1)[1].strip()
    except OSError:
        pass
    lib = cache.get("CMAKE_MSVC_RUNTIME_LIBRARY")
    flags = " ".join(cache.get(k, "") for k in ("CMAKE_CXX_FLAGS", "CMAKE_CXX_FLAGS_RELEASE"))
    if lib:
        return f"{'static' if 'DLL' not in lib else 'dynamic'} ({lib})"
    if re.search(r"[/-]MT\b", flags):
        return "static (/MT)"
    if re.search(r"[/-]MD\b", flags):
        return "dynamic (/MD)"
    return "dynamic (MultiThreadedDLL, the CMake default)"


def job_desktop(texts) -> str:
    """Whether the logged job went through C26's private desktop: "fallback:<reason>" when mg_job_run printed its
    fallback line, "private" when it said it used one, "none" when no mg_job_run desktop line was logged."""
    for t in texts:
        m = JOB_FALLBACK.search(t)
        if m:
            return f"fallback:{m.group(1)}"
    return "private" if any(JOB_PRIVATE.search(t) for t in texts) else "none"


def runtime_record(texts=(), tree: Path = None) -> dict:
    """The record block certificate B reads at the candidate commit and at each run of record (evidence-build.json
    "runtime" and the bundle's environment/environment.json "runtime"). Recorded only, never a gate."""
    rt = math_runtime()
    return {"crt_mode": crt_mode(tree), "ucrtbase": rt.split(" ", 1)[1] if rt.startswith("ucrtbase ") else None,
            "math_runtime": rt, "job_desktop": job_desktop(list(texts)),
            "note": "recorded only (chore C30b); no compiler or runtime pin"}


def read_texts(paths) -> list:
    out = []
    for p in paths:
        try:
            out.append(Path(p).read_bytes().decode("utf-8", errors="replace"))
        except OSError:
            pass
    return out


def bundle_rows(entries: dict) -> list:
    return [{"path": n, "part": n.split("/")[0], "size": len(entries[n]), "sha256": sha256(entries[n])}
            for n in utf8_sorted(entries)]


def part_root(rows, part) -> str:
    return sha256(canon_json([{k: r[k] for k in ("path", "size", "sha256")} for r in rows if r["part"] == part]))


def bundle(run: Path, out: Path = None) -> dict:
    """Write the deterministic bundle of a run folder (zip and bundle-manifest.json beside it)."""
    if not run.is_dir():
        raise Fail(EXIT_IO, f"run folder {run.name} missing or not a folder")
    files = utf8_sorted(p.relative_to(run).as_posix() for p in run.rglob("*")
                        if p.is_file() and p.relative_to(run).as_posix() not in NOT_INPUT and not p.name.endswith(".tmp"))
    if not files:
        raise Fail(EXIT_IO, f"run folder {run.name} is empty")
    entries, whole, kept = {}, [], []
    for rel in files:
        raw = (run / rel).read_bytes()
        if rel.rsplit("/", 1)[-1] in ENV_FILES or rel.split("/")[-2:-1] == ["recorded"]:
            entries["environment/raw/" + rel] = raw
            whole.append(rel)
            continue
        entries["content/" + rel] = canonical(rel, raw)
        if entries["content/" + rel] != raw:
            entries["environment/raw/" + rel] = raw
            kept.append(rel)
    logs = read_texts(run / rel for rel in files if rel.endswith((".log", ".jsonl", ".txt")))
    entries["environment/environment.json"] = dumps({"host": platform.node(), "python": platform.python_version(),
                                                     "whole": whole, "raw_kept": kept,
                                                     "runtime": runtime_record(logs)}).encode("utf-8")
    rows = bundle_rows(entries)
    manifest = {"schema": BUNDLE_SCHEMA, "run_id": run.name, "files": rows,
                "content_root": part_root(rows, "content"), "environment_root": part_root(rows, "environment")}
    entries["bundle-manifest.json"] = dumps(manifest).encode("utf-8")
    buf, names = io.BytesIO(), utf8_sorted(entries)
    with zipfile.ZipFile(buf, "w", zipfile.ZIP_STORED) as z:
        for i, name in enumerate(names):
            zi = zipfile.ZipInfo(name, date_time=ZIP_DATE)
            zi.compress_type, zi.create_system, zi.external_attr = zipfile.ZIP_STORED, 3, 0o100644 << 16
            z.writestr(zi, entries[name])
            if i == len(names) // 2:
                point("bundle:mid")
    out = out or run / "bundle.zip"
    atomic_write(out, buf.getvalue())
    atomic_write(out.with_name("bundle-manifest.json"), entries["bundle-manifest.json"])
    return {"schema": BUNDLE_SCHEMA, "outcome": "bundled", "run_id": run.name, "files": len(rows),
            "content_root": manifest["content_root"], "environment_root": manifest["environment_root"]}


def verify(path: Path) -> dict:
    """Recompute every hash of a bundle and both roots; names each mismatching, missing or unlisted entry."""
    try:
        z = zipfile.ZipFile(path)
    except (OSError, zipfile.BadZipFile) as e:
        raise Fail(EXIT_IO, f"cannot read bundle {path.name}: {e}")
    with z:
        names = z.namelist()
        try:
            man = json.loads(z.read("bundle-manifest.json"))
            listed = {r["path"]: r for r in man["files"]}
            if man.get("schema") != BUNDLE_SCHEMA:
                raise ValueError("schema")
        except (KeyError, ValueError, TypeError) as e:
            raise Fail(EXIT_VALIDATION, f"bundle {path.name} has no valid bundle-manifest.json ({e})")
        bad = [{"path": n, "reason": "unlisted"} for n in names if n != "bundle-manifest.json" and n not in listed]
        for name, r in listed.items():
            if name not in names:
                bad.append({"path": name, "reason": "missing"})
                continue
            data = z.read(name)
            if len(data) != r.get("size"):
                bad.append({"path": name, "reason": "size"})
            elif sha256(data) != r.get("sha256"):
                bad.append({"path": name, "reason": "sha256"})
        rows = list(listed.values())
        for part in ("content", "environment"):
            if part_root(rows, part) != man.get(f"{part}_root"):
                bad.append({"path": f"{part}_root", "reason": "root"})
    return {"schema": VERIFY_SCHEMA, "outcome": "bundle_mismatch" if bad else "verified", "files": len(listed),
            "content_root": man.get("content_root"), "mismatches": bad}


def line(phase, check_name, ok, detail, observed=None):
    out = {"phase": phase, "check": check_name, "status": "pass" if ok else "fail", "detail": detail}
    if observed is not None:
        out["observed"] = observed
    return out


# ------------------------------------------------------------------------------------------------------ main


# ---- results registry for the paper (MG-679, R6-058) ----
#
# Lists every preregistered entry with its evidence weight, claim family, status and, once it has run, the values of its
# result files (results/E-NN/result.json and manifest.json, written by run_experiment.py). Null, contrary and
# not-estimable results are listed like supporting ones: nothing is selected. Values are copied, never recomputed; only
# raw p is listed (Holm runs once, in R6-090). registry.md (the paper table) is rendered from the registry only.

RESULTS_SCHEMA = "mg.r6.results_registry/1"
STATUS = {None: "not_run", "not_run": "not_run", "not_estimable": "not_estimable",
          "support": "run", "null": "run", "contrary": "run"}


def sha256_file(path: Path):
    return hashlib.sha256(path.read_bytes()).hexdigest() if path.is_file() else None


def title_of(entry) -> str:
    for line in entry.text.split("\n")[1:]:
        if line.startswith("**") and line.endswith("**"):
            return line.strip("*")
    return ""


def results_build(root: Path) -> dict:
    """The registry: one row per entry in entry order, and the problems found in the result files."""
    entries, _ = freeze.load(root)
    results = root / RESULTS
    rows, problems = [], []
    for eid, e in entries.items():
        folder = results / f"E-{e.number}"
        res = read_json(folder / "result.json") if folder.is_dir() else None
        man = read_json(folder / "manifest.json") if folder.is_dir() else None
        if folder.is_dir():
            if res is None:
                problems.append(f"{eid}: result folder without a readable result.json")
            elif man is None:
                problems.append(f"{eid}: result.json without its manifest.json")
        res = res or {}
        outcome = res.get("outcome")
        if res:
            if res.get("entry") != eid or res.get("entry_sha256") != e.sha256:
                problems.append(f"{eid}: result.json names entry {res.get('entry')} with hash {res.get('entry_sha256')}, "
                                f"not the frozen entry")
            if res.get("weight") != e.weight or res.get("family") != e.family:
                problems.append(f"{eid}: result.json weight/family {res.get('weight')}/{res.get('family')} differ from "
                                f"the entry ({e.weight}/{e.family})")
            if outcome not in STATUS:
                problems.append(f"{eid}: unknown outcome {outcome!r}")
            if man is not None and man.get("outcome") != outcome:
                problems.append(f"{eid}: manifest outcome {man.get('outcome')} differs from result outcome {outcome}")
        primary = res.get("primary") or {}
        rows.append({
            "id": eid, "title": title_of(e), "weight": e.weight, "family": e.family,
            "claims": freeze._list(e.fields.get("Claims and reasons")), "moves": e.moves,
            "status": STATUS.get(outcome, "not_run"), "outcome": outcome,
            "estimate": primary.get("estimate"), "interval": primary.get("interval"),
            "p_raw": primary.get("p_raw"), "mde": primary.get("mde"), "reason": res.get("reason"),
            "of_record": res.get("of_record"),
            "result_sha256": sha256_file(folder / "result.json"), "manifest_sha256": sha256_file(folder / "manifest.json"),
        })
    known = {f"E-{e.number}" for e in entries.values()}
    if results.is_dir():
        for p in sorted(results.iterdir()):
            if p.is_dir() and p.name.startswith("E-") and p.name not in known:
                problems.append(f"{p.name}: result folder for an entry that is not in the experiments file")
    return {"schema": RESULTS_SCHEMA, "experiments": freeze.EXPERIMENTS, "entries": rows, "problems": problems}


def _cell(v) -> str:
    if v is None:
        return "-"
    if isinstance(v, list):
        return ", ".join(_cell(x) for x in v) if v else "-"
    return str(v).replace("|", "\\|")


def results_md(reg: dict) -> str:
    """The paper table: every entry, in entry order, values as recorded."""
    cols = ["id", "title", "weight", "family", "claims", "status", "outcome", "estimate", "interval", "p_raw", "mde", "reason"]
    lines = ["# Round 6 results registry", "",
             f"Rendered by `python -I scripts/experiments/evidence.py results write` from the result files only "
             f"({len(reg['entries'])} entries of {reg['experiments']}; raw p only, Holm runs in R6-090). Do not edit.",
             "", "| " + " | ".join(cols) + " |", "|" + "---|" * len(cols)]
    lines += ["| " + " | ".join(_cell(r[c]) for c in cols) + " |" for r in reg["entries"]]
    if reg["problems"]:
        lines += ["", "## Problems", ""] + [f"- {p}" for p in reg["problems"]]
    return "\n".join(lines) + "\n"


def results_dump(reg: dict) -> str:
    return json.dumps(reg, indent=2, sort_keys=True, ensure_ascii=False) + "\n"


def results_write(root: Path) -> int:
    reg = results_build(root)
    out = root / RESULTS
    out.mkdir(parents=True, exist_ok=True)
    (out / "registry.json").write_bytes(results_dump(reg).encode("utf-8"))
    (out / "registry.md").write_bytes(results_md(reg).encode("utf-8"))
    for p in reg["problems"]:
        print(f"problem: {p}")
    return 1 if reg["problems"] else 0


def results_check(root: Path) -> list:
    """Failures: problems in the files, entries missing from or changed in the committed registry, stale files."""
    fresh = results_build(root)
    out = root / RESULTS
    fails = list(fresh["problems"])
    entries, _ = freeze.load(root)
    if len(fresh["entries"]) != len(entries):
        fails.append(f"registry lists {len(fresh['entries'])} entries, the experiments file has {len(entries)}")
    committed = read_json(out / "registry.json")
    if committed is None:
        return fails + [f"{RESULTS}/registry.json is missing; run evidence.py results write"]
    have = {r.get("id"): r for r in committed.get("entries", [])}
    for r in fresh["entries"]:
        c = have.get(r["id"])
        if c is None:
            fails.append(f"{r['id']}: missing from the committed registry (status {r['status']}, outcome {r['outcome']})")
        elif c.get("outcome") != r["outcome"]:
            fails.append(f"{r['id']}: committed outcome {c.get('outcome')} differs from the result file ({r['outcome']})")
    if not fails:
        if (out / "registry.json").read_bytes() != results_dump(fresh).encode("utf-8"):
            fails.append(f"{RESULTS}/registry.json differs from a fresh build; run evidence.py results write")
        md = out / "registry.md"
        if not md.is_file() or md.read_bytes() != results_md(fresh).encode("utf-8"):
            fails.append(f"{RESULTS}/registry.md differs from a fresh build; run evidence.py results write")
    return fails


# ---- self-test on a synthetic root ----

def _entry(n: int, weight: str, family: str) -> str:
    return "\n".join([f"## E{n:02d}", "", f"**Synthetic entry {n}**", "",
                      f"- **Claims and reasons**: C20-R{n}", f"- **Evidence weight**: {weight}",
                      f"- **Claim family (Holm)**: {family}", f"- **Claim reasons it may move**: C20-R{n}"])


def _result(root: Path, entry, outcome: str, **extra):
    folder = root / RESULTS / f"E-{entry.number}"
    folder.mkdir(parents=True, exist_ok=True)
    res = {"entry": entry.id, "entry_sha256": entry.sha256, "weight": entry.weight, "family": entry.family,
           "outcome": outcome, **extra}
    (folder / "result.json").write_text(json.dumps(res), encoding="utf-8")
    (folder / "manifest.json").write_text(json.dumps({"outcome": outcome}), encoding="utf-8")
    return folder


def results_self_test() -> list:
    fails = []

    def expect(cond, what):
        if not cond:
            fails.append(what)

    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        exp = root / freeze.EXPERIMENTS
        exp.parent.mkdir(parents=True)
        specs = [(1, "contrast", "F1"), (2, "contrast", "F1"), (3, "contrast", "F2"), (4, "census", "none"),
                 (5, "check", "none"), (6, "by_construction", "none")]
        exp.write_text("# Experiments\n\n" + "\n\n".join(_entry(*s) for s in specs) + "\n", encoding="utf-8")
        entries, _ = freeze.load(root)
        e = list(entries.values())
        primary = {"estimate": 0.25, "interval": [0.1, 0.4], "p_raw": 0.012, "mde": 0.2}
        _result(root, e[0], "support", primary=primary)
        _result(root, e[1], "null", primary=dict(primary, estimate=0.01, p_raw=0.61))
        _result(root, e[2], "contrary", primary=dict(primary, estimate=-0.3, p_raw=0.004))
        _result(root, e[3], "not_estimable", reason="no paired units", coverage=[{"arm": "a", "n": 0}])
        _result(root, e[4], "not_run", reason="freeze_mismatch")
        # e[5]: no result folder
        reg = results_build(root)
        rows = {r["id"]: r for r in reg["entries"]}
        expect(reg["problems"] == [], f"clean synthetic set has problems: {reg['problems']}")
        expect([r["id"] for r in reg["entries"]] == [x.id for x in e], "every entry once, in entry order")
        expect([rows[x.id]["status"] for x in e] == ["run", "run", "run", "not_estimable", "not_run", "not_run"],
               "status per outcome")
        expect([rows[x.id]["outcome"] for x in e] == ["support", "null", "contrary", "not_estimable", "not_run", None],
               "outcome per result file")
        expect(rows["E01"]["estimate"] == 0.25 and rows["E01"]["interval"] == [0.1, 0.4] and rows["E01"]["p_raw"] == 0.012
               and rows["E01"]["mde"] == 0.2, "primary values copied")
        expect(rows["E03"]["estimate"] == -0.3, "contrary listed with its estimate")
        expect(rows["E04"]["estimate"] is None and rows["E04"]["reason"] == "no paired units", "not estimable: reason, no effect")
        expect(rows["E01"]["result_sha256"] == sha256_file(root / RESULTS / "E-01" / "result.json"), "result hash")
        expect(rows["E06"]["result_sha256"] is None and rows["E06"]["weight"] == "by_construction", "no folder: not run")
        expect(rows["E01"]["family"] == "F1" and rows["E04"]["family"] is None, "families")
        md = results_md(reg)
        expect(all(f"| {x.id} |" in md for x in e) and "contrary" in md and "null" in md, "table lists every entry")
        expect(results_write(root) == 0 and results_check(root) == [], "written registry checks clean")
        reg_path = root / RESULTS / "registry.json"
        good = reg_path.read_bytes()

        def planted(mutate, needle, what):
            doc = json.loads(good)
            mutate(doc)
            reg_path.write_text(json.dumps(doc), encoding="utf-8")
            out = results_check(root)
            expect(any(needle in f for f in out), f"{what}: check output {out}")
            reg_path.write_bytes(good)

        planted(lambda d: d["entries"].pop(0), "E01: missing from the committed registry", "removed row")
        planted(lambda d: d["entries"][1].update(outcome="support"), "E02: committed outcome support differs", "changed outcome")
        # A result changes after the registry was written: stale.
        _result(root, e[1], "support", primary=primary)
        expect(any("E02: committed outcome null differs" in f for f in results_check(root)), "result changed after write")
        _result(root, e[1], "null", primary=dict(primary, estimate=0.01, p_raw=0.61))
        expect(results_check(root) == [], "restored set checks clean")
        # Problems in the result files.
        folder = _result(root, e[0], "support", primary=primary)
        res = json.loads((folder / "result.json").read_text(encoding="utf-8"))
        (folder / "result.json").write_text(json.dumps(dict(res, entry_sha256="0" * 64)), encoding="utf-8")
        expect(any("E01: result.json names entry" in p for p in results_build(root)["problems"]), "wrong entry hash")
        (folder / "result.json").write_text(json.dumps(dict(res, weight="census")), encoding="utf-8")
        expect(any("E01: result.json weight/family" in p for p in results_build(root)["problems"]), "wrong weight")
        (folder / "result.json").write_text(json.dumps(res), encoding="utf-8")
        (folder / "manifest.json").write_text(json.dumps({"outcome": "null"}), encoding="utf-8")
        expect(any("E01: manifest outcome null differs" in p for p in results_build(root)["problems"]), "manifest outcome")
        (folder / "manifest.json").unlink()
        expect(any("E01: result.json without its manifest.json" in p for p in results_build(root)["problems"]), "missing manifest")
        _result(root, e[0], "support", primary=primary)
        (root / RESULTS / "E-99").mkdir()
        expect(any("E-99: result folder for an entry" in p for p in results_check(root)), "unknown entry folder")
    return fails
DEFAULT_CLIS = ("midigenesis", "midigenesis_studio_core")


def bundle_entries(path: Path):
    """MG-791 verify of one bundle, then its entries (name -> bytes) and manifest."""
    v = verify(path)
    with zipfile.ZipFile(path) as z:
        entries = {n: z.read(n) for n in z.namelist() if n != "bundle-manifest.json"}
        man = json.loads(z.read("bundle-manifest.json"))
    return v, entries, man


def field_diff(a, b, at=""):
    """Dotted names of the leaves that differ between two JSON values (lists indexed [i])."""
    if isinstance(a, dict) and isinstance(b, dict):
        out = []
        for k in sorted(set(a) | set(b)):
            name = f"{at}.{k}" if at else str(k)
            out += [name] if (k in a) != (k in b) else field_diff(a[k], b[k], name)
        return out
    if isinstance(a, list) and isinstance(b, list) and len(a) == len(b):
        return [d for i, (x, y) in enumerate(zip(a, b)) for d in field_diff(x, y, f"{at}[{i}]")]
    return [] if a == b else [at or "."]


def env_fields(name: str, a: bytes, b: bytes) -> list:
    """The differing fields of one environment file: JSON leaves, JSON-lines `[line].leaf`, else `bytes`."""
    try:
        if name.endswith(".json"):
            return field_diff(json.loads(a), json.loads(b)) or ["bytes"]
        if name.endswith(".jsonl"):
            la, lb = [json.loads(x) for x in a.splitlines() if x.strip()], [json.loads(x) for x in b.splitlines() if x.strip()]
            return field_diff(la, lb) or ["bytes"]
    except ValueError:
        pass
    return ["bytes"]


def first_offset(a: bytes, b: bytes) -> int:
    n = min(len(a), len(b))
    return next((i for i in range(n) if a[i] != b[i]), n)


def compare_bundles(ref: Path, cand: Path) -> dict:
    """The comparison part of the clean-room report: verdict, roots, content and environment differences."""
    (rv, re_, rm), (cv, ce, cm) = bundle_entries(ref), bundle_entries(cand)
    doc = {"reference": {"bundle": ref.name, "content_root": rm.get("content_root")},
           "candidate": {"bundle": cand.name, "content_root": cm.get("content_root")},
           "content_differences": [], "environment_differences": [], "invalid": []}
    for side, v in (("reference", rv), ("candidate", cv)):
        if v["outcome"] != "verified":
            doc["invalid"].append({"bundle": side, "mismatches": v["mismatches"]})
    if doc["invalid"]:
        doc["outcome"] = "invalid_bundle"
        return doc
    for name in utf8_sorted(set(re_) | set(ce)):
        a, b = re_.get(name), ce.get(name)
        if a == b:
            continue
        rel = name.split("/", 1)[1]
        if name.startswith("content/"):
            if a is None or b is None:
                kind = "missing_in_reference" if a is None else "missing_in_candidate"
                doc["content_differences"].append({"path": rel, "kind": kind})
            else:
                doc["content_differences"].append({"path": rel, "kind": "bytes", "offset": first_offset(a, b)})
        else:
            fields = ["missing"] if a is None or b is None else env_fields(name, a, b)
            doc["environment_differences"].append({"path": rel, "fields": fields})
    same = rm.get("content_root") == cm.get("content_root") and not doc["content_differences"]
    doc["outcome"] = "identical" if same else "content_differs"
    return doc


def rel_to(root: Path, p: str) -> str:
    try:
        return Path(p).resolve().relative_to(root).as_posix()
    except ValueError:
        return "<external>/" + Path(p).name


def checkout_state(root: Path) -> dict:
    """HEAD, branches, worktrees (relative to the root) and porcelain status of the main checkout."""
    wt = git(root, "worktree", "list", "--porcelain") or ""
    return {"head": (git(root, "rev-parse", "HEAD") or "").strip(),
            "branches": sorted((git(root, "branch", "--list", "--format=%(refname)") or "").split()),
            "worktrees": sorted(rel_to(root, ln[9:]) for ln in wt.splitlines() if ln.startswith("worktree ")),
            "status": (git(root, "status", "--porcelain") or "").splitlines()}


def step(steps, name, cmd, cwd=None, timeout=7200) -> bool:
    try:
        p = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True, timeout=timeout)
        code = p.returncode
    except (OSError, subprocess.TimeoutExpired):
        code, p = -1, None
    steps.append({"name": name, "exit_code": code})
    return code == 0


def cleanroom_presets(rel: dict, presets: dict):
    """(configure preset, build preset) for the record's release configuration (chore C43). The record stores the
    CONFIGURE preset in `preset` (config_record: "windows-msvc") and the build preset in `named_as`
    ("windows-msvc-release"); a record holding a build-preset name in `preset` still resolves. (None, None) when no
    build preset of CMakePresets.json matches."""
    builds = {b.get("name"): b.get("configurePreset") for b in presets.get("buildPresets", [])}
    configures = {c.get("name") for c in presets.get("configurePresets", [])}
    preset, named = rel.get("preset") or "windows-msvc", rel.get("named_as") or "windows-msvc-release"
    if preset in builds:  # an older record that stored the build preset
        return builds[preset], preset
    if preset in configures and builds.get(named) == preset:
        return preset, named
    return None, None


CLEANROOM_RECORD = "cleanroom.json"
CLEANROOM_SCHEMA = "midigenesis.r6.cleanroom_build.v1"


def cleanroom_build(src: Path, root: Path, work: Path, steps) -> Path:
    """Configure and build the Release targets with the committed presets; returns the --bin-root folder or None.
    MG-769 amendment 001 (research ruling (b), E26 arm B): the folder is made fresh in this run (an existing one is
    refused, step cleanroom_exists), the worktree must be at the evidence-build source_commit (cleanroom_commit), and
    work/cleanroom.json records commit, presets, bin-root, every binary's sha256 and the parent's evidence-build record
    before the child starts; the child's registered preflight accepts that bin-root only through that record."""
    record = read_json(root / EVIDENCE_BUILD) or {}
    if (work / "bin").exists() or (work / CLEANROOM_RECORD).exists():
        steps.append({"name": "cleanroom_exists", "exit_code": EXIT_VALIDATION})
        return None
    top = (git(src, "rev-parse", "--show-toplevel") or "").strip()  # src's own repository only, never an enclosing one
    own = bool(top) and os.path.normcase(str(Path(top).resolve())) == os.path.normcase(str(src.resolve()))
    head = (git(src, "rev-parse", "HEAD") or "").strip() if own else ""
    if not head or head != record.get("source_commit"):
        steps.append({"name": "cleanroom_commit", "exit_code": EXIT_VALIDATION})
        return None
    rel = (record.get("configurations") or {}).get("release") or {}
    clis = rel.get("clis") or list(DEFAULT_CLIS)
    configure, build_preset = cleanroom_presets(rel, read_json(src / "CMakePresets.json") or {})
    if not configure or not step(steps, "configure", ["cmake", "--preset", configure], cwd=src):
        if not configure:
            steps.append({"name": "configure", "exit_code": EXIT_VALIDATION})
        return None
    tools = ("mg_evidence", "mg_evidence_poll", "mg_repo_check")  # MG-769 amendment 001 (FZ-01 F2): run-all needs them
    build = f"start /belownormal /wait /b cmake --build --preset {build_preset} -j 8 --target " \
            f"{' '.join([*clis, *tools])} & call exit %^errorlevel%"
    if not step(steps, "build", ["cmd", "/c", build], cwd=src):
        return None
    exe = next((p for p in sorted((src / "build").rglob(f"{clis[0]}.exe")) if p.parent.name == "Release"), None)
    if exe is None:
        steps.append({"name": "build_output", "exit_code": EXIT_IO})
        return None
    shutil.copytree(exe.parent, work / "bin" / "release")
    out = work / "bin"
    doc = {"schema": CLEANROOM_SCHEMA, "parent_entry": "E26", "root": str(src.resolve()), "commit": head,
           "preset": build_preset, "configure_preset": configure, "bin_root": str(out.resolve()),
           "binary_sha256": {p.name: sha256_file(p) for p in sorted((out / "release").iterdir()) if p.is_file()},
           "evidence_build": record}
    (work / CLEANROOM_RECORD).write_text(json.dumps(doc, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    return out
EVIDENCE_RELEASE = "docs/lab/engineering/rounds/round6/evidence-release"
RELEASE_PINS_SCHEMA = "midigenesis.r6.release_pins.v1"


def pinned_records(folder: Path):
    """(name, record) for every JSON record directly in folder that pins input sha256 values: `inputs` [{path, sha256}]
    read under run.paper_dir (citations.py's citation-integrity.json, and its copy citations.json in an assembly)."""
    for p in sorted(folder.glob("*.json")):
        doc = read_json(p)
        ins = doc.get("inputs") if isinstance(doc, dict) else None
        if isinstance(ins, list) and ins and isinstance(doc.get("run"), dict) and \
                all(isinstance(i, dict) and "path" in i and "sha256" in i for i in ins):
            yield p.name, doc


def checkout_bytes(root: Path, commit: str, rel: str):
    """A file's bytes at a commit as a checkout writes them (eol and filters applied, as the pins hash them), or None."""
    p = git_run(root, "cat-file", "--filters", f"{commit}:{rel}")
    return p.stdout if p.returncode == 0 else None


def pin_defects(root: Path, folder: Path, commit=None) -> tuple:
    """C41: each pinned record names its source_commit and each pinned input sha256 verifies against the candidate tree
    (the working tree under root, or the tree of commit). Returns (defects, records, inputs)."""
    defects, n_rec, n_in = [], 0, 0
    for name, doc in pinned_records(folder):
        n_rec += 1
        if not doc["run"].get("source_commit"):
            defects.append({"code": "no_source_commit", "detail": f"{name} pins input sha256 values but names no "
                                                                  "source_commit"})
        base = Path(str(doc["run"].get("paper_dir") or "."))
        if base.is_absolute() and root in base.resolve().parents:  # a record made outside the repository's own paper
            base = base.resolve().relative_to(root)
        for i in doc["inputs"]:
            n_in += 1
            rel = (base / str(i["path"])).as_posix()
            data = checkout_bytes(root, commit, rel) if commit else \
                ((root / rel).read_bytes() if (root / rel).is_file() else None)
            if data is None or sha256(data) != i["sha256"]:
                defects.append({"code": "stale_input", "detail": f"{name}: {rel} "
                                f"{'missing' if data is None else 'differs from the pinned sha256'} at "
                                f"{commit or 'the working tree'}; regenerate the record at the candidate commit"})
    return defects, n_rec, n_in


def release_pins(root: Path, a) -> dict:
    """`release pins`: the certificate-B input-pin check of the committed evidence-release folder (needs no manifest)."""
    rel = Path(a.release).resolve() if a.release else root / EVIDENCE_RELEASE
    if not rel.is_dir():
        raise Fail(EXIT_IO, f"release folder {rel.name} missing")
    commit = resolve(root, a.commit) if a.commit else None
    if a.commit and not commit:
        raise Fail(EXIT_USAGE, f"--commit {a.commit} is not a commit of {root.name}")
    defects, n_rec, n_in = pin_defects(root, rel, commit)
    return {"schema": RELEASE_PINS_SCHEMA, "outcome": "defects" if defects else "verified", "commit": commit,
            "records": n_rec, "inputs": n_in, "defects": defects}


# ------------------------------------------------------------------------------------------------------ validity (MG-807)
# `validity write|check|summary-check|test`: E41, E43 and E44 results, read only through the results registry (the R6-058
# bridge), folded into card-results files, the metric cards re-rendered by the shipped renderer
# (`midigenesis_ws studio metrics card --all`) and the validity summary written. Contract:
# specs/807-*/contracts/validity-command.md.
VALIDITY_SCHEMA = "mg.r6.validity/1"
VALIDITY_INDEX_SCHEMA = "mg.r6.validity_index/1"
CARD_RESULTS_SCHEMA = "midigenesis.r6.metric_card_results.v1"
VALIDITY_DIR = RESULTS + "/validity"
METRIC_CARDS = "tests/resources/generated/engineering/rounds/round6/metric-cards"
VALIDITY_SUMMARY = "docs/lab/engineering/rounds/round6/validity-summary.md"
VALIDITY_SOURCES = {"E41": "pairs.json", "E43": "metrics.json", "E44": "matrix.json"}
SUPPORT_RANK = {"not_supported": 0, "undetermined": 1, "supported": 2}  # worst case first (E43 metric in two constructs)


def card_render(root: Path, studio: Path, files=(), markdown=None) -> dict:
    """One call of the shipped renderer; its `result` ({count, cards[, pages]}). Refusal -> exit 5 naming it."""
    cmd = [str(studio), "studio", "metrics", "card", "--all"]
    if files:
        cmd += ["--results", ",".join(files)]
    if markdown:
        cmd += ["--markdown", markdown, "--overwrite"]
    try:
        r = subprocess.run(cmd + ["--json"], cwd=str(root), capture_output=True, text=True, timeout=600,
                           env=dict(os.environ, QT_QPA_PLATFORM="offscreen"))
        doc = json.loads(r.stdout)
    except (OSError, ValueError, subprocess.TimeoutExpired) as e:
        raise Fail(EXIT_IO, f"card renderer {Path(studio).name} failed: {e}")
    if not doc.get("ok"):
        raise Fail(EXIT_VALIDATION, f"card renderer refused: {(doc.get('error') or {}).get('message')}")
    return doc["result"]


def support(verdict, estimate=None, interval=None) -> dict:
    out = {"verdict": verdict}
    if isinstance(estimate, (int, float)) and not isinstance(estimate, bool) and math.isfinite(estimate):
        out["estimate"] = estimate
    if (isinstance(interval, list) and len(interval) == 2 and all(isinstance(x, (int, float)) and math.isfinite(x)
                                                                    for x in interval) and interval[0] <= interval[1]):
        out["interval"] = list(interval)
    return out


def fold_e41(res, side):
    """pairs.json: held -> holds, violated -> fails; every other state stays untested (FR-003, Research R3)."""
    rows = {}
    for p in side or []:
        word = {"held": "holds", "violated": "fails"}.get(p.get("state"))
        if word:
            rows.setdefault(p["metric"], {"metric": p["metric"], "relations": {}})["relations"][p["relation"]] = word
    return rows


def fold_e43(res, side):
    """metrics.json stratum H, control rows dropped: monotonicity from the row verdict (holds -> supported, fails ->
    not_supported, else undetermined; median song rho with its interval), known groups from the AUC interval (lower bound
    above 0.5 -> supported, upper bound at or below 0.5 -> not_supported, else undetermined); a metric of two constructs
    takes its worst row. A not_estimable result, or one without metric rows, marks every mapped metric undetermined
    (FR-006, never supported)."""
    rows = {}
    if res.get("outcome") == "not_estimable" or not side:
        cmap = (res.get("secondary") or {}).get("construct_map") or {}
        metrics = sorted({m for ms in cmap.values() for m, _ in ms} |
                         {r["metric"] for r in side or [] if not r.get("control")})
        return {m: {"metric": m, "known_groups": support("undetermined"), "monotonicity": support("undetermined")}
                for m in metrics}
    for r in side:
        if r.get("stratum") != "H" or r.get("control"):
            continue
        mono = support({"holds": "supported", "fails": "not_supported"}.get(r.get("verdict"), "undetermined"),
                       r.get("median_song_rho"), r.get("median_interval"))
        auc = r.get("auc") or {}
        iv = auc.get("interval") or [None, None]
        kv = ("supported" if isinstance(iv[0], (int, float)) and iv[0] > 0.5 else
              "not_supported" if isinstance(iv[1], (int, float)) and iv[1] <= 0.5 else "undetermined")
        kg = support(kv, auc.get("estimate"), iv)
        old = rows.get(r["metric"])
        if old:
            for k, v in (("known_groups", kg), ("monotonicity", mono)):
                if SUPPORT_RANK[v["verdict"]] < SUPPORT_RANK[old[k]["verdict"]]:
                    old[k] = v
        else:
            rows[r["metric"]] = {"metric": r["metric"], "known_groups": kg, "monotonicity": mono}
    return rows


def fold_e44(res, side):
    """matrix.json (the primary block, no control column): cluster label = the cluster's alphabetically first metric;
    a metric in no multi-metric cluster gets cluster `none` and no partners."""
    if not side:
        return {}
    names = side["metrics"]
    rho = [[float("nan") if v is None else v for v in row] for row in side["rho"]]
    ix = {m: i for i, m in enumerate(names)}
    rows = {}
    for c in stats.clusters_at(names, rho):
        for m in c:
            partners = [{"metric": o, "rho": round(rho[ix[m]][ix[o]], 6)} for o in c
                        if o != m and math.isfinite(rho[ix[m]][ix[o]])] if len(c) > 1 else []
            rows[m] = {"metric": m, "redundancy": {"cluster": c[0] if len(c) > 1 else "none", "partners": partners}}
    return rows


FOLDERS = {"E41": fold_e41, "E43": fold_e43, "E44": fold_e44}


def validity_fold(root: Path, studio: Path) -> dict:
    """Write results/validity/ (card-results files and index.json), the cards and the summary; the JSON summary."""
    reg = results_build(root)
    rows = {r["id"]: r for r in reg["entries"]}
    frozen, _ = freeze.load(root)
    known = {c["id"] for c in card_render(root, studio)["cards"]}
    out = root / VALIDITY_DIR
    out.mkdir(parents=True, exist_ok=True)
    for old in out.glob("E-*.json"):
        old.unlink()
    index = {"schema": VALIDITY_INDEX_SCHEMA, "files": [], "refused": [], "not_run": [], "entries": []}
    for eid, side_name in VALIDITY_SOURCES.items():
        e, row = frozen.get(eid), rows.get(eid) or {}
        folder = root / RESULTS / f"E-{e.number}" if e else None
        res = read_json(folder / "result.json") if folder else None
        if e is not None and res is None:
            index["not_run"].append(eid)
            index["entries"].append({"entry": eid, "state": "not run"})
            continue
        why = "not in the experiments file" if e is None else None
        res = res or {}
        disk = sha256_file(folder / "result.json") if folder else None
        problems = [p for p in reg["problems"] if p.startswith(f"{eid}:") or (e and p.startswith(f"E-{e.number}:"))]
        if why is None and problems:
            why = "results registry: " + "; ".join(problems)
        elif why is None and row.get("result_sha256") != disk:
            why = f"result.json sha256 {disk} differs from the registry's {row.get('result_sha256')}"
        side_path = folder / side_name if folder else None
        side = read_json(side_path) if why is None and side_path.is_file() else None
        folded = {}
        if why is None:
            try:
                folded = FOLDERS[eid](res, side)
            except (KeyError, TypeError, ValueError, AttributeError, IndexError) as ex:
                why = f"{side_name} malformed ({type(ex).__name__}: {ex})"
        unknown = sorted({m for r in folded.values() for m in [r["metric"]] +
                          [p["metric"] for p in (r.get("redundancy") or {}).get("partners", [])]} - known)
        if why is None and unknown:
            why = f"metric not in the metric registry: {', '.join(unknown)}"
        if why is not None:
            index["refused"].append({"entry": eid, "reason": why})
            index["entries"].append({"entry": eid, "state": "refused", "outcome": res.get("outcome"), "reason": why})
            continue
        doc = {"schema": CARD_RESULTS_SCHEMA, "entry": f"E-{e.number}", "entry_hash": e.sha256,
               "metrics": [folded[m] for m in sorted(folded)]}
        rel = f"{VALIDITY_DIR}/E-{e.number}.json"
        data = (json.dumps(doc, indent=1, sort_keys=True) + "\n").encode("utf-8")
        atomic_write(root / rel, data)
        index["files"].append({"file": rel, "sha256": sha256(data), "entry": eid,
                               "source_result": f"{RESULTS}/E-{e.number}/result.json", "source_result_sha256": disk,
                               "source_side": f"{RESULTS}/E-{e.number}/{side_name}" if side is not None else None,
                               "source_side_sha256": sha256_file(side_path) if side is not None else None})
        prim = res.get("primary") or {}
        index["entries"].append({"entry": eid, "state": "folded", "outcome": res.get("outcome"), "file": rel,
                                 "reason": res.get("reason"), "metrics": len(folded),
                                 "effective_number": {k: prim.get(k) for k in ("estimate", "interval")}
                                 if eid == "E44" else None})
    files = [f["file"] for f in index["files"]]
    atomic_write(out / "index.json", (json.dumps(index, indent=1, sort_keys=True) + "\n").encode("utf-8"))
    (root / METRIC_CARDS).mkdir(parents=True, exist_ok=True)
    cards = card_render(root, studio, files, METRIC_CARDS)["cards"]
    atomic_write(root / VALIDITY_SUMMARY, validity_summary_md(cards, index).encode("utf-8"))
    return {"schema": VALIDITY_SCHEMA, "outcome": "complete", "folded": [f["entry"] for f in index["files"]],
            "refused": index["refused"], "not_run": index["not_run"], "counts": card_counts(cards)}


def card_counts(cards) -> dict:
    """failing (relation fails, known groups / monotonicity not_supported), redundant (a cluster other than none),
    undetermined, untested (every untested field)."""
    n = {"failing": 0, "redundant": 0, "undetermined": 0, "untested": 0}
    for c in cards:
        r = c["results"]
        for v in [x["verdict"] for x in r["relations"].values()] + [r["known_groups"]["verdict"],
                                                                      r["monotonicity"]["verdict"]]:
            n["failing"] += v in ("fails", "not_supported")
            n["undetermined"] += v == "undetermined"
            n["untested"] += v == "untested"
        red = r["redundancy"]
        n["untested"] += red["verdict"] == "untested"
        n["redundant"] += red["verdict"] != "untested" and red.get("cluster") != "none"
    return n


def counts_line(n) -> str:
    return (f"Counts: failing {n['failing']}, redundant {n['redundant']}, undetermined {n['undetermined']}, "
            f"untested {n['untested']}.")


def validity_summary_md(cards, index) -> str:
    src = {f["file"]: f for f in index["files"]}

    def cite(v):
        f = (v.get("citation") or {}).get("file")
        return f"`{f}` | `{src[f]['source_result'] if f in src else '-'}`"

    lines = ["# Round 6 validity summary", "",
             "Written by `python -I scripts/experiments/evidence.py validity write` (MG-807) from the E41, E43 and E44 "
             "results read through the results registry; the metric cards in metric-cards/ are rendered from the same "
             "card-results files. Do not edit. Null, contrary and not-estimable results are listed like supporting ones; "
             "metric values are diagnostic, not quality.", "", counts_line(card_counts(cards)), "",
             "## Entries", "", "| entry | state | outcome | card-results file | reason |", "|---|---|---|---|---|"]
    for e in index["entries"]:
        lines.append(f"| {e['entry']} | {e['state']} | {e.get('outcome') or '-'} | "
                     f"{('`' + e['file'] + '`') if e.get('file') else '-'} | {_cell(e.get('reason') or '-')} |")
    fail, und, red = [], [], {}
    for c in cards:
        r = c["results"]
        fields = [(f"relation {k}", v) for k, v in sorted(r["relations"].items())] + \
                 [("known groups", r["known_groups"]), ("monotonicity", r["monotonicity"])]
        for name, v in fields:
            extra = "".join(f", {k} {_cell(v[k])}" for k in ("estimate", "interval") if k in v)
            if v["verdict"] in ("fails", "not_supported"):
                fail.append(f"| `{c['id']}` | {name} | {v['verdict']}{extra} | {cite(v)} |")
            elif v["verdict"] == "undetermined":
                und.append(f"| `{c['id']}` | {name} | undetermined{extra} | {cite(v)} |")
        if r["redundancy"]["verdict"] != "untested" and r["redundancy"].get("cluster") != "none":
            red.setdefault(r["redundancy"]["cluster"], []).append((c["id"], r["redundancy"]))
    head = ["| metric | field | verdict | card-results file | source result |", "|---|---|---|---|---|"]
    lines += ["", "## Failing relations and unsupported validity results", ""] + head + (fail or ["| - | - | - | - | - |"])
    lines += ["", "## Undetermined results", ""] + head + (und or ["| - | - | - | - | - |"])
    lines += ["", "## Redundancy clusters", "", "| cluster | metrics | card-results file | source result |",
              "|---|---|---|---|"]
    for k in sorted(red):
        lines.append(f"| `{k}` | {', '.join('`' + m + '`' for m, _ in red[k])} | {cite(red[k][0][1])} |")
    if not red:
        lines.append("| - | - | - | - |")
    unt = {"relations": 0, "known groups": 0, "monotonicity": 0, "redundancy": 0}
    for c in cards:
        r = c["results"]
        unt["relations"] += sum(v["verdict"] == "untested" for v in r["relations"].values())
        unt["known groups"] += r["known_groups"]["verdict"] == "untested"
        unt["monotonicity"] += r["monotonicity"]["verdict"] == "untested"
        unt["redundancy"] += r["redundancy"]["verdict"] == "untested"
    lines += ["", "## Untested fields", "", "| field | untested |", "|---|---|"] + \
        [f"| {k} | {v} |" for k, v in unt.items()]
    e44 = next((e for e in index["entries"] if e["entry"] == "E44"), {})
    p = e44.get("effective_number") or {}
    lines += ["", "## Effective number of metrics (E44)", ""]
    if e44.get("state") == "folded" and p.get("estimate") is not None:
        lines.append(f"Participation ratio {_cell(p['estimate'])}, interval [{_cell(p.get('interval'))}] "
                     f"({e44.get('outcome')}; `{RESULTS}/E-44/result.json`).")
    else:
        st = e44.get("state", "not run")
        lines.append("not run." if st == "not run" else f"not available ({st}; {e44.get('outcome') or '-'}).")
    return "\n".join(lines) + "\n"


def index_counts(text: str) -> dict:
    """The four counts re-derived from the committed metric-cards/index.md table."""
    n = {"failing": 0, "redundant": 0, "undetermined": 0, "untested": 0}
    for ln in text.replace("\r\n", "\n").split("\n"):
        cells = [c.strip() for c in ln.strip().strip("|").split(" | ")]
        if not ln.startswith("| [`") or len(cells) != 7:
            continue
        _h, f, u = (int(x) for x in cells[3].split(" / "))
        kg, mono, red = cells[4], cells[5], cells[6]
        n["failing"] += f + (kg == "not_supported") + (mono == "not_supported")
        n["undetermined"] += (kg == "undetermined") + (mono == "undetermined")
        n["untested"] += u + (kg == "untested") + (mono == "untested") + (red == "untested")
        n["redundant"] += red.startswith("cluster ") and red != "cluster none"
    return n


def validity_summary_check(root: Path) -> dict:
    idx, summ = root / METRIC_CARDS / "index.md", root / VALIDITY_SUMMARY
    if not idx.is_file() or not summ.is_file():
        raise Fail(EXIT_IO, f"{METRIC_CARDS}/index.md or {VALIDITY_SUMMARY} missing")
    n = index_counts(idx.read_text(encoding="utf-8"))
    ok = counts_line(n) in summ.read_text(encoding="utf-8").replace("\r\n", "\n").split("\n")
    return {"schema": VALIDITY_SCHEMA, "outcome": "ok" if ok else "stale", "counts": n,
            "findings": [] if ok else [f"{VALIDITY_SUMMARY} does not state `{counts_line(n)}`"]}


def validity_check(root: Path, studio: Path) -> dict:
    """The citation chain link by link, then a fresh rendering compared byte for byte with the committed pages."""
    broken, stale = [], []
    index = read_json(root / VALIDITY_DIR / "index.json")
    if not isinstance(index, dict) or index.get("schema") != VALIDITY_INDEX_SCHEMA:
        raise Fail(EXIT_IO, f"{VALIDITY_DIR}/index.json missing or not {VALIDITY_INDEX_SCHEMA}")
    reg = {r["id"]: r for r in results_build(root)["entries"]}
    files = {}
    for f in index.get("files", []):
        got = sha256_file(root / f["file"])
        if got != f["sha256"]:
            broken.append(f"{f['entry']}: {f['file']} sha256 {got} differs from the index's {f['sha256']}")
        src = sha256_file(root / f["source_result"])
        if src != f["source_result_sha256"]:
            broken.append(f"{f['entry']}: {f['source_result']} sha256 {src} differs from the folded "
                          f"{f['source_result_sha256']}")
        elif reg.get(f["entry"], {}).get("result_sha256") != f["source_result_sha256"]:
            broken.append(f"{f['entry']}: the registry's result_sha256 {reg.get(f['entry'], {}).get('result_sha256')} "
                          f"differs from the folded {f['source_result_sha256']}")
        if f.get("source_side") and sha256_file(root / f["source_side"]) != f.get("source_side_sha256"):
            broken.append(f"{f['entry']}: {f['source_side']} changed since the fold")
        files[f["file"]] = f["sha256"]
    tmp = root / "out" / f"validity-check-{os.getpid()}"
    tmp.mkdir(parents=True, exist_ok=True)
    try:
        cards = card_render(root, studio, list(files), tmp.relative_to(root).as_posix())["cards"]
        for c in cards:
            r = c["results"]
            for name, v in [(f"relations/{k}", x) for k, x in r["relations"].items()] + \
                    [("known_groups", r["known_groups"]), ("monotonicity", r["monotonicity"]),
                     ("redundancy", r["redundancy"])]:
                cit = v.get("citation") or {}
                if v["verdict"] != "untested" and files.get(cit.get("file")) != cit.get("sha256"):
                    broken.append(f"{c['id']}/{name}: cites {cit.get('file')} outside the fold index")
        for p in sorted(tmp.glob("*.md")):
            mine = root / METRIC_CARDS / p.name
            if not mine.is_file() or mine.read_bytes().replace(b"\r\n", b"\n") != p.read_bytes().replace(b"\r\n", b"\n"):
                stale.append(f"{METRIC_CARDS}/{p.name} differs from its regeneration")
        extra = {p.name for p in (root / METRIC_CARDS).glob("*.md")} - {p.name for p in tmp.glob("*.md")}
        stale += [f"{METRIC_CARDS}/{n} is not a rendered page" for n in sorted(extra)]
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    summ = validity_summary_check(root)
    stale += summ["findings"]
    return {"schema": VALIDITY_SCHEMA, "outcome": "broken" if broken else "stale" if stale else "ok",
            "broken": broken, "stale": stale, "counts": summ["counts"]}


def validity_plant(root: Path, eid: str, outcome: str, side, primary=None, reason=None, secondary=None):
    """A planted result folder recorded through the results registry (self-test only)."""
    e = freeze.load(root)[0][eid]
    d = root / RESULTS / f"E-{e.number}"
    d.mkdir(parents=True, exist_ok=True)
    res = {"entry": eid, "entry_sha256": e.sha256, "weight": e.weight, "family": e.family, "outcome": outcome,
           "primary": primary or {}, "reason": reason, "secondary": secondary or {}}
    (d / "result.json").write_text(json.dumps(res, indent=1, sort_keys=True) + "\n", encoding="utf-8")
    (d / "manifest.json").write_text(json.dumps({"entry": eid, "outcome": outcome}) + "\n", encoding="utf-8")
    for old in d.glob("*s.json"):
        if old.name in VALIDITY_SOURCES.values():
            old.unlink()
    if side is not None:
        (d / VALIDITY_SOURCES[eid]).write_text(json.dumps(side, indent=1, sort_keys=True), encoding="utf-8")


def validity_self_test(studio: Path) -> list:
    """US1-US3 and the four planted breaks of SC-004 on a temporary root; the failure list (empty = pass)."""
    fails = []

    def expect(ok, what):
        if not ok:
            fails.append(what)

    repo = Path(__file__).resolve().parents[2]
    with tempfile.TemporaryDirectory(prefix="mg807-") as td:
        root = Path(td) / "root"
        (root / freeze.EXPERIMENTS).parent.mkdir(parents=True)
        shutil.copyfile(repo / freeze.EXPERIMENTS, root / freeze.EXPERIMENTS)
        shutil.copytree(repo / METRIC_CARDS, root / METRIC_CARDS)
        paper = root / "docs/lab/paper/manuscript.md"
        paper.parent.mkdir(parents=True)
        paper.write_text("planted\n", encoding="utf-8")
        ids = [c["id"] for c in card_render(root, studio)["cards"]]
        a, b, c3, d4, e5 = ids[:5]
        doc = validity_fold(root, studio)
        expect(doc["not_run"] == ["E41", "E43", "E44"] and doc["counts"]["failing"] == 0,
               f"no-result state: {doc['not_run']} {doc['counts']}")
        expect("not run" in (root / VALIDITY_SUMMARY).read_text(encoding="utf-8"), "E44 not run in the summary")
        validity_plant(root, "E41", "contrary", [
            {"metric": a, "relation": "transpose", "state": "held"},
            {"metric": a, "relation": "tempo_scale", "state": "violated"},
            {"metric": b, "relation": "transpose", "state": "unchecked"},
            {"metric": b, "relation": "track_reorder", "state": "outside"}], reason="planted contrary")
        validity_plant(root, "E43", "not_estimable", None, reason="planted: holdout not verified",
                       secondary={"construct_map": {"planted": [[c3, 1]]}})
        validity_plant(root, "E44", "support", {"metrics": [a, d4, e5], "n": 24,
                                                "rho": [[1, 0.95, 0.1], [0.95, 1, 0.2], [0.1, 0.2, 1]]},
                       primary={"estimate": 2.4, "interval": [2.1, 2.7]})
        doc = validity_fold(root, studio)
        expect(doc["folded"] == ["E41", "E43", "E44"], f"folded {doc}")
        chk = validity_check(root, studio)
        expect(chk["outcome"] == "ok", f"US1/AC1 every cited field chains to the registry: {chk}")
        files = [f["file"] for f in read_json(root / VALIDITY_DIR / "index.json")["files"]]
        cards = {x["id"]: x["results"] for x in card_render(root, studio, files)["cards"]}
        expect(cards[a]["relations"]["transpose"]["verdict"] == "holds" and
               cards[a]["relations"]["tempo_scale"]["verdict"] == "fails" and
               cards[b]["relations"]["transpose"]["verdict"] == "untested", "FR-003 E41 mapping")
        expect(cards[c3]["known_groups"]["verdict"] == "undetermined" and
               cards[c3]["monotonicity"]["verdict"] == "undetermined" and cards[c3]["monotonicity"].get("citation"),
               f"US3/AC1 not_estimable E43 -> undetermined with citation: {cards[c3]}")
        expect(cards[a]["redundancy"].get("cluster") == min(a, d4) and cards[e5]["redundancy"].get("cluster") == "none",
               f"FR-003 E44 clusters: {cards[a]['redundancy']} {cards[e5]['redundancy']}")
        summ = (root / VALIDITY_SUMMARY).read_text(encoding="utf-8")
        expect("| E41 | folded | contrary |" in summ, "US2/AC2 a contrary result listed like a passing one")
        expect("Participation ratio 2.4, interval [2.1, 2.7]" in summ and "E-44/result.json" in summ,
               "US2/AC3 effective number with interval and file")
        expect(f"`{c3}` | known groups | undetermined" in summ, "US3 undetermined listed in the summary")
        sc = validity_summary_check(root)
        expect(sc["outcome"] == "ok" and sc["counts"] == doc["counts"] and sc["counts"]["failing"] == 1 and
               sc["counts"]["redundant"] == 2 and sc["counts"]["undetermined"] == 2,
               f"SC-003 summary counts equal card counts: {sc} {doc['counts']}")
        res41 = root / RESULTS / "E-41" / "result.json"
        saved = res41.read_bytes()
        res41.write_bytes(saved.replace(b"planted contrary", b"edited by hand"))
        chk = validity_check(root, studio)
        expect(chk["outcome"] == "broken" and any("E41" in x and "result.json" in x and "differs" in x
                                                  for x in chk["broken"]),
               f"US1/AC3 an edited result breaks the chain naming entry, file and hashes: {chk['broken']}")
        res41.write_bytes(saved)
        page = root / METRIC_CARDS / f"{a}.md"
        kept = page.read_bytes()
        page.write_bytes(kept.replace(b"| holds |", b"| fails |", 1))
        chk = validity_check(root, studio)
        expect(chk["outcome"] == "stale" and any(f"{a}.md" in x for x in chk["stale"]),
               f"US1/AC4 a hand-edited card differs from its regeneration: {chk['stale']}")
        page.write_bytes(kept)
        summ_p = root / VALIDITY_SUMMARY
        sk = summ_p.read_bytes()
        summ_p.write_bytes(sk.replace(b"Counts: failing 1,", b"Counts: failing 0,"))
        expect(validity_summary_check(root)["outcome"] == "stale", "SC-004 a stale summary is reported")
        summ_p.write_bytes(sk)
        validity_plant(root, "E41", "null", [{"metric": a, "relation": "transpose", "state": "held"}], reason="planted null")
        validity_fold(root, studio)
        expect("| E41 | folded | null |" in (root / VALIDITY_SUMMARY).read_text(encoding="utf-8"),
               "US3 a null E41 result listed in the Entries table like a supporting one")
        validity_plant(root, "E44", "support", {"metrics": [a, d4], "rho": "not a matrix"},
                       primary={"estimate": 2.4, "interval": [2.1, 2.7]})
        doc = validity_fold(root, studio)
        expect(any(r["entry"] == "E44" and "matrix.json malformed" in r["reason"] for r in doc["refused"]),
               f"FR-001 a malformed side file refuses the entry naming the file: {doc['refused']}")
        validity_plant(root, "E44", "support", {"metrics": [a, d4, e5], "n": 24,
                                                "rho": [[1, 0.95, 0.1], [0.95, 1, 0.2], [0.1, 0.2, 1]]},
                       primary={"estimate": 2.4, "interval": [2.1, 2.7]})
        validity_plant(root, "E41", "support", [{"metric": "no.such_metric", "relation": "transpose", "state": "held"}])
        doc = validity_fold(root, studio)
        expect(any(r["entry"] == "E41" and "no.such_metric" in r["reason"] for r in doc["refused"]),
               f"SC-004 an unregistered metric refuses the file naming it: {doc['refused']}")
        files = [f["file"] for f in read_json(root / VALIDITY_DIR / "index.json")["files"]]
        cards = {x["id"]: x["results"] for x in card_render(root, studio, files)["cards"]}
        expect(cards[a]["relations"]["transpose"]["verdict"] == "untested", "US1/AC2 a refused entry leaves untested")
        expect(validity_check(root, studio)["outcome"] == "ok", "the refused state still chains")
        expect(paper.read_text(encoding="utf-8") == "planted\n", "FR-008 docs/lab/paper/ unchanged")
    return fails


# ------------------------------------------------------------------------------- evidence build freeze (MG-769)
BUILD_SCHEMA = "midigenesis.r6.evidence_build.v1"
PRECONDITIONS = "docs/lab/engineering/rounds/round6/evidence-build-preconditions.json"
PRECONDITIONS_SCHEMA = "midigenesis.r6.evidence_build_preconditions.v1"
PARSER_INPUTS = "docs/lab/engineering/rounds/round6/parser-inputs.json"
PARSER_KEYS = ("prompt_key_parser_fix", "prompt_tempo_parser_fix")
LEDGER = ".autonomy/ledger.json"
HOLDOUT_HASH_FILE = "tests/fixtures/r6/holdout/sealed.sha256"   # the committed hash file only, never the sealed set
EVIDENCE_ROOT = "out/r6-evidence"
REHEARSAL_ROOT = "out/r6-evidence-rehearsal"   # --rehearse builds here; never a record
FREEZE_ID = "MG-769"
SHA_NOTE = ("binary sha256 values are informational only: MSVC binaries embed paths and link timestamps; builds are "
            "matched on source commit, build type, /fp mode, Qt flag and compiler")
STEP_LIMIT = 3 * 3600   # seconds per configure or build step
# name -> (configure preset, named as, extra environment flags, CLIs)
FREEZE_CONFIGS = {
    "release": ("windows-msvc", "windows-msvc-release", "",
                ("midigenesis", "midigenesis_ws", "midigenesis_ws_mcp", "midigenesis_studio_core")),
    "core-release": ("windows-msvc-core", "windows-msvc-core-release", "", ("midigenesis", "midigenesis_studio_core")),
    "fp-fast-probe": ("windows-msvc", "windows-msvc-release with /fp:fast", "CXXFLAGS=/fp:fast",
                      ("midigenesis", "midigenesis_ws", "midigenesis_ws_mcp", "midigenesis_studio_core")),
}
# MG-769 amendment 001 (FZ-01 F1): the evidence tools the runner starts, built, copied and hashed with the CLIs. Only
# release: every analysis step (Context.evidence), run-all and the poller run from the release folder and nowhere else
# (F2-F4); core-release and fp-fast-probe are reached only through the studio CLIs. They answer no version fields
# (mg_evidence --version --json names only its tool version), so they are matched by presence and sha256, not version.
# mg_repo_check is run-all's self-check observer (outbound probe), started from the same folder. mg_real_run is the
# paid runs' client (`<bin-root>/release/mg_real_run <command> ...`; MG-1081, before it the program real_validation of
# mg_qt_tests), built at the freeze commit and hashed here so paid runs use the frozen build too (owner 2026-12-09, "New
# candidate with both fixes").
FREEZE_TOOLS = {"release": ("mg_evidence", "mg_evidence_poll", "mg_repo_check", "mg_real_run")}


def cache_value(tree: Path, key: str) -> str:
    """One CMakeCache.txt value of a build tree ("" when absent)."""
    try:
        for ln in (tree / "CMakeCache.txt").read_text(encoding="utf-8", errors="replace").splitlines():
            if ln.startswith(key + ":"):
                return ln.split("=", 1)[1].strip()
    except OSError:
        pass
    return ""


def tree_make_program(tree: Path) -> str:
    """The build tool of a configured tree: CMAKE_MAKE_PROGRAM, or for a Visual Studio generator (which does not cache
    it under CMake 4.x) the MSBuild.exe of the generator's own instance (CMAKE_GENERATOR_INSTANCE), when that file
    exists; "" when neither is known (make_program_problem then refuses: not recorded)."""
    program = cache_value(tree, "CMAKE_MAKE_PROGRAM")
    if program or not cache_value(tree, "CMAKE_GENERATOR").startswith("Visual Studio"):
        return program
    instance = cache_value(tree, "CMAKE_GENERATOR_INSTANCE")
    msbuild = Path(instance) / "MSBuild" / "Current" / "Bin" / "amd64" / "MSBuild.exe" if instance else None
    return str(msbuild).replace("\\", "/") if msbuild is not None and msbuild.is_file() else ""


def make_program_problem(program: str):
    """MG-769 amendment 001 (FZ-02 safeguard 5): the freeze builds only with the Visual Studio / MSVC build tool (its
    MSBuild or its bundled ninja). A ninja found elsewhere on PATH (a Vivado install's, say) is refused."""
    if os.name == "nt" and program:  # CMake may cache 8.3 short names (C:/PROGRA~1/MICROS~4/...)
        import ctypes
        buf = ctypes.create_unicode_buffer(32768)
        if ctypes.windll.kernel32.GetLongPathNameW(program, buf, 32768):
            program = buf.value
    p = program.replace("\\", "/").lower()
    name = p.rsplit("/", 1)[-1]
    if not p:
        return "CMAKE_MAKE_PROGRAM not recorded in CMakeCache.txt"
    if "vivado" in p or "amddesigntools" in p or name not in ("ninja.exe", "msbuild.exe") or \
            "/microsoft visual studio/" not in p:
        return f"CMAKE_MAKE_PROGRAM {program} is not the Visual Studio/MSVC ninja or MSBuild"
    return None


def git_run(root: Path, *args, timeout=120):
    try:
        return subprocess.run(["git", "-C", str(root), *args], capture_output=True, timeout=timeout)
    except (OSError, subprocess.TimeoutExpired) as e:
        raise Fail(EXIT_IO, f"git {args[0]} could not run: {type(e).__name__}")


def resolve(root: Path, rev: str):
    p = git_run(root, "rev-parse", "--verify", "--quiet", f"{rev}^{{commit}}")
    return p.stdout.decode().strip() if p.returncode == 0 else None


def is_ancestor(root: Path, a: str, b: str) -> bool:
    return git_run(root, "merge-base", "--is-ancestor", a, b).returncode == 0


def show(root: Path, commit: str, rel: str):
    """Bytes of a file at a commit, or None."""
    p = git_run(root, "show", f"{commit}:{rel}")
    return p.stdout if p.returncode == 0 else None


def show_json(root: Path, commit: str, rel: str):
    raw = show(root, commit, rel)
    if raw is None:
        return None
    try:
        return json.loads(raw.decode("utf-8"))
    except ValueError:
        raise Fail(EXIT_VALIDATION, f"{rel} at {commit[:12]} is not valid JSON")


def main_checkout(root: Path) -> Path:
    """The main checkout of the repository `root` belongs to (the parent of the common git dir)."""
    p = git_run(root, "rev-parse", "--path-format=absolute", "--git-common-dir")
    if p.returncode != 0:
        raise Fail(EXIT_IO, "not a git checkout")
    return Path(p.stdout.decode().strip()).parent


def required_ids(ledger, preconditions) -> list:
    """The full MG-769 predecessor list of the ledger plus the later freeze-precondition ids."""
    if not isinstance(ledger, dict) or not isinstance(ledger.get("features"), list):
        raise Fail(EXIT_VALIDATION, "ledger without a features list")
    me = next((f for f in ledger["features"] if isinstance(f, dict) and f.get("id") == FREEZE_ID), None)
    if me is None or not isinstance(me.get("predecessors"), list):
        raise Fail(EXIT_VALIDATION, f"ledger has no {FREEZE_ID} entry with predecessors")
    later = [i.get("id") for i in (preconditions or {}).get("ids") or [] if isinstance(i, dict)]
    return sorted(set(me["predecessors"]) | set(later))


def check_ids(root: Path, ledger, ids, commit: str):
    """(checked rows, problems): each id passed (or not_applicable without a revision) with a gated revision that is an
    ancestor of `commit`."""
    feats = {f.get("id"): f for f in ledger["features"] if isinstance(f, dict)}
    rows, problems, seen = [], [], {}

    def verdict(rev):   # (known, ancestor), once per revision: many features share one gated revision
        if rev not in seen:
            known = bool(resolve(root, rev))
            seen[rev] = (known, known and is_ancestor(root, rev, commit))
        return seen[rev]

    for fid in ids:
        f = feats.get(fid)
        if f is None:
            problems.append(f"{fid}: not in the ledger (open)")
            continue
        state, rev = f.get("state"), f.get("source_revision")
        if state == "not_applicable" and not rev:
            rows.append({"id": fid, "state": state, "revision": None})
        elif state not in ("pass", "not_applicable"):
            problems.append(f"{fid}: state {state}")
        elif not rev:
            problems.append(f"{fid}: {state} without a source_revision")
        elif not verdict(rev)[0]:
            problems.append(f"{fid}: source_revision {rev} not in the history")
        elif not verdict(rev)[1]:
            problems.append(f"{fid}: source_revision {rev[:12]} is not an ancestor of {commit[:12]}")
        else:
            rows.append({"id": fid, "state": state, "revision": rev})
    return rows, problems


def parser_problems(root: Path, doc, commit: str) -> list:
    if not isinstance(doc, dict):
        return [f"{PARSER_INPUTS} missing"]
    out = []
    for key in PARSER_KEYS:
        d = doc.get(key) if isinstance(doc.get(key), dict) else {}
        branch = d.get("branch") or key
        if d.get("decision") == "merged":
            mc = d.get("merge_commit")
            if not mc or not resolve(root, mc) or not is_ancestor(root, mc, commit):
                out.append(f"{key} ({branch}): merged but merge_commit {mc} is not an ancestor of {commit[:12]}")
        elif d.get("decision") == "excluded":
            if not d.get("commit_checked"):
                out.append(f"{key} ({branch}): excluded without commit_checked")
        else:
            out.append(f"{key} ({branch}): decision {d.get('decision')!r} is neither merged nor excluded")
    return out


def parser_record(doc) -> dict:
    return {k: {f: doc[k].get(f) for f in ("decision", "merge_commit", "commit_checked")} for k in PARSER_KEYS}


def freeze_preconditions(root: Path, commit: str) -> dict:
    """The freeze verdict before anything is built (plan Design 1); everything is read at the freeze commit."""
    if not is_ancestor(root, commit, "main"):
        return {"outcome": "refused_commit_not_on_main", "problems": [f"{commit} is neither main nor an ancestor of it"]}
    ledger = show_json(root, commit, LEDGER)
    if ledger is None:
        raise Fail(EXIT_IO, f"{LEDGER} missing at {commit[:12]}")
    pre = show_json(root, commit, PRECONDITIONS)
    problems = [] if isinstance(pre, dict) and pre.get("schema") == PRECONDITIONS_SCHEMA else \
        [f"{PRECONDITIONS} missing or not {PRECONDITIONS_SCHEMA} at {commit[:12]}"]
    rows, open_ids = check_ids(root, ledger, required_ids(ledger, pre), commit)
    if problems or open_ids:
        return {"outcome": "refused_preconditions", "problems": problems + open_ids}
    parser = show_json(root, commit, PARSER_INPUTS)
    bad = parser_problems(root, parser, commit)
    if bad:
        return {"outcome": "refused_parser_inputs", "problems": bad}
    return {"outcome": "preconditions_ok", "problems": [], "checked": rows, "parser_inputs": parser_record(parser)}


def cache_flags(tree: Path) -> str:
    vals = {}
    try:
        for ln in (tree / "CMakeCache.txt").read_text(encoding="utf-8", errors="replace").splitlines():
            for key in ("CMAKE_CXX_FLAGS", "CMAKE_CXX_FLAGS_RELEASE"):
                if ln.startswith(key + ":"):
                    vals[key] = ln.split("=", 1)[1].strip()
    except OSError:
        pass
    return " ".join(v for v in (vals.get("CMAKE_CXX_FLAGS"), vals.get("CMAKE_CXX_FLAGS_RELEASE")) if v)


def config_record(name: str, bin_root: Path, commit: str, tree: Path = None, rel_root=EVIDENCE_ROOT,
                  dir_name=None):
    """(configuration entry, problems) from the binaries in bin_root/<name> (their own --version --json) and the
    tree's CMakeCache.txt; all paths relative to the main checkout."""
    preset, named_as, extra, clis = FREEZE_CONFIGS[name]
    tools = FREEZE_TOOLS.get(name, ())
    folder, tree = bin_root / name, tree or bin_root / "trees" / name
    rel = f"{rel_root}/{dir_name or commit}"
    docs, sums, problems = {}, {}, []
    for cli in clis:
        p = RX.exe(folder, cli)
        doc, detail = RX.version_json(p) if p.is_file() else (None, "missing")
        if doc is None:
            problems.append(f"{name}: {cli} --version --json {detail}")
            continue
        docs[cli], sums[cli] = doc, sha256(p.read_bytes())
    for tool in tools:
        p = RX.exe(folder, tool)
        if not p.is_file():
            problems.append(f"{name}: {tool} missing")
            continue
        sums[tool] = sha256(p.read_bytes())
    fields = ("sourceCommit", "buildType", "fpMode", "qt", "compiler", "engineVersion")
    seen = {tuple(d.get(k) for k in fields) for d in docs.values()}
    if len(seen) > 1:
        problems.append(f"{name}: the CLIs disagree on {', '.join(fields)}")
    first = next(iter(docs.values()), {})
    if docs and first.get("sourceCommit") != commit:
        problems.append(f"{name}: sourceCommit {first.get('sourceCommit')!r} != freeze commit {commit}")
    entry = {"preset": preset, "named_as": named_as,
             "configure_command": f"cmake -S src --preset {preset} -B trees/{name}",
             "build_command": f"cmake --build trees/{name} --config Release -j 8 --target {' '.join(clis + tools)}",
             "extra_flags": extra, "compile_flags": cache_flags(tree), "build_type": first.get("buildType"),
             "fp_mode": first.get("fpMode"), "qt": first.get("qt"), "compiler": first.get("compiler"),
             "engine_version": first.get("engineVersion"), "clis": list(clis), "tools": list(tools),
             # the tool's file name only: the record holds no absolute path (build check absolute_path_in_record)
             "make_program": tree_make_program(tree).replace("\\", "/").rsplit("/", 1)[-1],
             "bin_dir": f"{rel}/{name}",
             "build_tree": f"{rel}/trees/{name}", "binary_sha256": sums}
    return entry, problems


def freeze_record(root: Path, commit: str, pre: dict, configs: dict) -> dict:
    fm_raw = show(root, commit, FIXTURE_MANIFEST) or b""
    try:
        set_sha = json.loads(fm_raw.decode("utf-8")).get("set_sha256")
    except ValueError:
        set_sha = None
    hold = show(root, commit, HOLDOUT_HASH_FILE)
    prev = read_json(root / EVIDENCE_BUILD)
    rel = f"{EVIDENCE_ROOT}/{commit}"
    return {"schema": BUILD_SCHEMA, "feature": FREEZE_ID, "source_commit": commit,
            "recorded_utc": datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ"),
            "bin_root": rel, "source_worktree": f"{rel}/src",
            "fixture_set": {"path": FIXTURE_MANIFEST, "sha256": sha256(fm_raw), "set_sha256": set_sha},
            "fixture_set_sha256": set_sha,
            "holdout_hash_file": {"path": HOLDOUT_HASH_FILE, "sha256": sha256(hold) if hold is not None else None},
            "parser_inputs": pre["parser_inputs"], "checked": pre["checked"],
            "supersedes": prev.get("source_commit") if isinstance(prev, dict) else None,
            "binary_sha256_note": SHA_NOTE, "configurations": configs}


def freeze_step(base: Path, logs: Path, label: str, cmd, env=None) -> bool:
    """One configure or build step with its output in logs/<label>.log; below-normal priority for builds."""
    logs.mkdir(parents=True, exist_ok=True)
    with open(logs / f"{label}.log", "wb") as log:
        try:
            p = subprocess.run(cmd, cwd=str(base), stdout=log, stderr=subprocess.STDOUT, env=env, timeout=STEP_LIMIT)
            return p.returncode == 0
        except (OSError, subprocess.TimeoutExpired) as e:
            log.write(f"\nstep stopped: {type(e).__name__}\n".encode())
            return False


def deploy_qt(base: Path, logs: Path, name: str, tree: Path) -> bool:
    """Put the Qt runtime beside the Qt-linking CLIs of base/<name> with the local Qt's windeployqt (no download), so
    the bin folder runs without Qt on PATH; a tree whose CMakeCache.txt names no Qt6_DIR (core-release) needs none."""
    cache = tree / "CMakeCache.txt"
    qt_dir = next((ln.split("=", 1)[1].strip() for ln in cache.read_text(encoding="utf-8", errors="replace").splitlines()
                   if ln.startswith("Qt6_DIR:")), "") if cache.is_file() else ""
    exes = [p for p in sorted((base / name).glob("*.exe")) if b"Qt6Core.dll" in p.read_bytes()]
    if not qt_dir or not exes:
        return True
    tool = Path(qt_dir).parents[2] / "bin" / "windeployqt.exe"
    return freeze_step(base, logs, f"{name}-deploy", [str(tool), "--release", "--no-translations",
                                                      "--no-compiler-runtime", *map(str, exes)])


def worktree_kept(src: Path, *bins) -> list:
    """Why the worktree src must stay (MG-4730), or [] when no song would be lost with it. Asks the one check of every removal,
    cmake/worktree_cleanup.cmake -DCHECK_ONLY=ON, with the mg_repo_check in bins or beside mg_evidence. There is no backup
    folder here, so each song that isn't in Git keeps the worktree. A refusal isn't a failed step and isn't tried again."""
    script = Path(__file__).resolve().parents[2] / "cmake/worktree_cleanup.cmake"
    try:
        tool = RX.find_evidence([])[0]
    except RX.EvidenceRefused:
        tool = None
    checks = [RX.exe(Path(b), "mg_repo_check") for b in (*bins, *([Path(tool).parent] if tool else []))]
    check = next((c for c in checks if c.is_file()), None)
    lines = ["REFUSED check_failed (cmake/worktree_cleanup.cmake or mg_repo_check is missing)"]
    if script.is_file() and check:
        try:
            p = subprocess.run(["cmake", "-DCHECK_ONLY=ON", f"-DWORKTREE={src.as_posix()}", f"-DCHECK={check.as_posix()}",
                                "-P", str(script)], capture_output=True, timeout=1800)
            if p.returncode == 0:
                return []
            lines = [ln for ln in p.stderr.decode("utf-8", "replace").splitlines() if ln.strip()] or \
                [f"REFUSED check_failed (cmake: {p.returncode})"]
        except (OSError, subprocess.TimeoutExpired) as e:
            lines = [f"REFUSED check_failed (cmake: {type(e).__name__})"]
    print(f"worktree kept: {src}", *(f"  {ln}" for ln in lines), sep="\n", file=sys.stderr)
    return lines


def kept_field(built: dict) -> dict:
    """The worktree_kept field of a freeze_build result, for the result that is built from it."""
    return {"worktree_kept": built["worktree_kept"]} if built.get("worktree_kept") else {}


def freeze_build(main: Path, commit: str, base: Path, names) -> dict:
    """Configure, build and copy each configuration from a detached worktree at base/src; outcome build_failed names
    the configuration and step. The worktree goes afterwards, unless a song would be lost with it (worktree_kept)."""
    src, logs = base / "src", base / "logs"
    if not src.is_dir():
        # core.longpaths: the bin-root adds out/r6-evidence/<40-hex commit>/src/ before the deepest tracked paths
        p = git_run(main, "-c", "core.longpaths=true", "worktree", "add", "--detach", str(src), commit, timeout=1800)
        if p.returncode != 0:
            why = p.stderr.decode("utf-8", "replace").strip().splitlines()[-1:] or [""]
            return {"outcome": "build_failed", "problems": [f"worktree: git worktree add failed ({why[0]})"]}
    retried, kept = [], []
    try:
        for name in names:
            preset, _, extra, clis = FREEZE_CONFIGS[name]
            targets = clis + FREEZE_TOOLS.get(name, ())
            env = {k: v for k, v in os.environ.items() if k.upper() != "CXXFLAGS"}
            env["MSBUILDDISABLENODEREUSE"] = "1"   # no MSBuild node outlives the step and locks src/ or the trees
            if extra:
                k, v = extra.split("=", 1)
                env[k] = v
            tree = base / "trees" / name
            if tree.exists():
                shutil.rmtree(tree)   # always a fresh tree (CXXFLAGS act only at the first configure)
            if not freeze_step(base, logs, f"{name}-configure",
                               ["cmake", "-S", "src", "--preset", preset, "-B", f"trees/{name}"], env):
                return {"outcome": "build_failed", "problems": [f"{name}: configure (logs/{name}-configure.log)"]}
            bad = make_program_problem(tree_make_program(tree))
            if bad:  # MG-769 amendment 001 (FZ-02 safeguard 5): never a ninja from another toolchain on PATH
                return {"outcome": "build_failed", "problems": [f"{name}: {bad}"]}
            build = (f"start /belownormal /wait /b cmake --build trees/{name} --config Release -j 8 --target "
                     f"{' '.join(targets)} & call exit %^errorlevel%")
            if not freeze_step(base, logs, f"{name}-build", ["cmd", "/c", build], env):
                # one incremental retry: under load a child process can fail to start (0xc0000142, seen in the
                # 2026-12-06 rehearsal); a second failure ends the run
                retried.append(name)
                if not freeze_step(base, logs, f"{name}-build-retry", ["cmd", "/c", build], env):
                    return {"outcome": "build_failed", "retried": retried,
                            "problems": [f"{name}: build (logs/{name}-build.log, logs/{name}-build-retry.log)"]}
            out = tree / "Release"
            if not RX.exe(out, clis[0]).is_file():
                found = next((p.parent for p in sorted(tree.rglob(RX.exe(Path(), clis[0]).name))
                              if p.parent.name == "Release"), None)
                if found is None:
                    return {"outcome": "build_failed", "problems": [f"{name}: copy ({clis[0]} not found in the tree)"]}
                out = found
            if (base / name).exists():
                shutil.rmtree(base / name)
            shutil.copytree(out, base / name)
            if not deploy_qt(base, logs, name, tree):
                return {"outcome": "build_failed", "retried": retried,
                        "problems": [f"{name}: Qt runtime (logs/{name}-deploy.log)"]}
    finally:
        kept = worktree_kept(src, base / "release") if src.exists() else []
        for _ in range(0 if kept else 3):   # a just-ended build can hold files for a moment
            if git_run(main, "-c", "core.longpaths=true", "worktree", "remove", "--force", str(src),
                       timeout=1800).returncode == 0 or not src.exists():
                break
            time.sleep(20)
        git_run(main, "worktree", "prune")
    if src.exists() and not kept:
        return {"outcome": "build_failed", "retried": retried,
                "problems": [f"worktree: {src.name}/ could not be removed (git worktree remove --force)"]}
    return {"outcome": "built", "problems": [], "retried": retried, **({"worktree_kept": kept} if kept else {})}


REBUILD_KEYS = ("build_type", "fp_mode", "qt", "compiler", "engine_version")


def next_rebuild(folder: Path, commit: str) -> Path:
    n = 1
    while (folder / f"{commit}-rebuild-{n}").exists():
        n += 1
    return folder / f"{commit}-rebuild-{n}"


def rebuild_compare(main: Path, commit: str, want: dict, rel_root: str) -> dict:
    """Build release once more into <rel_root>/<commit>-rebuild-<n> and compare its version fields (never sha256)."""
    rb = next_rebuild(main / rel_root, commit)
    built = freeze_build(main, commit, rb, ["release"])
    if built["outcome"] != "built":
        return built
    entry, problems = config_record("release", rb, commit, rel_root=rel_root, dir_name=rb.name)
    differs = [f"release {k}: {entry.get(k)!r} != {want.get(k)!r}" for k in REBUILD_KEYS if entry.get(k) != want.get(k)]
    return {"outcome": "rebuild_differs" if differs or problems else "rebuild_matches", "problems": problems + differs,
            "rebuild_root": f"{rel_root}/{rb.name}", "compared": {k: entry.get(k) for k in REBUILD_KEYS},
            "binary_sha256_differs": sorted(c for c, s in entry["binary_sha256"].items()
                                            if (want.get("binary_sha256") or {}).get(c) != s),
            "binary_sha256": entry["binary_sha256"], **kept_field(built)}


def split_problems(cfgs: dict) -> list:
    """The /fp:fast, Qt and compiler splits of the three configurations (as build-check configurations judges them)."""
    out = [f"{n}: compile_flags {c['compile_flags']!r}, fp_mode {c['fp_mode']!r}" for n, c in sorted(cfgs.items())
           if (("/fp:fast" in c["compile_flags"] or c["fp_mode"] != "precise") if n != "fp-fast-probe" else
               ("/fp:fast" not in c["compile_flags"] or c["fp_mode"] != "fast"))]
    out += [f"{n}: qt {c['qt']!r}" for n, c in sorted(cfgs.items()) if c["qt"] is not (n != "core-release")]
    if len({c["compiler"] for c in cfgs.values()}) != 1:
        out.append("compilers differ: " + ", ".join(f"{n} {c['compiler']}" for n, c in sorted(cfgs.items())))
    return out


def rehearse(root: Path, commit: str, pre: dict, a) -> dict:
    """--rehearse (lead decision 2026-12-06, reversible): the real build path without the precondition refusal, only
    under out/r6-evidence-rehearsal/<commit>/ of the main checkout; never writes the evidence-build record."""
    doc = {"schema": "midigenesis.r6.evidence_build_rehearsal.v1", "commit": commit,
           "preconditions": {"outcome": pre["outcome"], "problems": pre["problems"]}, "record_written": False}
    main = main_checkout(root)
    base = main / REHEARSAL_ROOT / commit
    if a.rebuild:
        prev = read_json(base / "rehearsal.json")
        want = ((prev or {}).get("configurations") or {}).get("release")
        if not isinstance(want, dict):
            raise Fail(EXIT_USAGE, f"--rehearse --rebuild needs a rehearsal whose release configuration built, in {REHEARSAL_ROOT}/{commit}")
        res = rebuild_compare(main, commit, want, REHEARSAL_ROOT)
        return dict(doc, **res, against={k: want.get(k) for k in REBUILD_KEYS})
    times, configs, problems, retried, failed, kept = {}, {}, [], [], None, {}
    for name in FREEZE_CONFIGS:
        t0 = time.monotonic()
        built = freeze_build(main, commit, base, [name])
        times[name] = round(time.monotonic() - t0, 1)
        retried += built.get("retried") or []
        kept.update(kept_field(built))
        if built["outcome"] != "built":
            failed = built["problems"]
            break
        configs[name], bad = config_record(name, base, commit, rel_root=REHEARSAL_ROOT)
        problems += bad
    if failed is None and not problems:
        problems = split_problems(configs)
    # Written on failure too, with the configurations that did build, so --rebuild can still compare release.
    doc = dict(doc, outcome="build_failed" if failed or problems else "rehearsed", problems=(failed or []) + problems,
               seconds=times, retried=retried, configurations=configs, bin_root=f"{REHEARSAL_ROOT}/{commit}", **kept)
    base.mkdir(parents=True, exist_ok=True)
    (base / "rehearsal.json").write_bytes(dumps(doc).encode("utf-8"))
    return doc


def build_freeze(root: Path, a) -> dict:
    commit = resolve(root, a.commit)
    if commit is None:
        raise Fail(EXIT_USAGE, f"--commit {a.commit}: not a commit")
    pre = freeze_preconditions(root, commit)
    if a.rehearse:
        return rehearse(root, commit, pre, a)
    doc = {"schema": "midigenesis.r6.evidence_build_freeze.v1", "commit": commit, **pre}
    if pre["outcome"] != "preconditions_ok" or a.check_only:
        return doc
    main = main_checkout(root)
    base = main / EVIDENCE_ROOT / commit
    record = read_json(root / EVIDENCE_BUILD)
    if a.rebuild:
        if not isinstance(record, dict) or record.get("source_commit") != commit:
            raise Fail(EXIT_USAGE, "--rebuild needs a committed record for the same commit")
        return dict(doc, **rebuild_compare(main, commit, record["configurations"]["release"], EVIDENCE_ROOT))
    if (base / "record.json").is_file():
        return dict(doc, outcome="already_frozen", problems=[f"{EVIDENCE_ROOT}/{commit} already holds a freeze"])
    built = freeze_build(main, commit, base, list(FREEZE_CONFIGS))
    if built["outcome"] != "built":
        return dict(doc, **built)
    configs, problems = {}, []
    for name in FREEZE_CONFIGS:
        configs[name], bad = config_record(name, base, commit)
        problems += bad
    if problems:
        return dict(doc, outcome="build_inconsistent", problems=problems, **kept_field(built))
    rec = freeze_record(root, commit, pre, configs)
    rec["runtime"] = runtime_record(read_texts(sorted((base / "logs").glob("*.log"))), base / "trees" / "release")
    text = dumps(rec)
    (root / EVIDENCE_BUILD).write_bytes(text.encode("utf-8"))
    (base / "record.json").write_bytes(text.encode("utf-8"))
    return dict(doc, outcome="frozen", record=EVIDENCE_BUILD, bin_root=rec["bin_root"], **kept_field(built))
# END kept evidence.py


if __name__ == "__main__":
    sys.exit(main())
