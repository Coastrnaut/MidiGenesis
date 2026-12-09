"""Preregistered experiment runner: `python -I scripts/experiments/run_experiment.py Exx [options]`.

Since MG-963 (Round 7) a thin wrapper over `mg_evidence run` (MG-951/952), which does the checks, the run files
(manifest.json, attempts.jsonl, deviations.md with its MG-706 deviation report, result.json, result.md), the song
copies and the result check; stdout, stderr and the exit code pass through unchanged. The forms are unchanged:

  run_experiment.py Exx [--bin-root DIR|--dev-bin DIR] [--dry-run] [--mock] [--use-fallback] [--seeds L] [--out DIR]
                    [--evidence-dir DIR] [--root DIR] [--clock T]          -> mg_evidence run --entry Exx ...
  run_experiment.py --entry docs/lab/experiments/<name>/prereg.md [--bin DIR] -> mg_evidence run --entry <prereg> ...
  run_experiment.py deviations <run_dir> [--write]                             -> mg_evidence deviations ...
  run_experiment.py deviation-summary <run_dir>... [--out FILE]                -> mg_evidence deviation-summary ...
  run_experiment.py analysis-step --state RUN_OUT/.mg-run/state.json           (kept here: started by mg_evidence run)

The checks stop a run as `not_run: <code>` (exit 7): freeze_mismatch, analysis_missing, rules_not_frozen, wrong_build,
fixture_mismatch, dirty_tree, method_not_validated; an invalid result exits 5. The runner records raw p only; Holm
runs once, in the evidence pack (R6-090). The entry's analysis (scripts/experiments/eNN/analysis.py) stays Python and
runs in the analysis step with a ForwardingContext whose methods hand each call to `mg_evidence run step`.
mg_evidence is found by --evidence-bin DIR, MG_EVIDENCE, the --dev-bin / --bin-root / --bin folder, then the build
trees; absent: exit 3. Contracts: specs/666-mg-666-preregistered-experiment-runner/contracts/runner-cli.md and
specs/963-mg-963-slim-run-experiment-and-studio/contracts/slim-wrappers.md.
"""
import sys

sys.dont_write_bytecode = True  # MG-769 amendment 001: no __pycache__ in a run-of-record worktree (FZ-02 safeguard 2)

import argparse
import builtins
import csv
import hashlib
import importlib.util
import json
import math
import os
import re
import shutil
import subprocess
import traceback
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))  # freeze, and stats for the analyses

import freeze  # noqa: E402
from freeze import CONFIGURATIONS, EXPERIMENTS, RULES, RUNNER_VERSION  # noqa: E402

EXIT_OK, EXIT_USAGE, EXIT_IO, EXIT_VALIDATION, EXIT_REFUSED = 0, 2, 3, 5, 7  # the R6-061 exit codes
OUTCOMES = ("support", "null", "contrary", "not_estimable", "not_run")
STUDIO_PROGRAMS = ("midigenesis_ws", "midigenesis_studio_core")   # the programs an analysis may call
STUDIO_CLIS = ("midigenesis", "midigenesis_ws", "midigenesis_ws_mcp", "midigenesis_studio_core")
VERSION_FIELDS = (("sourceCommit", "source_commit"), ("buildType", "build_type"), ("fpMode", "fp_mode"),
                  ("qt", "qt"), ("compiler", "compiler"))  # (--version --json key, evidence-build record key)
RUN_FILES = ("manifest.json", "attempts.jsonl", "deviations.md", "result.json", "result.md")
VALIDATED_METHODS = "scripts/experiments/validated_methods.json"
EVIDENCE_BUILD = "docs/lab/engineering/rounds/round6/evidence-build.json"
FIXTURE_MANIFEST = "tests/fixtures/r6/manifest.json"
RESULTS = "docs/lab/engineering/rounds/round6/results"
DRY_RESULTS = "out/r6-dry"
SONGS = "out/experiments"  # gitignored; out/experiments/E-NN/<run-utc>/songs/<arm>/<unit>_s<seed>.mid
SONG_EXTS = (".mid", ".midi")
KEPT_EXTS = SONG_EXTS + (".mgl", ".mgproj")
SONG_INDEX = ("file", "kind", "experiment", "arm", "unit", "seed", "model", "sha256", "command")
RECORDED_INDEX = "recorded/index.jsonl"  # row O10 (MG-909): one line per studio call, beside its recorded file


# ---------------------------------------------------------------------------------------------------------- helpers
def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def sha256_lf(path: Path) -> str:
    return sha256(path.read_bytes().replace(b"\r\n", b"\n"))


def sha256_path(path: Path) -> str:
    """sha256 of a file, or of `<sha256>  <name>` lines of the files of a folder (a project directory)."""
    if path.is_dir():
        return sha256("\n".join(f"{sha256(f.read_bytes())}  {f.relative_to(path).as_posix()}"
                                for f in sorted(path.rglob("*")) if f.is_file()).encode("utf-8"))
    return sha256(path.read_bytes())


def copy_any(src: Path, dest: Path):
    if src.is_dir():
        shutil.copytree(src, dest)
    else:
        shutil.copyfile(src, dest)


def read_json(path: Path):
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except (OSError, ValueError):
        return None


def write_json(path: Path, doc):
    path.write_bytes((json.dumps(doc, indent=2, sort_keys=True, allow_nan=False) + "\n").encode("utf-8"))


def git(root: Path, *args):
    try:
        p = subprocess.run(["git", "-C", str(root), *args], capture_output=True, text=True, timeout=60)
    except (OSError, subprocess.TimeoutExpired):
        return None
    return p.stdout if p.returncode == 0 else None


def scripts_sha256(root: Path):
    """sha256 over `<sha256>  <path>` lines of every file under scripts/experiments (sorted, CRLF normalised,
    __pycache__ skipped)."""
    base = root / "scripts" / "experiments"
    if not base.is_dir():
        return None
    lines = [f"{sha256_lf(f)}  {f.relative_to(root).as_posix()}" for f in sorted(base.rglob("*"))
             if f.is_file() and "__pycache__" not in f.parts and not f.name.endswith(".pyc")]
    return sha256("\n".join(lines).encode("utf-8"))


def exe(folder: Path, name: str) -> Path:
    return folder / (name + ".exe" if os.name == "nt" else name)


def qt_path_env(folder: Path):
    """Environment with the Qt bin folder on PATH when the build tree's CMakeCache.txt names Qt6_DIR (slot builds;
    the evidence tree has the Qt runtime beside the binaries)."""
    env = dict(os.environ)
    for cache in (folder.parent / "CMakeCache.txt", folder / "CMakeCache.txt"):
        if cache.is_file():
            for line in cache.read_text(encoding="utf-8", errors="replace").splitlines():
                if line.startswith("Qt6_DIR:"):
                    qt_bin = Path(line.split("=", 1)[1].strip()).parents[2] / "bin"
                    env["PATH"] = env.get("PATH", "") + os.pathsep + str(qt_bin)
                    return env
    return env


def version_json(path: Path, env=None):
    """(parsed `--version --json` of a CLI or None, detail)."""
    try:
        proc = subprocess.run([str(path), "--version", "--json"], capture_output=True, text=True, timeout=60, env=env)
    except (OSError, subprocess.TimeoutExpired) as e:
        return None, f"could not run: {type(e).__name__}"
    if proc.returncode != 0:
        return None, f"exit {proc.returncode}"
    try:
        doc = json.loads(proc.stdout.strip().splitlines()[-1])
    except (ValueError, IndexError):
        return None, "output is not JSON"
    return (doc, "ok") if isinstance(doc, dict) else (None, "output is not a JSON object")


def cli_record(path: Path, doc):
    return {"version_json": doc, "binary_sha256_informational": sha256(path.read_bytes())}


def check_evidence_build(record, bin_root: Path, configurations):
    """(ok, reason, provenance): every CLI the record lists for a used configuration must report the recorded source
    commit, build type, /fp mode, Qt flag and compiler (never compared on binary sha256)."""
    if not isinstance(record, dict) or not isinstance(record.get("configurations"), dict):
        return False, "wrong_build: evidence-build record missing or without configurations", {}
    prov = {}
    for cfg in configurations:
        rec = record["configurations"].get(cfg)
        if not isinstance(rec, dict):
            return False, f"wrong_build: configuration {cfg} not in the evidence-build record", prov
        folder = bin_root / cfg
        if not folder.is_dir():
            return False, f"wrong_build: configuration folder {cfg} missing under --bin-root", prov
        if not rec.get("clis"):
            return False, f"wrong_build: configuration {cfg} lists no CLI", prov
        entry = {k: rec.get(k) for k in ("preset", "build_type", "fp_mode", "qt", "compiler", "engine_version")}
        entry["clis"] = {}
        want = dict(rec, source_commit=record.get("source_commit"))
        for name in rec["clis"]:
            p = exe(folder, name)
            if not p.is_file():
                return False, f"wrong_build: {name} missing in {cfg}", prov
            doc, detail = version_json(p)
            if doc is None:
                return False, f"wrong_build: {name} {cfg} --version --json {detail}", prov
            for got_key, rec_key in VERSION_FIELDS:
                if doc.get(got_key) != want.get(rec_key):
                    return (False, f"wrong_build: {name} {cfg} {rec_key} {doc.get(got_key)!r} != "
                                   f"{want.get(rec_key)!r}", prov)
            entry["clis"][name] = cli_record(p, doc)
        prov[cfg] = entry
    return True, "ok", prov


# --------------------------------------------------------------------------------------------- endpoint poller (E15)
POLL_INTERVAL_MS = 100  # frozen in E15
POLL_METHOD = ("iphlpapi GetExtendedTcpTable/GetExtendedUdpTable (owner pid): the tables Get-NetTCPConnection and "
               "Get-NetUDPEndpoint -OwningProcess report, read directly because the cmdlets take longer than the interval")
TCP_STATES = ("", "closed", "listen", "syn_sent", "syn_received", "established", "fin_wait1", "fin_wait2", "close_wait",
              "closing", "last_ack", "time_wait", "delete_tcb")
if os.name != "nt":  # MAC-TEST-009: macOS and Linux read the endpoints with lsof (development runs only)
    POLL_METHOD = "lsof -nP -iTCP -iUDP -a -p <pid>, every interval: the TCP and UDP endpoints of the process"


def endpoint_rows(pid=None):
    """[(pid, endpoint)] for every TCP and UDP endpoint of the machine, IPv4 and IPv6 (no administrator rights).
    Raises OSError when a table cannot be read. macOS and Linux: lsof, only the endpoints of `pid` when given."""
    if os.name != "nt":
        try:
            r = subprocess.run(LSOF + ["-iTCP", "-iUDP"] + (["-a", "-p", str(pid)] if pid else []),
                               capture_output=True, text=True, timeout=BOUND_TIMEOUT_S)
        except subprocess.TimeoutExpired as e:
            raise OSError(f"lsof: {e}")
        return lsof_rows(r)
    import ctypes
    import socket
    import struct
    api = ctypes.WinDLL("iphlpapi")
    out = []
    # (proto, function, table class, family, row size): TCP_TABLE_OWNER_PID_ALL = 5, UDP_TABLE_OWNER_PID = 1
    for proto, fn, cls, fam, size in (("tcp", api.GetExtendedTcpTable, 5, socket.AF_INET, 24),
                                      ("tcp", api.GetExtendedTcpTable, 5, socket.AF_INET6, 56),
                                      ("udp", api.GetExtendedUdpTable, 1, socket.AF_INET, 12),
                                      ("udp", api.GetExtendedUdpTable, 1, socket.AF_INET6, 28)):
        need = ctypes.c_ulong(0)
        fn(None, ctypes.byref(need), False, fam, cls, 0)
        for _ in range(5):  # the table can grow between the two calls
            buf = ctypes.create_string_buffer(need.value + 4096)
            need = ctypes.c_ulong(len(buf))
            err = fn(buf, ctypes.byref(need), False, fam, cls, 0)
            if err == 0:
                break
            if err != 122:  # ERROR_INSUFFICIENT_BUFFER
                raise OSError(f"{proto} table: error {err}")
        else:
            raise OSError(f"{proto} table: kept growing")
        raw, v6 = buf.raw, fam == socket.AF_INET6
        for i in range(struct.unpack_from("<I", raw, 0)[0]):
            o = 4 + i * size

            def addr(at):
                return socket.inet_ntop(fam, raw[at:at + (16 if v6 else 4)])

            def port(at):
                return struct.unpack_from(">H", raw, at)[0]
            if proto == "tcp" and not v6:
                state, pid = struct.unpack_from("<I", raw, o)[0], struct.unpack_from("<I", raw, o + 20)[0]
                ep = {"local": f"{addr(o + 4)}:{port(o + 8)}", "remote": f"{addr(o + 12)}:{port(o + 16)}"}
            elif proto == "tcp":
                state, pid = struct.unpack_from("<I", raw, o + 48)[0], struct.unpack_from("<I", raw, o + 52)[0]
                ep = {"local": f"[{addr(o)}]:{port(o + 20)}", "remote": f"[{addr(o + 24)}]:{port(o + 44)}"}
            else:
                state, pid = None, struct.unpack_from("<I", raw, o + (8 if not v6 else 24))[0]
                ep = {"local": f"{addr(o)}:{port(o + 4)}" if not v6 else f"[{addr(o)}]:{port(o + 20)}"}
            ep = dict(ep, proto=proto, family=6 if v6 else 4)
            if state is not None:
                ep["state"] = TCP_STATES[state] if state < len(TCP_STATES) else str(state)
            out.append((pid, ep))
    return out


BOUND_TIMEOUT_S = 120  # per PowerShell start; a full parallel test run delayed starts past 30 s
BOUND_INTERVAL_MS = 1000  # research review of MG-779 (lead option i): the slower Bound sweep
BOUND_METHOD = ("Get-NetTCPConnection -State Bound -OwningProcess <pid>, once a second while the process runs and once "
                "at its end: bound-only TCP sockets, which the owner-pid tables above do not list")
BOUND_PS = ("@(Get-NetTCPConnection -State Bound -OwningProcess {pid} -ErrorAction SilentlyContinue | "
            "ForEach-Object {{ \"$($_.LocalAddress)|$($_.LocalPort)\" }}) -join \"`n\"")
# MAC-TEST-009: field output (pid, file, type, protocol, name, TCP state). The file field `f` is named because Linux
# lsof (4.95) prints it only when asked, and every endpoint row starts at an `f` line (fix round F2).
LSOF = ["lsof", "-nP", "-FpftPnT"]
LINUX = sys.platform.startswith("linux")
if os.name != "nt":
    BOUND_METHOD = ("lsof -nP -a -iTCP -p <pid>, once a second while the process runs and once at its end: TCP sockets "
                    "with no peer and no state (bound-only)")
if LINUX:  # fix round F2: Linux keeps a bound-only TCP socket out of the Internet tables lsof -i reads
    BOUND_METHOD = ("lsof -nP -a -p <pid>, once a second while the process runs and once at its end: TCP sockets with "
                    "no peer and no state, and TCP sockets lsof lists only as `sock` (bound-only on Linux; their "
                    "address is not readable without privileges, so they are reported with an empty local address)")


def bound_command(pid):
    """The Bound sweep for `pid`: the cmdlet on Windows, lsof on macOS and Linux (the pid is the last argument)."""
    if os.name == "nt":
        return ["powershell.exe", "-NoProfile", "-NonInteractive", "-Command", BOUND_PS.format(pid=pid)]
    if LINUX:  # every file of the process: a bound-only TCP socket is a `sock` file there, outside -iTCP
        return LSOF + ["-a", "-p", str(pid)]
    return LSOF + ["-a", "-iTCP", "-p", str(pid)]


def lsof_unnamed_tcp(r):
    """Linux: one bound endpoint with an empty local address for each TCP socket lsof lists only as a `sock` file
    (name `protocol: TCP` or `TCPv6`), which is how a bound-only socket appears there (fix round F2)."""
    files = []
    for line in r.stdout.splitlines():
        if line[:1] == "f":
            files.append({})
        elif files and line[:1] in ("t", "n"):
            files[-1][line[:1]] = line[1:]
    return [{"local": "", "remote": "", "proto": "tcp", "family": 0, "state": "bound"}
            for f in files if f.get("t") == "sock" and f.get("n") in ("protocol: TCP", "protocol: TCPv6")]


def lsof_rows(r):
    """[(pid, endpoint)] in endpoint_rows() form from a finished lsof -F run. lsof exits 1 without a message when it
    finds nothing; any other failure raises OSError."""
    if r.returncode not in (0, 1) or (r.returncode == 1 and r.stderr.strip()):
        raise OSError(f"lsof: exit {r.returncode}: {r.stderr.strip()[:200]}")
    files, pid = [], None
    for line in r.stdout.splitlines():
        tag, val = line[:1], line[1:]
        if tag == "p":
            pid = int(val)
        elif tag == "f":
            files.append({"pid": pid})
        elif files and tag in ("t", "P", "n"):
            files[-1][tag] = val
        elif files and tag == "T" and val.startswith("ST="):
            files[-1]["state"] = val[3:].lower()
    out = []
    for f in files:
        if f.get("P") not in ("TCP", "UDP") or "n" not in f:
            continue
        local, _, remote = f["n"].partition("->")
        ep = {"local": local, "remote": remote} if f["P"] == "TCP" else {"local": local}
        ep = dict(ep, proto=f["P"].lower(), family=6 if f.get("t") == "IPv6" else 4)
        if f["P"] == "TCP":
            ep["state"] = f.get("state", "")
        out.append((f["pid"], ep))
    return out


POLLER_START_TRIES, POLLER_RETRY_WAIT_S = 3, 2  # chore C16: machine-wide 0xC0000142 start-failure bursts


def bound_rows(pid, tries=2, wait_s=0, retries=None):
    """[endpoint] for every bound-only TCP socket of `pid` (Get-NetTCPConnection -State Bound; no administrator
    rights). A PowerShell that gave no measurement (it did not start, timed out or exited non-zero, such as
    0xC0000142) is started again, up to `tries` times with `wait_s` between; each retry is appended to `retries`. A
    completed sweep is never retried. Raises OSError when every try fails. The default (2 tries, no wait) is the
    in-run sweep of MG-779; chore C16 uses 3 tries 2 s apart for the start check before the measured process.
    macOS and Linux: lsof instead of the cmdlet (bound_command), exit 1 without a message meaning no socket."""
    import time
    for attempt in range(1, tries + 1):
        try:
            r = subprocess.run(bound_command(pid), capture_output=True, text=True, timeout=BOUND_TIMEOUT_S)
            empty = os.name != "nt" and r.returncode == 1 and not r.stderr.strip()
            failure = None if r.returncode == 0 or empty else f"exit {r.returncode}: {r.stderr.strip()[:200]}"
        except (OSError, subprocess.TimeoutExpired) as e:
            failure = str(e)
        if failure is None:
            break
        if attempt == tries:
            raise OSError(f"bound sweep: {failure}")
        if retries is not None:
            retries.append(f"try {attempt}: {failure}")
        time.sleep(wait_s)
    if os.name != "nt":
        rows = [dict(ep, remote="", state="bound") for _, ep in lsof_rows(r)
                if ep["proto"] == "tcp" and not ep["remote"] and ep["state"] in ("", "closed", "bound")]
        return rows + (lsof_unnamed_tcp(r) if LINUX else [])
    out = []
    for line in r.stdout.splitlines():
        addr, _, port = line.strip().rpartition("|")
        if addr:
            local = f"[{addr}]:{port}" if ":" in addr else f"{addr}:{port}"
            out.append({"local": local, "remote": "", "proto": "tcp", "family": 6 if ":" in addr else 4,
                        "state": "bound"})
    return out


def poll_process(cmd, data, timeout, env, on_start=None):
    """Run `cmd` and sample the endpoint tables for its process id at start and every POLL_INTERVAL_MS until it ends
    (out of process). Returns (exit code or None on timeout, stdout bytes, poll block with every endpoint seen).
    Connections shorter than the interval can be missed; a process that ends before the first sample is unsampled."""
    import threading
    import time
    # Chore C16: the poller must start before the measured process does, so a retry never shortens the observation
    # window. The Bound cmdlet runs once on this runner's own process (3 tries, 2 s apart); if it never starts, the
    # unit is poller_unavailable as before (the process still runs, unobserved by the Bound sweep).
    retries, error = [], []
    try:
        bound_rows(os.getpid(), POLLER_START_TRIES, POLLER_RETRY_WAIT_S, retries)
    except OSError as e:
        error.append(f"poller start: {e}")
    ready_at = time.monotonic()
    proc = subprocess.Popen(cmd, stdin=subprocess.PIPE if data is not None else None, stdout=subprocess.PIPE,
                            stderr=subprocess.PIPE, env=env)
    launched_at = time.monotonic()
    seen, stamps, stop = {}, [], threading.Event()

    def loop():
        while True:
            alive, t = proc.poll() is None, time.monotonic()
            if not alive:
                return
            try:
                rows = endpoint_rows(proc.pid)  # the pid narrows only the lsof query (macOS, Linux)
            except OSError as e:
                error.append(str(e))
                return
            stamps.append(t)
            for pid, ep in rows:
                if pid == proc.pid:
                    seen[json.dumps(ep, sort_keys=True)] = ep
            if stop.wait(POLL_INTERVAL_MS / 1000):
                return
    sweeps = []

    def sweep():  # the Bound sweep, once a second while the process runs (and once at its end, below)
        try:
            for ep in bound_rows(proc.pid):
                seen[json.dumps(ep, sort_keys=True)] = ep
            sweeps.append(1)
        except OSError as e:
            error.append(str(e))

    def bound_loop():
        while proc.poll() is None and not error:
            sweep()
            if stop.wait(BOUND_INTERVAL_MS / 1000):
                return
    thread = threading.Thread(target=loop, daemon=True)
    thread.start()
    bound = threading.Thread(target=bound_loop, daemon=True)
    bound.start()
    if on_start:
        on_start(proc.pid)
    try:
        stdout, _ = proc.communicate(data, timeout=timeout)
        code = proc.returncode
    except subprocess.TimeoutExpired:
        proc.kill()
        proc.communicate()
        code, stdout = None, b""
    stop.set()
    thread.join()
    bound.join()
    if not error:
        sweep()  # unit end
    gaps = [round((b - a) * 1000) for a, b in zip(stamps, stamps[1:])]
    poll = {"method": POLL_METHOD, "interval_ms": POLL_INTERVAL_MS, "samples": len(stamps),
            "achieved_interval_ms": max(gaps) if gaps else None, "bound_method": BOUND_METHOD,
            "bound_interval_ms": BOUND_INTERVAL_MS, "bound_sweeps": len(sweeps),
            "endpoints": [seen[k] for k in sorted(seen)]}
    if error:
        poll["error"] = error[0]
    # chore C16: how the poller started; the caller moves it to the attempt log, it is not part of the measurement
    poll["poller_start"] = {"attempts": len(retries) + 1,
                            "retries": retries, "ready_at": ready_at, "launched_at": launched_at}
    return code, stdout, poll


# ---------------------------------------------------------------------------------------------------------- context
class Context:
    """What an analysis gets: the entry, mode, seeds, the studio CLI caller and the attempt log."""

    def __init__(self, root, entry, mode, mock, seeds, out_dir, bin_dirs, fixture_manifest, songs_dir):
        self.root, self.entry, self.mode, self.mock, self.seeds = root, entry, mode, mock, list(seeds)
        self.out_dir, self.bin_dirs, self.fixture_manifest = out_dir, bin_dirs, fixture_manifest
        self.songs_dir, self.songs_kept, self.song_count = songs_dir, set(), 0
        self.fallback_active, self.methods_refused = False, []
        self.attempts = out_dir / "attempts.jsonl"
        self.attempts.write_bytes(b"")
        self.seq = self.calls = self.exclusions = 0
        self.notes = []
        self.last_poll = None  # the poll block of the last studio(..., poll=True) call (E15)
        self.run_id = Path(songs_dir).parent.name  # MG-909: the run's songs folder name, never reused
        self.cluster_bootstraps = []  # MG-721 counts an entry analysis of mg_evidence reports (ctx.evidence)

    def _append(self, rec):
        self.seq += 1
        with self.attempts.open("ab") as f:
            f.write((json.dumps(dict(rec, seq=self.seq), sort_keys=True) + "\n").encode("utf-8"))

    def check(self, step, status, detail=""):
        self._append({"kind": "check", "step": step, "status": status, "detail": detail})

    def exclude(self, unit, reason):
        self.exclusions += 1
        self._append({"kind": "exclusion", "unit": unit, "reason": reason})

    def log(self, note):
        self.notes.append(note)

    def rel(self, value: str) -> str:
        """A path inside the root, relative to it; one elsewhere under the home folder as ~/<rest> (no home-directory
        path in the outputs, chore C46a-2)."""
        try:
            p = Path(value)
            if p.is_absolute():
                p = p.resolve()
                if p.is_relative_to(self.root):
                    return p.relative_to(self.root).as_posix()
                home = Path.home().resolve()
                if p.is_relative_to(home):
                    return "~/" + p.relative_to(home).as_posix()
        except (ValueError, OSError, RuntimeError):
            pass
        return value

    def short(self, value: str) -> str:
        """rel(), and only the file name for an absolute path outside the root (temp folders hold the user name)."""
        v = self.rel(value)
        return Path(v).name if Path(v).is_absolute() or v.startswith("~/") else v

    # ------------------------------------------------------------------------------------------------------ songs
    def song_path(self, arm, unit, seed, ext=".mid") -> Path:
        """Where an analysis writes a song it wants kept: songs/<arm>/<unit>_s<seed><ext> (the folder exists)."""
        clean = [re.sub(r"[^A-Za-z0-9._-]+", "-", str(x)) for x in (arm, unit, seed)]
        p = self.songs_dir / clean[0] / f"{clean[1]}_s{clean[2]}{ext}"
        p.parent.mkdir(parents=True, exist_ok=True)
        return p

    def keep_song(self, path, arm, unit, seed, model="", command="", sources=()):
        """Copy a song (.mid, or a .mgl/.mgproj) into songs/ unless it is there already, put its sources beside it
        with the same name, and list every kept file in songs/index.csv. Never overwrites: a taken name gets _2, _3."""
        path = Path(path).resolve()
        if path in self.songs_kept or not path.exists():
            return None
        dest = self.song_path(arm, unit, seed, path.suffix.lower())
        if dest.resolve() != path:
            base, n = dest, 2
            while dest.exists():
                dest, n = base.with_name(f"{base.stem}_{n}{base.suffix}"), n + 1
            copy_any(path, dest)
        kept = [(dest, "midi" if dest.suffix in SONG_EXTS else "source")]
        for src in sources:
            src = Path(src)
            if src.exists() and src.resolve() != path:
                to = dest.with_name(dest.stem + (".project" if src.is_dir() else ".plan.json" if src.suffix == ".json"
                                                 else src.suffix))
                if not to.exists():
                    copy_any(src, to)
                    kept.append((to, "source"))
        index = self.songs_dir / "index.csv"
        new = not index.exists()
        with index.open("a", newline="", encoding="utf-8") as f:
            w = csv.writer(f)
            if new:
                w.writerow(SONG_INDEX)
            for p, kind in kept:
                self.songs_kept.add(p.resolve())
                self.song_count += kind == "midi"
                w.writerow([p.relative_to(self.songs_dir).as_posix(), kind, self.entry.id, arm, unit, seed, model or "",
                            sha256_path(p), command])
        return dest

    def _keep_outputs(self, config, program, args, request):
        """Keep the song a studio call wrote with --out, with its --input/--project source."""
        opts = {str(args[i]): str(args[i + 1]) for i in range(len(args) - 1) if str(args[i]).startswith("--")}
        out = opts.get("--out")
        if not out or Path(out).suffix.lower() not in KEPT_EXTS:
            return
        sources = [opts[k] for k in ("--input", "--project") if k in opts and
                   (Path(opts[k]).is_dir() or Path(opts[k]).suffix.lower() in (".mgl", ".mgproj", ".json"))]
        req = request if isinstance(request, dict) else {}
        model = req.get("model") or req.get("provider") or ""
        command = " ".join([program, "studio"] + [self.short(str(a)) for a in args])
        self.keep_song(out, config, Path(out).stem, opts.get("--seed", "na"), model, command, sources)

    def songs_record(self):
        """The manifest's songs block: folder relative to the root and the index sha256 (never the MIDI bytes)."""
        index = self.songs_dir / "index.csv"
        if not index.is_file():
            return {"folder": None, "index_sha256": None, "count": 0}
        return {"folder": self.rel(str(self.songs_dir)), "index_sha256": sha256(index.read_bytes()),
                "count": self.song_count}

    def studio(self, config, program, args, request=None, timeout=300, poll=False, env=None, cwd=None, label=None,
               keep=True):
        """Run `<program> studio <args> --json` from the configuration's folder; returns (exit code, envelope).
        poll=True samples the process's TCP/UDP endpoints while it runs (poll_process); the attempt record then holds
        `endpoints` and `poll`, and ctx.last_poll the whole poll block. env (extra variables over the Qt path
        environment) and cwd (working directory) perturb one call (E01 RT-C20-1); the attempt line records only the
        perturbation `label` and the variable names, never values or paths. keep=False leaves a written --out file
        out of songs/ (the step list keeps it itself, as the old script did: E59 controls)."""
        if program not in STUDIO_PROGRAMS:
            raise ValueError(f"program {program!r} is not a studio CLI program")
        folder = self.bin_dirs.get(config)
        if folder is None:
            raise RuntimeError(f"no binaries for configuration {config}")
        cmd = [str(exe(folder, program)), "studio", *[str(a) for a in args]]
        if "--json" not in cmd:
            cmd.append("--json")
        data = None
        if request is not None:
            if "--request" not in cmd:
                cmd += ["--request", "-"]
            data = json.dumps(request, sort_keys=True).encode("utf-8")
        self.calls += 1
        polled = None
        run_env = qt_path_env(folder)
        if env:
            run_env = dict(run_env, **{str(k): str(v) for k, v in env.items()})
        if poll:
            code, stdout, polled = poll_process(cmd, data, timeout, run_env)
            start = polled.pop("poller_start")
            if start["retries"]:  # chore C16: noted in deviations.md, never in the result
                self.log(f"poller start retried in studio call {self.calls} ({program} "
                         f"{' '.join(self.short(str(a)) for a in args[:2])}): " + "; ".join(start["retries"]))
            self.last_poll = polled
        else:
            try:
                proc = subprocess.run(cmd, input=data, capture_output=True, timeout=timeout, env=run_env,
                                      cwd=str(cwd) if cwd else None)
                code, stdout = proc.returncode, proc.stdout
            except subprocess.TimeoutExpired:
                code, stdout = None, b""
        try:
            envelope = json.loads(stdout.decode("utf-8")) if stdout.strip() else None
        except (ValueError, UnicodeDecodeError):
            envelope = None
        rec = {"kind": "call", "program": program, "config": config, "args": [self.short(str(a)) for a in args],
               "exit": code if code is not None else "timeout", "ok": (envelope or {}).get("ok"),
               "error_code": ((envelope or {}).get("error") or {}).get("code"),
               "envelope_sha256": sha256(stdout) if stdout else None}
        if env or cwd or label:
            rec["perturbation"] = {"label": label, "env": sorted(str(k) for k in (env or {})), "cwd": bool(cwd)}
        if polled is not None:
            rec["endpoints"] = polled["endpoints"]
            rec["poll"] = {k: v for k, v in polled.items() if k not in ("endpoints", "method", "bound_method")}
            rec["poller_start_attempts"] = start["attempts"]  # chore C16: per unit, in the attempt log only
        self._append(rec)
        self._record(program, config, args, code, stdout)
        if keep:
            self._keep_outputs(config, program, args, request)
        return code, envelope

    def test_overrides(self):
        """Round 7 M1 (MG-930 D5): the planted test overrides of an entry analysis, scripts/experiments/<eNN>/
        test-overrides.json, or None. Never present in the repository; `entry analyze` refuses it in registered mode."""
        p = self.root / "scripts" / "experiments" / f"e{self.entry.number}" / "test-overrides.json"
        return p if p.is_file() else None

    def entry_constants(self, entry):
        """Round 7 M1 (B1): the registered constants of an entry analysis, name -> value (`mg_evidence entry describe`)."""
        code, env = self.evidence(["entry", "describe", "--entry", entry])
        if code != 0:
            raise RuntimeError(f"mg_evidence entry describe --entry {entry}: exit {code}")
        return {name: c["value"] for name, c in env["result"]["constants"].items()}

    def entry_step(self, entry, step, steps):
        """Round 7 M1 (shared step mode): write steps.json as entry_analyze does and return the answer of `mg_evidence
        entry step --step STEP` (a question the step list's call plan depends on); a failure raises (run not_run)."""
        self._steps_file(entry, steps)
        code, env = self.evidence(["entry", "step", "--entry", entry, "--step", step, "--run", str(self.out_dir),
                                   "--mode", self.mode])
        if code != 0:
            raise RuntimeError(f"mg_evidence entry step --entry {entry} --step {step}: exit {code} {env}")
        return env["result"]["result"]

    def _steps_file(self, entry, steps):
        doc = dict(steps, schema="mg.entry.steps/1", run_id=self.run_id, entry=entry,
                   context={"seeds": self.seeds, "fallback_active": self.fallback_active,
                            "dry_run": self.mode != "registered"})
        (self.out_dir / "steps.json").write_text(json.dumps(doc, indent=1, sort_keys=True), encoding="utf-8")

    def entry_analyze(self, entry, steps):
        """Round 7 M1 (D2): write steps.json (mg.entry.steps/1: run id, entry, context and the step list's `steps`) and
        return the result of `mg_evidence entry analyze`; a failure raises, so the run ends not_run."""
        self._steps_file(entry, steps)
        code, env = self.evidence(["entry", "analyze", "--entry", entry, "--run", str(self.out_dir), "--mode", self.mode])
        if code != 0:
            raise RuntimeError(f"mg_evidence entry analyze --entry {entry}: exit {code} {env}")
        return env["result"]["result"]

    def evidence(self, args, timeout=900):
        """Run `mg_evidence <args> --json` from the release configuration's folder (an entry analysis: describe or
        analyze, MG-930 D1); returns (exit code, envelope). Not a studio call, so never recorded (row O10 lists studio
        calls only). An `entry` command gets the planted test overrides. The attempt line names the program, the
        short arguments, the exit and the envelope sha256; the analysis's exclusions, technical failures and MG-721
        cluster counts are applied here."""
        folder = self.bin_dirs.get("release") or next(iter(self.bin_dirs.values()), None)
        if folder is None:
            raise RuntimeError("no binaries for mg_evidence")
        args = [str(a) for a in args]
        if args[:1] == ["entry"] and self.test_overrides():
            args += ["--test-overrides", str(self.test_overrides())]
        if args[:2] == ["entry", "analyze"] and "--root" not in args:  # MG-942 R1: frozen repository files, read-only
            args += ["--root", str(self.root)]
        try:
            proc = subprocess.run([str(exe(folder, "mg_evidence")), *args, "--json"], capture_output=True,
                                  timeout=timeout)
            code, stdout = proc.returncode, proc.stdout
        except subprocess.TimeoutExpired:
            code, stdout = None, b""
        try:
            envelope = json.loads(stdout.decode("utf-8")) if stdout.strip() else None
        except (ValueError, UnicodeDecodeError):
            envelope = None
        self._append({"kind": "analysis", "program": "mg_evidence", "args": [self.short(a) for a in args],
                      "exit": code if code is not None else "timeout",
                      "envelope_sha256": sha256(stdout) if stdout else None})
        if code == 0 and args[:2] == ["entry", "analyze"]:
            result = envelope["result"]
            for x in result["exclusions"]:
                self.exclude(x["unit"], x["reason"])
            for t in result["technical_failures"]:
                self._append(t)
            self.cluster_bootstraps += result["cluster_bootstraps"]
            for c in result["stats_calls"]:  # MG-706: the methods the C++ analysis called, as stats.CALLS logs them
                self._append({"kind": "stats", "function": c["function"], "method": c["method"]})
            # MG-943 T003: the studio-written run files the analysis read (path inside the run folder, sha256)
            self.inputs_read = getattr(self, "inputs_read", []) + list(result.get("inputs_read") or [])
        elif code == 5 and envelope and envelope["error"]["code"] in ("entry.validation.missing_key",
                                                                      "entry.validation.key_type"):
            # condition 10: a required key of studio output is missing; the run stops for a fix, never an exclusion
            self._append({"kind": "technical_failure", "source": "studio_output", "reason": envelope["error"]["code"],
                          "detail": envelope["error"]["message"]})
        elif code == 1 and envelope and envelope["error"]["code"] == "entry.analysis_error":
            # MG-942 R8 (condition 5): a statistic raised; raise the same Python type so the run records
            # not_run "analysis_error: <type>" as when the old analysis raised
            kind, _, text = envelope["error"]["message"].partition(": ")
            exc = getattr(builtins, kind, None)
            raise (exc if isinstance(exc, type) and issubclass(exc, Exception) else RuntimeError)(text)
        return code, envelope

    def _record(self, program, config, args, code, stdout):
        """Row O10 (MG-909): the call's stdout bytes, unchanged, in recorded/call-NNNN.json, and one listing line."""
        rel = f"recorded/call-{self.calls:04d}.json"
        data = stdout or b""
        (self.out_dir / "recorded").mkdir(exist_ok=True)
        (self.out_dir / rel).write_bytes(data)
        line = {"run_id": self.run_id, "call": self.calls, "seq": self.seq, "path": rel, "sha256": sha256(data),
                "program": program, "config": config, "argv": [program, "studio", *[self.short(str(a)) for a in args]],
                "exit": code if code is not None else "timeout"}
        with (self.out_dir / RECORDED_INDEX).open("ab") as f:
            f.write((json.dumps(line, sort_keys=True) + "\n").encode("utf-8"))

    def recorded_record(self):
        """The manifest's recorded block: run id, listing path and sha256, count of recorded files."""
        index = self.out_dir / RECORDED_INDEX
        have = index.is_file()
        return {"run_id": self.run_id, "index": RECORDED_INDEX if have else None,
                "index_sha256": sha256(index.read_bytes()) if have else None,
                "count": len(read_listing(index)) if have else 0}

    def recorded(self, path):
        """A recorded file of this run (bytes), or None with a technical-failure attempt line (read_recorded)."""
        try:
            return read_recorded(self.out_dir, path, self.run_id)
        except RecordedRefusal as r:
            self._append({"kind": "technical_failure", "source": "recorded_input", "path": str(path),
                          "reason": r.reason})
            return None

    def workspace_import(self, config, source, into, seed):
        """Create a workspace from an MGL song: `midigenesis_ws import SOURCE --into DIR --format mgl --seed S --json`,
        the studio catalog's documented setup for a {project} (E60). Recorded as an attempt of kind `setup` (not a
        studio call, so the manifest's studio_calls stays the count of `call` lines)."""
        folder = self.bin_dirs.get(config)
        if folder is None:
            raise RuntimeError(f"no binaries for configuration {config}")
        cmd = [str(exe(folder, "midigenesis_ws")), "import", str(source), "--into", str(into), "--format", "mgl",
               "--seed", str(int(seed)), "--json"]
        try:
            proc = subprocess.run(cmd, capture_output=True, timeout=300, env=qt_path_env(folder))
            code, stdout = proc.returncode, proc.stdout
        except subprocess.TimeoutExpired:
            code, stdout = None, b""
        try:
            envelope = json.loads(stdout.decode("utf-8")) if stdout.strip() else None
        except (ValueError, UnicodeDecodeError):
            envelope = None
        self._append({"kind": "setup", "program": "midigenesis_ws", "config": config,
                      "args": ["import", self.short(str(source)), "--into", self.short(str(into)), "--format", "mgl",
                               "--seed", str(int(seed))],
                      "exit": code if code is not None else "timeout", "ok": (envelope or {}).get("ok"),
                      "error_code": ((envelope or {}).get("error") or {}).get("code"),
                      "envelope_sha256": sha256(stdout) if stdout else None})
        return code, envelope

    def mcp(self, config, workspace, calls, grants=("--grant-propose", "--grant-merge", "main"), timeout=300):
        """Call tools of the local stdio MCP host bound to one workspace (E06's MCP principal): ONE
        `midigenesis_ws_mcp --workspace W <grants> --quiet` process per batch, fed initialize, initialized and one
        tools/call per (tool, arguments) in `calls`. The grants are the person's launch decision and are recorded.
        Returns (exit code or None on timeout, [{ok, data, error_code, text} per call; None when unanswered]); one
        attempt line of kind `mcp` per call (tool, grants, exit, ok, error_code, sha256 of the answer)."""
        folder = self.bin_dirs.get(config)
        if folder is None:
            raise RuntimeError(f"no binaries for configuration {config}")
        msgs = [{"jsonrpc": "2.0", "id": 1, "method": "initialize",
                 "params": {"protocolVersion": "2025-06-18", "capabilities": {},
                            "clientInfo": {"name": "r6-runner", "version": RUNNER_VERSION}}},
                {"jsonrpc": "2.0", "method": "notifications/initialized"}]
        msgs += [{"jsonrpc": "2.0", "id": i + 2, "method": "tools/call", "params": {"name": t, "arguments": a}}
                 for i, (t, a) in enumerate(calls)]
        data = ("\n".join(json.dumps(m, sort_keys=True) for m in msgs) + "\n").encode("utf-8")
        cmd = [str(exe(folder, "midigenesis_ws_mcp")), "--workspace", str(workspace), *grants, "--quiet"]
        try:  # not counted in studio_calls (the count of `call` lines, deviation check D7)
            proc = subprocess.run(cmd, input=data, capture_output=True, timeout=timeout, env=qt_path_env(folder))
            code, stdout = proc.returncode, proc.stdout
        except subprocess.TimeoutExpired:
            code, stdout = None, b""
        answers = {}
        for line in stdout.decode("utf-8", errors="replace").splitlines():
            try:
                msg = json.loads(line)
            except ValueError:
                continue
            if isinstance(msg, dict) and isinstance(msg.get("id"), int) and msg["id"] >= 2:
                answers[msg["id"] - 2] = (msg, line.encode("utf-8"))
        out = []
        for i, (tool, _) in enumerate(calls):
            msg, raw = answers.get(i, (None, b""))
            res = None
            if msg is not None:
                r = msg.get("result") or {}
                text = " ".join(c.get("text", "") for c in r.get("content") or [] if isinstance(c, dict))
                if "error" in msg:  # a protocol error (unknown tool, bad arguments)
                    text = str((msg["error"] or {}).get("message", ""))
                ok = "error" not in msg and not r.get("isError")
                code_word = None if ok else (text.split(":", 1)[0].strip() if ":" in text else "mcp.protocol")
                res = {"ok": ok, "data": r.get("structuredContent") if ok else None, "error_code": code_word,
                       "text": text}
            self._append({"kind": "mcp", "program": "midigenesis_ws_mcp", "config": config, "tool": tool,
                          "grants": list(grants), "exit": code if code is not None else "timeout",
                          "ok": res["ok"] if res else None, "error_code": res["error_code"] if res else None,
                          "answer_sha256": sha256(raw) if raw else None})
            out.append(res)
        return code, out

    def legacy(self, config, args, timeout=900):
        """Run the legacy `midigenesis <args>` (E10: `campaign FILE --dir DIR --guard on|off`, the only command with
        the MG-671 guard switch) from the configuration's folder; returns (exit code or None on timeout, stdout text).
        One attempt line of kind `legacy`; not a studio call, so studio_calls stays the count of `call` lines (D7)."""
        folder = self.bin_dirs.get(config)
        if folder is None:
            raise RuntimeError(f"no binaries for configuration {config}")
        cmd = [str(exe(folder, "midigenesis")), *[str(a) for a in args]]
        try:
            proc = subprocess.run(cmd, capture_output=True, timeout=timeout, env=qt_path_env(folder))
            code, stdout = proc.returncode, proc.stdout
        except subprocess.TimeoutExpired:
            code, stdout = None, b""
        self._append({"kind": "legacy", "program": "midigenesis", "config": config,
                      "args": [self.short(str(a)) for a in args], "exit": code if code is not None else "timeout",
                      "stdout_sha256": sha256(stdout) if stdout else None})
        return code, stdout.decode("utf-8", errors="replace")


# ---------------------------------------------------------------------------------------------------------- result
# ------------------------------------------------------------------------------------------- shared helpers (MG-909)
# The migrated experiment scripts import these instead of keeping their own copies. Every number comes from a studio
# call: this block holds no statistics (research.r7_helpers checks its source).

def clean(x):
    """Non-finite floats become None (the e02/e43 `clean`)."""
    if isinstance(x, float) and not math.isfinite(x):
        return None
    if isinstance(x, (list, tuple)):
        return [clean(v) for v in x]
    if isinstance(x, dict):
        return {k: clean(v) for k, v in x.items()}
    return x


def write(ctx, name, obj):
    """A run-folder JSON file, byte for byte as the e02/e43 `write`."""
    (ctx.out_dir / name).write_text(json.dumps(clean(obj), indent=1, sort_keys=True), encoding="utf-8")


def S(ctx, *words, _config="release", _program="midigenesis_ws", _request=None, _timeout=300, **options):
    """One studio call: words, then --name value per option (True: bare flag; False/None: left out; lists and
    objects: compact JSON). Returns the envelope's result, or None when the call fails."""
    args = [str(w) for w in words]
    for name, value in options.items():
        if value is None or value is False:
            continue
        args.append("--" + name.replace("_", "-"))
        if value is not True:
            args.append(json.dumps(value, separators=(",", ":"), sort_keys=True)
                        if isinstance(value, (list, dict)) else str(value))
    code, env = ctx.studio(_config, _program, args, request=_request, timeout=_timeout)
    return env.get("result") if code == 0 and isinstance(env, dict) and env.get("ok") is True else None


def _stats(ctx, command, params):
    """`studio stats <command> --data FILE` on the Qt-free host; the input goes to stats-inputs/ in the run folder."""
    data = {k: v for k, v in params.items() if v is not None}
    folder = ctx.out_dir / "stats-inputs"
    folder.mkdir(exist_ok=True)
    path = folder / f"{ctx.calls + 1:04d}-{command}.json"
    path.write_bytes((json.dumps(data, sort_keys=True) + "\n").encode("utf-8"))
    return S(ctx, "stats", command, data=str(path), _program="midigenesis_studio_core")


def paired_test(ctx, diffs, *, clusters=None, alternative=None, hl=True, mde_power=None, tost_margin=None,
                resamples=None, seed=None, level=None, alpha=None, reps=None):
    """`studio stats paired`: Wilcoxon, or the sign test when the entry's registered fallback is active. The result
    names the method it used; None when the call fails."""
    return _stats(ctx, "paired", {
        "diffs": None if clusters is not None else list(diffs), "clusters": clusters,
        "test": "sign" if ctx.fallback_active else "wilcoxon", "alternative": alternative, "hl": hl or None,
        "mde_power": mde_power, "tost_margin": tost_margin, "resamples": resamples, "seed": seed, "level": level,
        "alpha": alpha, "reps": reps})


def one_sample_test(ctx, values, mu=0.0, **options):
    """paired_test on the values minus mu."""
    return paired_test(ctx, [v - mu for v in values], **options)


def proportion_test(ctx, **params):
    """`studio stats proportion`: single (k, n[, p0]), paired (a, b, c, d) or independent (k1, n1, k2, n2)."""
    return _stats(ctx, "proportion", params)


def one_sided_of(r):
    """The old one_sided: (p_greater, p_less, method)."""
    return r["p_greater"], r["p_less"], r["method"]


def shift_of(r):
    """The old shift: the Hodges-Lehmann row's estimate, interval, method and zeros."""
    h = r["hl"]
    return {"estimate": h["estimate"], "interval": h["interval"], "method": h["method"], "zeros": h["zeros"]}


def mde_of(r):
    """The old mde_at: (value, None) when the power is reached, else (the search bound, the note)."""
    m = r["mde"]
    return (m["value"], None) if m["reached"] else (m["bound"], m["note"])


def tost_row_of(field, family, r):
    """The old tost_row."""
    t = r["tost"]
    return {"field": field, "family": family, "n": t["n"], "estimate": t["estimate"], "interval90": t["interval90"],
            "equivalent": t["equivalent"], "outcome": t["outcome"], "raw": t}


# ------------------------------------------------------------------------------------- recorded inputs (MG-909, O10)
class RecordedRefusal(Exception):
    def __init__(self, reason):
        super().__init__(reason)
        self.reason = reason


def read_listing(index: Path) -> list:
    return [json.loads(ln) for ln in index.read_text(encoding="utf-8").splitlines() if ln.strip()]


def read_recorded(run_dir, path, run_id) -> bytes:
    """A recorded file's bytes, only when this run folder lists it under run_id with a matching sha256."""
    run_dir, path = Path(run_dir), str(path)
    index = run_dir / RECORDED_INDEX
    if not index.is_file():
        raise RecordedRefusal("recorded.no_manifest")
    line = next((ln for ln in read_listing(index) if ln.get("path") == path), None)
    if line is None:
        raise RecordedRefusal("recorded.unlisted")
    if line.get("run_id") != run_id:
        raise RecordedRefusal("recorded.other_run")
    f = run_dir / path
    if not f.is_file():
        raise RecordedRefusal("recorded.missing")
    data = f.read_bytes()
    if sha256(data) != line.get("sha256"):
        raise RecordedRefusal("recorded.hash_mismatch")
    return data


def call_log_difference(expected, listing):
    """None when the calls ({program, config, argv}) match the listing in order, else the first difference."""
    key = ("program", "config", "argv")
    got = [{k: ln.get(k) for k in key} for ln in listing]
    want = [{k: c.get(k) for k in key} for c in expected]
    for i in range(max(len(want), len(got))):
        w = want[i] if i < len(want) else None
        g = got[i] if i < len(got) else None
        if w == g:
            continue
        if w is None or (g is not None and w in got[i + 1:] and g not in want[i + 1:]):
            kind = "extra"  # a call the expected list does not have at this point
        elif g is None or (g not in got[:i] and g in want[i + 1:] and w not in got[i + 1:]):
            kind = "missing"  # an expected call that did not happen
        elif w in got[i + 1:] and g in want[i + 1:]:
            kind = "reordered"
        else:
            kind = "changed"
        return {"position": i, "kind": kind, "expected": w, "actual": g}
    return None


OVERCLAIM = re.compile(r"\b(?:no effect(?! size)|no difference|did not change|same as)\b", re.I)
SIGNIFICANT = re.compile(r"\b(?:non-?\s?)?significant(?:ly)?\b", re.I)
CLAIM_REASON = re.compile(r"\bC\d\d-R\d+\b")
NULL_OUTCOME = re.compile(r"^- Outcome: null\b", re.M)
NUMERIC_MARGIN = re.compile(r"\bmargin\b[^0-9\n]{0,12}?\d", re.I)
QUOTED = 'Back to the paper: "'  # the preregistered consequence, quoted from the frozen entry: exempt


def wording_problems(text: str) -> list:
    """Wording guard over one result.md: [{line, rule, text}]. `no effect`, `no difference`, `did not change` and
    `same as` need `equivalent within` in the same paragraph; `significant` needs `adjusted p` and a claim-reason id
    (Cxx-Rn) there; a null result names a numeric margin (or `margin: not declared`) and the MDE."""
    lines = text.replace("\r\n", "\n").split("\n")
    out, para = [], []

    def close():
        body = "\n".join(t for _, t in para)
        for no, t in para:
            for m in OVERCLAIM.finditer(t):
                if "equivalent within" not in body.lower():
                    out.append({"line": no, "rule": "overclaim", "text": m.group(0)})
            for m in SIGNIFICANT.finditer(t):
                if not ("adjusted p" in body.lower() and CLAIM_REASON.search(body)):
                    out.append({"line": no, "rule": "unadjusted_significant", "text": m.group(0)})
        para.clear()

    for no, t in enumerate(lines, 1):
        if not t.strip():
            close()
        elif not t.startswith(QUOTED):
            para.append((no, t))
    close()
    own = "\n".join(t for t in lines if not t.startswith(QUOTED))
    m = NULL_OUTCOME.search(own)
    if m:
        at = own[:m.start()].count("\n") + 1
        if not (NUMERIC_MARGIN.search(own) or "margin: not declared" in own.lower()):
            out.append({"line": at, "rule": "null_without_margin", "text": "null result names no margin"})
        if "MDE" not in own:
            out.append({"line": at, "rule": "null_without_mde", "text": "null result names no MDE"})
    return sorted(out, key=lambda v: v["line"])


# Moved to mg_evidence by MG-963 (Round 7; docs/lab/engineering/rounds/round7/equivalence/runner-slim.md): validate,
# render_md, the deviation report (deviation_findings .. deviation_main), Refusal, Run and entry_main. wording_problems,
# check_evidence_build and version_json stay for scripts/experiments/evidence.py until MG-964.


class TechnicalFailure(BaseException):
    """A missing required key of studio output (research condition 10); an analysis's `except Exception` never
    catches it."""


class ForwardingContext(Context):
    def __init__(self, state_file):
        self.state_file = Path(state_file)
        st = json.loads(self.state_file.read_text(encoding="utf-8"))
        self.root, self.out_dir, self.songs_dir = Path(st["root"]), Path(st["out"]), Path(st["songs_dir"])
        self.entry = freeze.load(self.root)[0][st["entry"]]
        self.mode, self.mock, self.seeds = st["mode"], st["mock"], list(st["seeds"])
        self.bin_dirs = {cfg: Path(d) for cfg, d in st["bin_dirs"]}
        self.fixture_manifest, self.run_id = st["fixture_manifest"], st["run_id"]
        self.fallback_active, self.methods_refused = st["fallback_active"], list(st["methods_refused"])
        self.attempts, self.tool = self.out_dir / "attempts.jsonl", st["tool"]
        self.songs_kept, self.last_poll, self.cluster_bootstraps = set(), None, []
        self._sync(st)

    def _sync(self, c):
        self.seq, self.calls, self.exclusions = c["seq"], c["calls"], c["exclusions"]
        self.song_count, self.notes = c["song_count"], list(c["notes"])

    def _step(self, kind, call):
        p = self.out_dir / ".mg-run" / "call.json"
        p.write_bytes(json.dumps(call, sort_keys=True).encode("utf-8"))
        proc = subprocess.run([self.tool, "run", "step", kind, "--run", str(self.out_dir), "--call", str(p)],
                              capture_output=True)
        try:
            ans = json.loads(proc.stdout.decode("utf-8"))
        except (ValueError, UnicodeDecodeError):
            raise RuntimeError(f"mg_evidence run step {kind}: exit {proc.returncode}: "
                               f"{proc.stderr.decode('utf-8', 'replace').strip()}") from None
        self._sync(ans["ctx"])
        err = ans.get("error")
        if err:
            kinds = {"RuntimeError": RuntimeError, "ValueError": ValueError, "FileNotFoundError": FileNotFoundError}
            if err["type"] == "TechnicalFailure":
                raise TechnicalFailure(err["message"])
            raise kinds.get(err["type"], RuntimeError)(err["message"])
        return ans

    @staticmethod
    def _envelope(data):
        try:
            return json.loads(data.decode("utf-8")) if data.strip() else None
        except (ValueError, UnicodeDecodeError):
            return None

    def check(self, step, status, detail=""):
        self._step("check", {"step": step, "status": status, "detail": detail})

    def exclude(self, unit, reason):
        self._step("exclude", {"unit": unit, "reason": reason})

    def log(self, note):
        self._step("note", {"text": note})

    def song_path(self, arm, unit, seed, ext=".mid") -> Path:
        return Path(self._step("song-path", {"arm": arm, "unit": unit, "seed": seed, "ext": ext})["path"])

    def keep_song(self, path, arm, unit, seed, model="", command="", sources=()):
        p = self._step("keep-song", {"path": str(path), "arm": arm, "unit": unit, "seed": seed, "model": model,
                                     "command": command, "sources": [str(s) for s in sources]})["path"]
        return Path(p) if p is not None else None

    def studio(self, config, program, args, request=None, timeout=300, poll=False, env=None, cwd=None, label=None,
               keep=True):
        ans = self._step("studio", {
            "config": config, "program": program, "args": [str(a) for a in args], "request": request,
            "request_given": request is not None, "timeout": timeout, "poll": bool(poll),
            "env": {str(k): str(v) for k, v in env.items()} if env else None, "cwd": str(cwd) if cwd else None,
            "cwd_flag": bool(cwd), "label": label, "perturb": bool(env or cwd or label), "keep": bool(keep)})
        if poll:
            lp = ans["last_poll"]
            keys = ("method", "interval_ms", "samples", "achieved_interval_ms", "bound_method", "bound_interval_ms",
                    "bound_sweeps", "endpoints", "error")
            self.last_poll = {k: lp[k] for k in keys if k in lp}
        return ans["exit"], self._envelope((self.out_dir / ans["recorded"]).read_bytes())

    def workspace_import(self, config, source, into, seed):
        ans = self._step("setup", {"config": config, "source": str(source), "into": str(into), "seed": int(seed)})
        return ans["exit"], self._envelope(Path(ans["stdout"]).read_bytes())

    def mcp(self, config, workspace, calls, grants=("--grant-propose", "--grant-merge", "main"), timeout=300):
        ans = self._step("mcp", {"config": config, "workspace": str(workspace), "calls": [[t, a] for t, a in calls],
                                 "grants": list(grants), "timeout": timeout})
        out = []
        for res in ans["answers"]:
            if res is not None:
                r = (json.loads(res["raw"]).get("result") or {}) if res["ok"] else {}
                res = {"ok": res["ok"], "data": r.get("structuredContent") if res["ok"] else None,
                       "error_code": res["error_code"], "text": res["text"]}
            out.append(res)
        return ans["exit"], out

    def legacy(self, config, args, timeout=900):
        ans = self._step("legacy", {"config": config, "args": [str(a) for a in args], "timeout": timeout})
        return ans["exit"], Path(ans["stdout"]).read_bytes().decode("utf-8", errors="replace")

    def evidence(self, args, timeout=900):
        args = [str(a) for a in args]
        if args[:1] == ["entry"] and self.test_overrides():
            args += ["--test-overrides", str(self.test_overrides())]
        if args[:2] == ["entry", "analyze"] and "--root" not in args:  # MG-942 R1, as Context.evidence
            args += ["--root", str(self.root)]
        ans = self._step("evidence", {"args": args, "timeout": timeout})
        code, envelope = ans["exit"], self._envelope(Path(ans["stdout"]).read_bytes())
        if code == 1 and envelope and (envelope.get("error") or {}).get("code") == "entry.analysis_error":
            kind, _, text = envelope["error"]["message"].partition(": ")  # MG-942 R8, as Context.evidence
            exc = getattr(builtins, kind, None)
            raise (exc if isinstance(exc, type) and issubclass(exc, Exception) else RuntimeError)(text)
        return code, envelope

    def recorded(self, path):
        p = self._step("recorded", {"path": str(path)})["path"]
        return Path(p).read_bytes() if p is not None else None


def analysis_step(argv) -> int:
    """MG-951: load the entry's analysis as Run.analyze does, run it with a ForwardingContext and write
    RUN_OUT/.mg-run/analysis.json (result or exception, technical failure, raw-table reason, stats calls, cluster
    counts) for `mg_evidence run`; exit 0 whenever the report was written."""
    if len(argv) != 2 or argv[0] != "--state":
        print("usage: run_experiment.py analysis-step --state RUN_OUT/.mg-run/state.json", file=sys.stderr)
        return EXIT_USAGE
    ctx = ForwardingContext(argv[1])
    analysis = ctx.root / "scripts" / "experiments" / f"e{ctx.entry.number.zfill(2)}" / "analysis.py"
    report = {"result": None, "exception": None, "technical_failure": None, "raw_not_representable": None,
              "stats_calls": [], "cluster_bootstraps": []}
    spec = importlib.util.spec_from_file_location(f"r6_analysis_e{ctx.entry.number}", analysis)
    mod = importlib.util.module_from_spec(spec)
    sys.path.insert(0, str(analysis.parent))
    try:
        spec.loader.exec_module(mod)
        report["raw_not_representable"] = getattr(mod, "RAW_TABLE_NOT_REPRESENTABLE", None)
        notes = getattr(mod, "DEVIATIONS", ())
        if getattr(mod, "EVIDENCE_ENTRY", None):  # Round 7 M1 (B1), as Run.analyze
            code, env = ctx.evidence(["entry", "describe", "--entry", mod.EVIDENCE_ENTRY])
            if code != 0:
                raise RuntimeError(f"mg_evidence entry describe {mod.EVIDENCE_ENTRY} exit {code}")
            desc = env["result"]
            notes = desc["deviations"]
            raw = desc["constants"].get("RAW_TABLE_NOT_REPRESENTABLE")
            report["raw_not_representable"] = raw["value"] if raw else None
        ctx._step("declare", {"deviations": list(notes)})
        report["result"] = mod.analyze(ctx)
    except TechnicalFailure as t:
        report["technical_failure"] = str(t)
    except Exception as ex:  # recorded by the tool as Run.execute does
        report["exception"] = {"type": type(ex).__name__,
                               "text": traceback.format_exception_only(type(ex), ex)[-1].strip()}
    finally:
        sys.path.remove(str(analysis.parent))
        st = sys.modules.get("stats")
        report["stats_calls"] = [{"function": c.get("function"), "method": c.get("method")}
                                 for c in getattr(st, "CALLS", [])]
        report["cluster_bootstraps"] = list(getattr(st, "CLUSTER_BOOTSTRAPS", []))
    (ctx.out_dir / ".mg-run" / "analysis.json").write_bytes(json.dumps(report).encode("utf-8"))
    return EXIT_OK


# ------------------------------------------------------------------------------- forwarding (MG-963 step 1a, Round 7)
# The command forms are unchanged; the work is done by `mg_evidence run` (entry and prereg forms, MG-951/952) and
# `mg_evidence deviations|deviation-summary` (MG-915). stdout, stderr and the exit code pass through unchanged. The
# analysis itself stays Python: mg_evidence starts `run_experiment.py analysis-step` (below) with --python/--runner.
class EvidenceRefused(Exception):
    """A registered run (--bin-root without --dry-run/--mock) whose mg_evidence would not be the frozen one."""


def find_evidence(argv) -> tuple:
    """mg_evidence location (O9 contract): --evidence-bin DIR, else MG_EVIDENCE (a file or a folder), else the
    --dev-bin / --bin-root/<configuration> / --bin folder, else the repository build trees. Returns (path or None,
    the places looked in) and argv without --evidence-bin. A registered run (MG-769 amendment 001, FZ-01 F2) takes
    only <--bin-root>/release/mg_evidence and raises EvidenceRefused before anything runs when it is missing, when
    --dev-bin is given, or when --evidence-bin or MG_EVIDENCE names a binary with other bytes."""
    looked, rest, given = [], [], None
    i = 0
    while i < len(argv):
        if argv[i] == "--evidence-bin" and i + 1 < len(argv):
            given = argv[i + 1]
            i += 2
            continue
        if argv[i].startswith("--evidence-bin="):
            given = argv[i].split("=", 1)[1]
            i += 1
            continue
        rest.append(argv[i])
        i += 1

    def opt(name):
        for j, a in enumerate(rest):
            if a == name and j + 1 < len(rest):
                return rest[j + 1]
            if a.startswith(name + "="):
                return a.split("=", 1)[1]
        return None

    if opt("--bin-root") and not any(a in ("--dry-run", "--mock") for a in rest):
        return frozen_evidence(Path(opt("--bin-root")), given, opt("--dev-bin"), rest)
    candidates = []
    if given:
        candidates.append(Path(given))
    elif os.environ.get("MG_EVIDENCE"):
        candidates.append(Path(os.environ["MG_EVIDENCE"]))
    else:
        if opt("--dev-bin"):
            candidates.append(Path(opt("--dev-bin")))
        if opt("--bin-root"):
            candidates += [Path(opt("--bin-root")) / cfg for cfg in CONFIGURATIONS]
        if opt("--bin"):
            candidates.append(Path(opt("--bin")))
        root = Path(__file__).resolve().parents[2]
        for preset in ("windows-msvc-ninja", "windows-msvc", "linux-gcc", "linux-clang", "macos-clang"):
            candidates += [root / "build" / preset / "Release", root / "build" / preset / "bin" / "Release"]
    for c in candidates:
        f = c if c.is_file() else exe(c, "mg_evidence")
        looked.append(str(c))
        if f.is_file():
            return f, looked, rest
    return None, looked, rest


def frozen_evidence(bin_root: Path, given, dev_bin, rest) -> tuple:
    """find_evidence in a registered run: the frozen <bin-root>/release/mg_evidence only (F2)."""
    tool = exe(bin_root / "release", "mg_evidence")
    if not tool.is_file():
        raise EvidenceRefused(f"wrong_build: {tool} missing (a registered run takes only the frozen "
                              "<bin-root>/release/mg_evidence)")
    if dev_bin:
        raise EvidenceRefused("wrong_build: --dev-bin in a registered run (only <bin-root>/release/mg_evidence runs)")
    for name, other in (("--evidence-bin", given), ("MG_EVIDENCE", os.environ.get("MG_EVIDENCE"))):
        if not other:
            continue
        f = Path(other) if Path(other).is_file() else exe(Path(other), "mg_evidence")
        if not f.is_file() or sha256_path(f) != sha256_path(tool):
            raise EvidenceRefused(f"wrong_build: {name} {other} is not the frozen {tool} (a registered run takes only "
                                  "<bin-root>/release/mg_evidence; unset it or give the frozen binary)")
    return tool, [str(bin_root / "release")], rest


def forward(argv, head) -> int:
    """Start `mg_evidence <head> <argv>` with this interpreter and this file as the analysis-step runner."""
    try:
        tool, looked, rest = find_evidence(argv)
    except EvidenceRefused as r:
        print(f"error: refused: {r}", file=sys.stderr)
        return EXIT_REFUSED
    if tool is None:
        print(f"error: mg_evidence not found (looked in: {', '.join(looked) or 'nothing'})", file=sys.stderr)
        return EXIT_IO
    extra = [] if any(a == "--root" or a.startswith("--root=") for a in rest) else         ["--root", str(Path(__file__).resolve().parents[2])]  # the old default root: this file's repository
    if head[:1] == ["run"]:
        extra += ["--python", sys.executable] + ([] if "--runner" in rest else ["--runner", str(Path(__file__).resolve())])
    sys.stdout.flush()
    return subprocess.run([str(tool), *head, *rest, *extra]).returncode


def main(argv) -> int:
    sys.modules.setdefault("run_experiment", sys.modules[__name__])  # MG-909: analyses import the running module
    if argv and argv[0] == "analysis-step":
        return analysis_step(argv[1:])
    if argv and argv[0] in ("deviations", "deviation-summary"):
        return forward(argv[1:], [argv[0]])
    if argv and argv[0] in ("-h", "--help"):
        print(__doc__.strip())
        return EXIT_OK
    if "--entry" in argv:
        return forward(argv, ["run"])
    valued = ("--bin-root", "--dev-bin", "--seeds", "--out", "--evidence-dir", "--root", "--clock", "--evidence-bin",
              "--python", "--runner")
    rest, entry, i = [], None, 0
    while i < len(argv):  # the entry id may stand anywhere, as with the old argparse form
        a = argv[i]
        if a in valued and i + 1 < len(argv):
            rest += [a, argv[i + 1]]
            i += 2
            continue
        if entry is None and not a.startswith("-"):
            entry = a.upper() if re.fullmatch(r"[eE][0-9]+", a) else a
        else:
            rest.append(a)
        i += 1
    return forward(["--entry", entry, *rest] if entry is not None else rest, ["run"])


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
