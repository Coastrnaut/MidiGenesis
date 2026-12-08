"""Preregistered experiment runner: `python -I scripts/experiments/run_experiment.py Exx [options]`.

Runs one frozen entry of docs/lab/round6/experiments-r6.md through its analysis (scripts/experiments/eNN/analysis.py,
which calls the product only through the studio CLI) and writes manifest.json, attempts.jsonl, deviations.md,
result.json and result.md. The checks run in this order; the first failure ends the run as `not_run: <code>`
(exit 7, run files still written):

  entry hash = Index hash = frozen hash (freeze_mismatch); analysis present (analysis_missing);
  registered runs only: claim-table rules frozen (rules_not_frozen), evidence build (wrong_build),
  fixture set (fixture_mismatch), clean driving tree (dirty_tree);
  contrast entries: every named method validated (method_not_validated); then the analysis and its result check
  (an invalid result exits 5). The runner records raw p only; Holm runs once, in the evidence pack (R6-090).
Every song a run produces is kept for listening in a DAW: a studio call whose --out is a .mid/.midi (or .mgl/.mgproj)
file is copied, with its .mgl/.mgproj/plan/project-directory source, to out/experiments/E-NN/<run-utc>/songs/<arm>/
<unit>_s<seed>.mid and listed in songs/index.csv; an analysis may also call ctx.song_path() and ctx.keep_song().
Each run gets its own folder and no run deletes another run's songs.
Every finished run's deviations.md also gets a generated deviation report (MG-706): the frozen entry and its optional
declaration file scripts/experiments/eNN/declared.json compared with what the run did (classes D1-D10, X1-X6, minor or
major); it never changes the outcome or the exit code. `run_experiment.py deviations <run_dir> [--write]` regenerates
it (text outside the markers is kept) and `run_experiment.py deviation-summary <run_dir>... [--out FILE]` writes the
round summary.
`run_experiment.py --entry docs/lab/experiments/<name>/prereg.md [--bin DIR]` (MG-752) runs a research experiment
frozen by `studio.py op freeze` after checking its lock (freeze_mismatch, fixture_mismatch, exit 7).
Contract: specs/666-mg-666-preregistered-experiment-runner/contracts/runner-cli.md.
"""
import argparse
import builtins
import csv
import datetime
import hashlib
import importlib.util
import json
import math
import os
import re
import shutil
import subprocess
import sys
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


def is_number(x) -> bool:
    return isinstance(x, (int, float)) and not isinstance(x, bool) and math.isfinite(x)


def validate(res, entry, reg=None) -> list:
    """Problems of an analysis result (empty means valid). An adjusted p anywhere, and a p-value without a key in the
    multiplicity registry, are refused (MG-709; raw p only, adjustment runs once in R6-090)."""
    if not isinstance(res, dict):
        return ["result is not an object"]
    outcome = res.get("outcome")
    if outcome not in OUTCOMES:
        return [f"outcome {outcome!r} not in {', '.join(OUTCOMES)}"]
    out = freeze.result_p_problems(res, entry, reg)
    primary = res.get("primary")
    if outcome in ("not_estimable", "not_run"):
        if not isinstance(res.get("reason"), str) or not res["reason"].strip():
            out.append(f"{outcome} needs a reason")
        if outcome == "not_estimable" and not (isinstance(res.get("coverage"), list) and res["coverage"]):
            out.append("not_estimable needs a non-empty coverage table")
        return out
    if not isinstance(primary, dict):
        return out + ["primary block missing"]
    if not is_number(primary.get("estimate")):
        out.append("primary.estimate missing or not a number")
    mde = primary.get("mde")
    if entry.confirmatory:
        iv, p = primary.get("interval"), primary.get("p_raw")
        if not is_number(mde):
            out.append("primary.mde missing or not a number")
        if not (isinstance(iv, (list, tuple)) and len(iv) == 2 and all(is_number(v) for v in iv)):
            out.append("primary.interval missing (two numbers required for a contrast entry)")
        if not (is_number(p) and 0.0 <= p <= 1.0):
            out.append("primary.p_raw missing or outside [0, 1]")
    elif not (is_number(mde) or (isinstance(mde, str) and mde.startswith("not_applicable"))):
        out.append("primary.mde missing (a number or a 'not_applicable ...' statement)")
    return out


def fmt(x):
    return f"{x:.6g}" if isinstance(x, float) else str(x)


# ------------------------------------------------------------------------------------------- wording guard (MG-708)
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


def render_md(result: dict) -> str:
    """result.md. not_estimable and not_run are never worded as a null result."""
    outcome = result["outcome"]
    lines = [f"# Result {result['entry']} ({result['mode']} run)", "",
             f"- Entry sha256: `{result['entry_sha256']}`",
             f"- Evidence weight: {result.get('weight') or '-'}; claim family: {result.get('family') or '-'}; "
             f"moves: {', '.join(result.get('moves') or []) or '-'}",
             f"- Support predicate: {result.get('support_rule') or '-'}"]
    if outcome == "not_run":
        lines += [f"- Outcome: not run ({result.get('reason')})", "",
                  "The runner refused the analysis; no estimate was computed. This is a blocker naming what is "
                  "missing, not a finding about the effect."]
    elif outcome == "not_estimable":
        lines += ["- Outcome: not estimable", f"- Reason: {result.get('reason')}", "",
                  "The data the primary needs do not exist; no estimate was computed and no effect size is implied.",
                  "", "Coverage:", ""]
        cov = result.get("coverage") or []
        cols = sorted({k for row in cov if isinstance(row, dict) for k in row})
        if cols:
            lines += ["| " + " | ".join(cols) + " |", "|" + "---|" * len(cols)]
            lines += ["| " + " | ".join(fmt(row.get(c, "")) for c in cols) + " |" for row in cov]
        else:
            lines += [f"- {fmt(row)}" for row in cov]
    else:
        p = result.get("primary") or {}
        iv = p.get("interval")
        interval = f"[{fmt(iv[0])}, {fmt(iv[1])}]" if iv else "none (census or check)"
        if iv and p.get("interval_method"):
            interval += f" ({p.get('interval_method')})"
        raw_p = fmt(p["p_raw"]) if p.get("p_raw") is not None else "-"
        if p.get("test"):
            raw_p += f" ({p.get('test')}, {p.get('sided')})"
        mde = fmt(p.get("mde")) + (f" {p.get('mde_unit')}" if p.get("mde_unit") else "")
        if p.get("n") is not None:
            mde += f" (n = {p.get('n')})"
        lines += [f"- Outcome: {outcome} (support predicate evaluated on the raw p; Holm is applied once in R6-090)",
                  f"- Primary metric: {p.get('metric', '-')}", f"- Estimate: {fmt(p.get('estimate'))}",
                  f"- Interval: {interval}", f"- Raw p: {raw_p}", f"- MDE at the achieved n: {mde}"]
        if iv or result.get("margin") is not None:  # MG-708: every contrast names its equivalence margin
            margin = result.get("margin")
            lines.append(f"- Equivalence margin: +/-{fmt(margin)}" if margin is not None
                         else "- Equivalence margin: not declared (the result is never labelled equivalent)")
        eq = result.get("equivalence")
        if isinstance(eq, dict) and eq.get("outcome"):
            iv90 = eq.get("interval90") or []
            detail = f"90% interval [{fmt(iv90[0])}, {fmt(iv90[1])}]" if len(iv90) == 2 else "no 90% interval"
            if eq.get("p_tost") is not None:
                detail += f", TOST p {fmt(eq['p_tost'])}"
            lines.append(f"- Equivalence: {eq['outcome']} ({detail}; {eq.get('method', '-')})")
        if result.get("paper_consequence"):
            lines += ["", f"Back to the paper: \"{result['paper_consequence']}\""]
    lines += ["", f"Exclusions: {result.get('exclusions', 0)} (attempts.jsonl). Deviations: deviations.md.", ""]
    return "\n".join(lines)


# ---------------------------------------------------------------------------------------------------------- deviations
# MG-706 (R6-126): compare the frozen entry and its declaration file (scripts/experiments/eNN/declared.json, committed
# with the analysis) with what the run did (manifest, attempts.jsonl with its `call` and `stats` lines, result). The
# report is disclosed beside the result: a finding never changes the outcome or the exit code.
DEVIATION_CLASSES = {  # id: (name, severity)
    "D1": ("comparison_not_run", "major"), "D2": ("truncated_diagnostics", "minor"),
    "D3": ("promised_interval_missing", "major"), "D4": ("unit_mismatch", "major"),
    "D5": ("fault_class_shift", "major"), "D6": ("analysis_committed_after_start", "major"),
    "D7": ("unlogged_analysis_run", "major"), "D8": ("impossible_direction", "major"),
    "D9": ("set_vs_effective", "minor"), "D10": ("registration_unrecorded", "minor"),
    "X1": ("n_short", "minor"), "X2": ("undeclared_exclusion", "major"), "X3": ("undeclared_method", "major"),
    "X4": ("metric_not_computed", "major"), "X5": ("stopping_rule_exceeded", "major"), "X6": ("seeds_differ", "minor"),
}
SECTION_BEGIN, SECTION_END = "<!-- mg-deviation-report:begin -->", "<!-- mg-deviation-report:end -->"
DECLARED = "declared.json"
PREDICATE_OPS = {"==": lambda a, b: a == b, "!=": lambda a, b: a != b, "<": lambda a, b: a < b,
                 "<=": lambda a, b: a <= b, ">": lambda a, b: a > b, ">=": lambda a, b: a >= b,
                 "in": lambda a, b: a in b}


def utc(stamp):
    """An ISO 8601 time (any offset, or Z) as an aware UTC datetime; None if missing or unreadable."""
    try:
        t = datetime.datetime.fromisoformat(str(stamp).strip().replace("Z", "+00:00"))
    except ValueError:
        return None
    return (t if t.tzinfo else t.replace(tzinfo=datetime.timezone.utc)).astimezone(datetime.timezone.utc)


def holds(pred, case) -> bool:
    """A declared fault-class predicate {field, op, value} on one generated case; malformed means it fails."""
    try:
        return bool(PREDICATE_OPS[pred["op"]](case[pred["field"]], pred["value"]))
    except (KeyError, TypeError):
        return False


def registry_statement(man) -> str:
    return (f"Registry: internal. Entry {man.get('entry')} sha256 {man.get('entry_sha256')} is frozen in "
            f"{freeze.FROZEN} of this repository (driving commit {man.get('driving_commit') or 'none'}, run started "
            f"{man.get('started_utc')}); no third-party registry was used.")


def deviation_findings(inp):
    """(findings, not declared, not checked) of one run. inp: entry {methods, fallback}, declared (dict or None),
    manifest, attempts (list), result, analysis_committed_utc (str or None)."""
    dec, man, res = inp.get("declared") or {}, inp.get("manifest") or {}, inp.get("result") or {}
    attempts, entry = inp.get("attempts") or [], inp.get("entry") or {}
    ach = res.get("achieved") if isinstance(res.get("achieved"), dict) else {}
    primary = res.get("primary") if isinstance(res.get("primary"), dict) else {}
    refused = res.get("outcome") == "not_run"
    found, not_declared, not_checked = [], [], [f"{name} (missing or unreadable)" for name in inp.get("missing") or []]

    def add(cid, detail):
        found.append({"class": cid, "name": DEVIATION_CLASSES[cid][0], "severity": DEVIATION_CLASSES[cid][1],
                      "detail": detail})

    def declared(key, *classes):
        if key in dec:
            return True
        not_declared.append(f"{key} ({', '.join(classes)})")
        return False

    got = ach.get("arms") if isinstance(ach.get("arms"), dict) else {}
    if declared("arms", "D1", "X1"):  # D1 comparison not run, X1 n short
        for arm, planned in sorted(dec["arms"].items()):
            n = None if refused else got.get(arm)
            if not n:
                add("D1", f"arm {arm} declared n {planned}, " +
                    (f"run refused ({res.get('reason')})" if refused else f"achieved {n or 0}"))
            elif is_number(planned) and n < planned:
                add("X1", f"arm {arm} planned n {planned}, achieved {n}")
    diag = ach.get("diagnostics")  # D2 truncated diagnostics
    if isinstance(diag, dict) and is_number(diag.get("shown")) and is_number(diag.get("total")) \
            and diag["shown"] < diag["total"]:
        add("D2", f"diagnostics shown {diag['shown']} of {diag['total']}")
    if declared("intervals", "D3"):  # D3 promised interval missing
        for m in dec["intervals"]:
            block = primary if m == "primary" else (res.get("secondary") or {}).get(m)
            iv = block.get("interval") if isinstance(block, dict) else None
            if not (isinstance(iv, (list, tuple)) and len(iv) == 2 and all(is_number(v) for v in iv)):
                add("D3", f"interval promised for {m}, none reported")
    if declared("unit", "D4") and str(dec["unit"]).startswith("cluster:") and primary.get("interval"):
        unit = primary.get("interval_unit") or "case"  # D4 clustered unit, interval at another unit
        if unit != dec["unit"]:
            add("D4", f"unit of analysis {dec['unit']}, interval computed at {unit}")
    if declared("fault_classes", "D5"):  # D5 generated cases fail their declared fault-class predicate
        bad = {}
        for case in ach.get("fault_cases") or []:
            cls = case.get("class") if isinstance(case, dict) else None
            pred = dec["fault_classes"].get(cls)
            if pred is None or not holds(pred, case):
                bad.setdefault(cls, [0, pred])[0] += 1
        for cls, (k, pred) in sorted(bad.items(), key=lambda x: str(x[0])):
            add("D5", f"class {cls}: {k} generated case(s) " + (
                f"fail {pred.get('field')} {pred.get('op')} {pred.get('value')!r}" if isinstance(pred, dict)
                else "of an undeclared class"))
    committed, started = utc(inp.get("analysis_committed_utc")), utc(man.get("started_utc"))
    if committed is None:  # D6 analysis committed after the run started
        not_checked.append("D6 (no git history for the analysis folder)")
    elif started is None:
        not_checked.append("D6 (no run start time)")
    elif committed > started:
        add("D6", f"analysis folder last committed {committed:%Y-%m-%dT%H:%M:%SZ}, run started "
                  f"{started:%Y-%m-%dT%H:%M:%SZ}")
    calls = sum(1 for a in attempts if a.get("kind") == "call")  # D7 calls outside the logged wrapper
    if "attempts.jsonl" in (inp.get("missing") or []):
        pass  # named under not checked; a missing log is not turned into a finding
    elif man.get("studio_calls") != calls:
        add("D7", f"manifest counts {man.get('studio_calls')} studio calls, attempts.jsonl logs {calls}")
    seqs = [a.get("seq") for a in attempts]
    if seqs != list(range(1, len(seqs) + 1)):
        add("D7", "attempts.jsonl sequence is not 1..n (a logged line is missing or out of order)")
    if declared("predictions", "D8") and declared("invariances", "D8"):  # D8 impossible predicted direction
        for p in dec["predictions"]:
            if p.get("direction") in ("increase", "decrease") and \
                    p.get("manipulation") in (dec["invariances"].get(p.get("metric")) or []):
                add("D8", f"{p.get('metric')} predicted to {p.get('direction')} under {p.get('manipulation')}, "
                          f"declared invariant under it")
    if declared("parameters", "D9"):  # D9 set value differs from effective value
        eff = ach.get("effective_parameters") if isinstance(ach.get("effective_parameters"), dict) else {}
        for k, v in sorted(dec["parameters"].items()):
            if k not in eff:
                add("D9", f"parameter {k} set {v!r}, effective value not reported")
            elif eff[k] != v:
                add("D9", f"parameter {k} set {v!r}, effective {eff[k]!r}")
    if declared("registration", "D10"):  # D10 external registration claimed without a record
        reg = dec["registration"] if isinstance(dec["registration"], dict) else {}
        if reg.get("kind") != "internal" and not reg.get("record"):
            add("D10", f"registration kind {reg.get('kind')!r} without a record")
    if declared("exclusion_rules", "X2"):  # X2 exclusions outside the declared rules
        reasons = {}
        for a in attempts:
            if a.get("kind") == "exclusion" and a.get("reason") not in dec["exclusion_rules"]:
                reasons[str(a.get("reason"))] = reasons.get(str(a.get("reason")), 0) + 1
        for r, k in sorted(reasons.items()):
            add("X2", f"{k} exclusion(s) with reason {r!r} not among the declared rules")
    allowed = set(entry.get("methods") or []) | {entry.get("fallback")}  # X3 methods called but not declared
    for m in sorted({a.get("method") for a in attempts if a.get("kind") == "stats"} - allowed, key=str):
        add("X3", f"statistics method {m} called, entry declares {', '.join(entry.get('methods') or []) or 'none'} "
                  f"(fallback {entry.get('fallback') or 'none'})")
    computed = set(ach.get("metrics") or [])  # X4 declared metrics not computed
    if declared("primary_metric", "X4") and primary.get("metric") != dec["primary_metric"]:
        add("X4", f"primary metric {dec['primary_metric']!r} declared, result reports {primary.get('metric')!r}")
    for m in (dec.get("secondary_metrics") or []):
        if m not in computed:
            add("X4", f"secondary metric {m!r} declared, not computed")
    if declared("max_units", "X5"):  # X5 stopping rule exceeded
        total = sum(v for v in got.values() if is_number(v))
        if is_number(dec["max_units"]) and total > dec["max_units"]:
            add("X5", f"{total} units run, stopping rule allows {dec['max_units']}")
    if declared("seeds", "X6") and list(dec["seeds"]) != list(man.get("seeds") or []):  # X6 seeds differ
        add("X6", f"declared seeds {dec['seeds']}, run used {man.get('seeds')}")
    found.sort(key=lambda f: (f["class"][0] != "D", int(f["class"][1:]), f["detail"]))
    return found, not_declared, not_checked


def deviation_report(inp) -> dict:
    """The deviation report (midigenesis.r6.deviations.v1) of one run."""
    found, not_declared, not_checked = deviation_findings(inp)
    man, res = inp.get("manifest") or {}, inp.get("result") or {}
    return {"schema": "midigenesis.r6.deviations.v1", "entry": man.get("entry"), "entry_sha256": man.get("entry_sha256"),
            "outcome": res.get("outcome"), "findings": found,
            "counts": {s: sum(f["severity"] == s for f in found) for s in ("major", "minor")},
            "not_declared": not_declared, "not_checked": not_checked, "registry": registry_statement(man)}


def run_inputs(run_dir: Path, root: Path, manifest=None) -> dict:
    """What the report compares, read from a run folder; OSError when the folder has no readable manifest."""
    man = manifest if manifest is not None else read_json(run_dir / "manifest.json")
    if not isinstance(man, dict):
        raise OSError(f"{run_dir.name}: manifest.json missing or not JSON")
    attempts, missing = [], []
    result = read_json(run_dir / "result.json")
    if not isinstance(result, dict):
        missing.append("result.json")
    if not (run_dir / "attempts.jsonl").is_file():
        missing.append("attempts.jsonl")
    else:
        for line in (run_dir / "attempts.jsonl").read_bytes().decode("utf-8", "replace").splitlines():
            try:
                rec = json.loads(line) if line.strip() else None
            except ValueError:
                rec = None  # an unreadable line shows up as a sequence gap (D7)
            if isinstance(rec, dict):
                attempts.append(rec)
    eid = str(man.get("entry") or "")
    folder = f"scripts/experiments/e{eid[1:].zfill(2)}"
    declared = read_json(root / folder / DECLARED) if eid else None
    committed = git(root, "log", "-1", "--format=%cI", "--", folder) if eid else None
    return {"entry": {"methods": man.get("methods") or [], "fallback": man.get("fallback")},
            "declared": declared if isinstance(declared, dict) else None, "manifest": man, "attempts": attempts,
            "result": result if isinstance(result, dict) else {}, "missing": missing,
            "analysis_committed_utc": (committed or "").strip() or None}


def render_section(report) -> str:
    lines = [SECTION_BEGIN, "## Generated deviation report", "", report["registry"], ""]
    lines += [f"- {f['class']} ({f['severity']}) {f['name']}: {f['detail']}" for f in report["findings"]] or ["none"]
    if report["not_declared"]:
        lines += ["", "Not declared (not checked): " + "; ".join(report["not_declared"])]
    if report["not_checked"]:
        lines += ["", "Not checked: " + "; ".join(report["not_checked"])]
    return "\n".join(lines + [SECTION_END])


def merge_section(text: str, section: str) -> str:
    """Replace the generated section (or append it); every other character of the file is kept."""
    b, e = text.find(SECTION_BEGIN), text.find(SECTION_END)
    if b >= 0 and e > b:
        return text[:b] + section + text[e + len(SECTION_END):]
    sep = "" if not text or text.endswith("\n\n") else ("\n" if text.endswith("\n") else "\n\n")
    return text + sep + section + "\n"


def render_summary(reports) -> str:
    lines = ["# Round 6 deviation summary", "",
             f"Registry: internal. Every entry is frozen by sha256 in {freeze.FROZEN} of this repository and run from "
             "a recorded commit and start time (the statement per entry is in its deviations.md); no third-party "
             "registry was used.", "", "| Entry | Outcome | Major | Minor | Classes |", "|---|---|---|---|---|"]
    for r in sorted(reports, key=lambda r: (len(str(r["entry"])), str(r["entry"]))):
        classes = ", ".join(sorted({f["class"] for f in r["findings"]}, key=lambda c: (c[0] != "D", int(c[1:]))))
        lines.append(f"| {r['entry']} | {r['outcome']} | {r['counts']['major']} | {r['counts']['minor']} | "
                     f"{classes or 'none'} |")
    return "\n".join(lines) + "\n"


def deviation_main(cmd, argv) -> int:
    """`deviations <run_dir> [--write]` and `deviation-summary <run_dir>... [--out FILE]`; exit 0 with or without
    findings, 2 usage, 3 an unreadable run folder."""
    ap = argparse.ArgumentParser(prog=f"run_experiment.py {cmd}")
    ap.add_argument("run_dirs", nargs=1 if cmd == "deviations" else "+")
    ap.add_argument("--root")
    ap.add_argument("--write" if cmd == "deviations" else "--out", **({"action": "store_true"} if cmd == "deviations"
                                                                      else {}))
    try:
        a = ap.parse_args(argv)
    except SystemExit as e:
        return EXIT_OK if e.code == 0 else EXIT_USAGE
    root = Path(a.root).resolve() if a.root else Path(__file__).resolve().parents[2]
    reports = []
    for d in a.run_dirs:
        d = Path(d).resolve()
        try:
            reports.append((d, deviation_report(run_inputs(d, root))))
        except OSError as e:
            print(f"error: {e}", file=sys.stderr)
            return EXIT_IO
    if cmd == "deviations":
        d, rep = reports[0]
        if a.write:
            p = d / "deviations.md"
            old = p.read_bytes().decode("utf-8") if p.is_file() else ""
            p.write_bytes(merge_section(old, render_section(rep)).encode("utf-8"))
        print(json.dumps(rep, indent=2, sort_keys=True))
        return EXIT_OK
    text = render_summary([r for _, r in reports])
    if a.out:
        Path(a.out).write_bytes(text.encode("utf-8"))
    else:
        sys.stdout.write(text)
    return EXIT_OK


# ---------------------------------------------------------------------------------------------------------- run
class Refusal(Exception):
    def __init__(self, code, detail=""):
        super().__init__(code)
        self.reason = f"{code}: {detail}" if detail else code


class Run:
    def __init__(self, a, root, entry, mode, out_dir, seeds, tree):
        self.a, self.root, self.entry, self.mode, self.out_dir = a, root, entry, mode, out_dir
        self.driving_commit, self.driving_clean, self.tree_state = tree
        self.registered = mode == "registered"
        self.started = a.clock or utc_now()
        self.deviations, self.checks, self.provenance = [], [], {}
        self.evidence_source_commit, self.record = None, None
        self.method_gate, self.methods_refused, self.fallback_used = "skipped", [], None
        frozen = freeze.read_frozen(root) or {}
        self.frozen_entry = (frozen.get("entries") or {}).get(entry.id)
        self.rules_want = (frozen.get("claim_table_rules") or {}).get("sha256")
        self.rules_sha256 = freeze.rules_sha256(root)
        self.rules_frozen = self.rules_sha256 is not None and self.rules_want == self.rules_sha256
        fm = root / FIXTURE_MANIFEST
        self.fixture_manifest = read_json(fm)
        self.fixture_manifest_sha256 = sha256_lf(fm) if fm.is_file() else None
        self.fixture_set_sha256 = (self.fixture_manifest or {}).get("set_sha256")
        default_seeds = (self.fixture_manifest or {}).get("run_seeds") or []
        self.seeds = seeds if seeds is not None else list(default_seeds)
        if seeds is not None and self.registered:
            self.deviations.append(f"seeds overridden on the command line: {seeds} (default {default_seeds})")
        self.bin_dirs = {}
        for cfg in CONFIGURATIONS:
            if a.bin_root and (Path(a.bin_root) / cfg).is_dir():
                self.bin_dirs[cfg] = (Path(a.bin_root) / cfg).resolve()
            elif not a.bin_root and a.dev_bin:
                self.bin_dirs[cfg] = Path(a.dev_bin).resolve()
        self.analysis = root / "scripts" / "experiments" / f"e{entry.number.zfill(2)}" / "analysis.py"
        songs = root / SONGS / f"E-{entry.number.zfill(2)}"
        stamp = re.sub(r"[-:]", "", self.started)
        run_dir, n = songs / stamp, 2
        while run_dir.exists():  # never reuse (or clear) an earlier run's folder
            run_dir, n = songs / f"{stamp}-{n}", n + 1
        self.ctx = Context(root, entry, mode, a.mock, self.seeds, out_dir, self.bin_dirs, self.fixture_manifest,
                           run_dir / "songs")

    def step(self, name, status, detail=""):
        self.checks.append({"step": name, "status": status, "detail": detail})
        self.ctx.check(name, status, detail)

    def passed(self, name, detail):
        self.step(name, "pass", detail)

    def fail(self, name, detail, code, reason):
        self.step(name, "fail", detail)
        raise Refusal(code, reason)

    def check_freeze(self):
        e = self.entry
        if e.index_sha256 != e.sha256 or self.frozen_entry != e.sha256:
            self.fail("entry_hash", f"computed {e.sha256}, Index {e.index_sha256}, frozen {self.frozen_entry}",
                      "freeze_mismatch", f"{e.id} computed {e.sha256} registered {e.index_sha256} "
                                         f"frozen {self.frozen_entry}")
        self.passed("entry_hash", e.sha256)
        problems = freeze.registry_problems(self.root)  # MG-709: the registry is frozen beside the entry hashes
        if problems:
            self.fail("multiplicity_registry", "; ".join(problems), "freeze_mismatch", "; ".join(problems))
        self.passed("multiplicity_registry", freeze.read_frozen(self.root)["multiplicity_registry"]["sha256"])

    def check_analysis(self):
        if not self.analysis.is_file():
            self.fail("analysis_module", "missing", "analysis_missing", self.analysis.relative_to(self.root).as_posix())
        self.passed("analysis_module", self.analysis.relative_to(self.root).as_posix())

    def check_rules(self):
        if not self.registered:
            return self.step("claim_table_rules", "skipped", f"dry run (frozen: {self.rules_frozen})")
        if not self.rules_frozen:
            self.fail("claim_table_rules", f"file {self.rules_sha256}, frozen {self.rules_want}", "rules_not_frozen",
                      f"{RULES} sha256 {self.rules_sha256} != frozen {self.rules_want}")
        self.passed("claim_table_rules", self.rules_sha256)

    def check_build(self):
        if not self.registered:  # dry run: describe the binaries, check nothing
            for cfg in self.entry.configurations:
                if cfg in self.bin_dirs:
                    folder, env = self.bin_dirs[cfg], qt_path_env(self.bin_dirs[cfg])
                    self.provenance[cfg] = {"clis": {name: cli_record(exe(folder, name),
                                                                      version_json(exe(folder, name), env)[0])
                                                     for name in STUDIO_CLIS if exe(folder, name).is_file()}}
            detail = "dry run (binaries not checked)" if self.bin_dirs else "dry run without binaries"
            return self.step("evidence_build", "skipped", detail)
        self.record = read_json(self.root / EVIDENCE_BUILD)
        if self.record is None:
            self.fail("evidence_build", "record missing", "wrong_build", f"{EVIDENCE_BUILD} missing")
        self.evidence_source_commit = self.record.get("source_commit")
        ok, reason, self.provenance = check_evidence_build(self.record, Path(self.a.bin_root).resolve(),
                                                           self.entry.configurations)
        if not ok:
            code, _, detail = reason.partition(": ")
            self.fail("evidence_build", reason, code, detail)
        self.passed("evidence_build", f"source commit {self.evidence_source_commit}")

    def check_fixture(self):
        if not self.registered:
            detail = (f"{FIXTURE_MANIFEST} missing (recorded as null)" if self.fixture_manifest is None
                      else f"dry run (set {self.fixture_set_sha256})")
            return self.step("fixture_manifest", "skipped", detail)
        want = (self.record or {}).get("fixture_set_sha256")
        if self.fixture_manifest is None or self.fixture_set_sha256 != want:
            self.fail("fixture_manifest", f"set {self.fixture_set_sha256}, record {want}", "fixture_mismatch",
                      f"fixture set {self.fixture_set_sha256} != evidence build {want}")
        self.passed("fixture_manifest", self.fixture_set_sha256)

    def check_clean(self):
        if not self.registered:
            return self.step("clean_tree", "skipped", f"dry run (clean: {self.driving_clean})")
        if not self.driving_clean:
            self.fail("clean_tree", self.tree_state, "dirty_tree",
                      "the driving tree has uncommitted changes or is not a git tree")
        self.passed("clean_tree", self.driving_commit)

    def check_methods(self):
        e = self.entry
        if not e.confirmatory:
            return self.step("method_gate", "skipped", f"weight {e.weight or '-'} (no inferential primary)")
        self.method_gate = "checked"
        methods = (read_json(self.root / VALIDATED_METHODS) or {})
        methods = methods.get("methods") if isinstance(methods, dict) else None
        methods = methods if isinstance(methods, dict) else {}

        def validated(mid):
            return isinstance(methods.get(mid), dict) and methods[mid].get("status") == "validated"

        refused = self.methods_refused = [m for m in e.methods if not validated(m)]
        if not refused:
            return self.passed("method_gate", ", ".join(e.methods) or "no methods named")
        if self.a.use_fallback and e.fallback and (e.fallback == "descriptive" or validated(e.fallback)):
            self.fallback_used = e.fallback
            self.deviations.append(f"method {', '.join(refused)} refused (not validated in {VALIDATED_METHODS}); "
                                   f"pre-named fallback {e.fallback} used")
            self.passed("method_gate", f"refused {', '.join(refused)}; fallback {e.fallback} used")
            self.ctx.fallback_active, self.ctx.methods_refused = True, refused
            return
        self.fail("method_gate", f"not validated: {', '.join(refused)}", "method_not_validated", ", ".join(refused))

    def check_cluster_counts(self):
        """MG-721: after the analysis of a confirmatory entry, every two-stage cluster bootstrap it computed must have
        at least the validated number of clusters (validated_methods.json, from the coverage simulation)."""
        counts = list(getattr(sys.modules.get("stats"), "CLUSTER_BOOTSTRAPS", [])) + self.ctx.cluster_bootstraps
        if self.method_gate != "checked" or not counts:
            return None
        row = ((read_json(self.root / VALIDATED_METHODS) or {}).get("methods") or {}).get("cluster_bootstrap_ci") or {}
        k = row.get("min_clusters") if row.get("status") == "validated" else None
        if k is None:
            reason = "method_not_validated: cluster_bootstrap_ci"
        elif min(counts) < k:
            reason = f"method_not_validated: cluster_bootstrap_ci below {k} clusters"
        else:
            self.passed("cluster_count", f"{len(counts)} cluster bootstrap(s), smallest {min(counts)} >= {k}")
            return None
        self.step("cluster_count", "fail", f"cluster counts {sorted(set(counts))}, validated minimum {k}")
        self.deviations.append(f"result withheld: {reason} (the analysis drew {min(counts)} clusters)")
        return reason

    def analyze(self):
        spec = importlib.util.spec_from_file_location(f"r6_analysis_e{self.entry.number}", self.analysis)
        mod = importlib.util.module_from_spec(spec)
        sys.path.insert(0, str(self.analysis.parent))  # an analysis may import modules beside it
        getattr(sys.modules.get("stats"), "CALLS", []).clear()
        getattr(sys.modules.get("stats"), "CLUSTER_BOOTSTRAPS", []).clear()  # MG-721 cluster-count gate
        self.ctx.cluster_bootstraps.clear()
        stale = self.out_dir / "raw.json"
        if stale.is_file():  # C13: only the raw table this run writes is listed
            stale.unlink()
        try:
            spec.loader.exec_module(mod)
            self.raw_not_representable = getattr(mod, "RAW_TABLE_NOT_REPRESENTABLE", None)
            notes = getattr(mod, "DEVIATIONS", ())
            if getattr(mod, "EVIDENCE_ENTRY", None):  # Round 7 M1 (B1): the C++ constants table is the one source
                code, env = self.ctx.evidence(["entry", "describe", "--entry", mod.EVIDENCE_ENTRY])
                if code != 0:
                    raise RuntimeError(f"mg_evidence entry describe {mod.EVIDENCE_ENTRY} exit {code}")
                desc = env["result"]
                notes = desc["deviations"]
                raw = desc["constants"].get("RAW_TABLE_NOT_REPRESENTABLE")
                self.raw_not_representable = raw["value"] if raw else None
            # method notes an analysis declares (DEVIATIONS) are written to deviations.md before it runs
            self.deviations += [d for d in notes if d not in self.deviations]
            if self.deviations:
                dev = [f"# Deviations {self.entry.id}", ""] + [f"- {d}" for d in self.deviations]
                self.out_dir.mkdir(parents=True, exist_ok=True)
                (self.out_dir / "deviations.md").write_bytes(("\n".join(dev) + "\n").encode("utf-8"))
            return mod.analyze(self.ctx)
        finally:
            sys.path.remove(str(self.analysis.parent))
            # MG-706: the statistics methods the analysis called (the package logs them), one attempt line each
            for c in list(getattr(sys.modules.get("stats"), "CALLS", [])):
                self.ctx._append({"kind": "stats", "function": c.get("function"), "method": c.get("method")})

    def raw_tables(self):
        """C13 (amendment (h)): the raw table this run wrote for E39, or the analysis's not-representable reason."""
        raw = self.out_dir / "raw.json"
        if raw.is_file():
            return {"raw.json": sha256(raw.read_bytes())}
        why = getattr(self, "raw_not_representable", None)
        return {"not_representable": why} if why else None

    def manifest(self, outcome, exit_code):
        e = self.entry
        first = next(iter(self.provenance.values()), {})
        versions = [c.get("version_json") or {} for cfg in self.provenance.values()
                    for c in (cfg.get("clis") or {}).values()]
        v0 = versions[0] if versions else {}
        return {
            "schema": "midigenesis.r6.run_manifest.v1",
            "entry": e.id, "entry_sha256": e.sha256, "entry_index_sha256": e.index_sha256,
            "mode": self.mode, "mock": bool(self.a.mock), "of_record": self.registered,
            # the key keeps its historical name; it hashes scripts/experiments/** (formerly scripts/r6/**)
            "runner_version": RUNNER_VERSION, "scripts_r6_sha256": scripts_sha256(self.root),
            "driving_commit": self.driving_commit, "driving_clean": self.driving_clean,
            "evidence_source_commit": self.evidence_source_commit if self.registered else v0.get("sourceCommit"),
            "preset": first.get("preset"),
            "compiler": first.get("compiler") or v0.get("compiler"),
            "compiler_flags": {"fp": first.get("fp_mode") or v0.get("fpMode")},
            "build_type": first.get("build_type") or v0.get("buildType"),
            "qt": first.get("qt") if "qt" in first else v0.get("qt"),
            "engine_version": first.get("engine_version") or v0.get("engineVersion"),
            "configurations": self.provenance,
            "binary_sha256": "informational only (never used in a check; MSVC binaries embed paths and timestamps)",
            "seeds": self.seeds,
            "fixture_set_sha256": self.fixture_set_sha256, "fixture_manifest_sha256": self.fixture_manifest_sha256,
            "weight": e.weight, "family": e.family, "moves": e.moves, "methods": e.methods, "fallback": e.fallback,
            "support_rule": e.support_rule, "configurations_declared": e.configurations,
            "method_gate": self.method_gate, "methods_refused": self.methods_refused,
            "fallback_used": self.fallback_used,
            "claim_table_rules_sha256": self.rules_sha256, "claim_table_rules_frozen": self.rules_frozen,
            "checks": self.checks, "studio_calls": self.ctx.calls, "exclusions": self.ctx.exclusions,
            "songs": self.ctx.songs_record(),
            "recorded_inputs": self.ctx.recorded_record(),
            "started_utc": self.started, "ended_utc": self.a.clock or utc_now(),
            "outcome": outcome, "exit_code": exit_code,
            "reuse_key": ["entry_sha256", "evidence_source_commit", "preset", "compiler", "seeds",
                          "fixture_set_sha256", "driving_commit", "scripts_r6_sha256", "runner_version"],
        }

    def finish(self, res, exit_code):
        e, out = self.entry, self.out_dir
        paper_key = {"support": "supported", "null": "null", "contrary": "contrary"}.get(res.get("outcome"))
        res = dict(res, schema="midigenesis.r6.result.v1", entry=e.id, entry_sha256=e.sha256, mode=self.mode,
                   of_record=self.registered, weight=e.weight, family=e.family, moves=e.moves,
                   support_rule=e.support_rule, exclusions=self.ctx.exclusions,
                   paper_consequence=e.paper.get(paper_key) if paper_key else None, margin=e.margin)
        if self.fallback_used:
            res["fallback_used"] = self.fallback_used
        write_json(out / "result.json", res)
        md = render_md(res)
        (out / "result.md").write_bytes(md.encode("utf-8"))
        for v in wording_problems(md):  # MG-708: never silently
            self.deviations.append(f"wording guard: result.md line {v['line']} {v['rule']} ({v['text']})")
        dev = [f"# Deviations {e.id}", ""] + ([f"- {d}" for d in self.deviations] or ["none"])
        if self.ctx.notes:
            dev += ["", "## Notes", ""] + [f"- {n}" for n in self.ctx.notes]
        # MG-706: the generated deviation report (outcome and exit code unchanged)
        man = self.manifest(res["outcome"], exit_code)
        if "overrides" in res:  # Round 7 M1 (MG-930 D5): test-mode overrides are named in the manifest too
            man["overrides"] = res["overrides"]
        if self.raw_tables():
            man["raw_tables"] = self.raw_tables()
        if getattr(self.ctx, "inputs_read", None):  # MG-943 T003: listed only when the analysis read run files
            man["inputs_read"] = self.ctx.inputs_read
        section = render_section(deviation_report(run_inputs(out, self.root, man)))
        (out / "deviations.md").write_bytes(merge_section("\n".join(dev) + "\n", section).encode("utf-8"))
        write_json(out / "manifest.json", man)
        if self.a.evidence_dir:  # copy the run files and record the command
            ev = Path(self.a.evidence_dir).resolve()
            ev.mkdir(parents=True, exist_ok=True)
            for name in RUN_FILES:
                shutil.copyfile(out / name, ev / name)
            write_json(ev / "runner-run.json", {
                "command": "python -I scripts/experiments/run_experiment.py " + " ".join(self.printable_argv()),
                "exit_code": exit_code, "outcome": res["outcome"],
                "files_sha256": {name: sha256((ev / name).read_bytes()) for name in RUN_FILES},
                "revision": self.driving_commit})
        reason = f": {res['reason']}" if res.get("reason") and res["outcome"] in ("not_run", "not_estimable") else ""
        print(f"outcome: {res['outcome']}{reason}")
        return exit_code

    def printable_argv(self):
        a = self.a
        out = [self.entry.id]
        for flag, val in (("--bin-root", a.bin_root), ("--dev-bin", a.dev_bin)):
            if val:
                out += [flag, self.ctx.rel(val)]
        if a.seeds:
            out += ["--seeds", a.seeds]
        out += [flag for flag, on in (("--dry-run", a.dry_run), ("--mock", a.mock), ("--use-fallback", a.use_fallback))
                if on]
        return out

    def execute(self):
        try:
            for check in (self.check_freeze, self.check_analysis, self.check_rules, self.check_build,
                          self.check_fixture, self.check_clean, self.check_methods):
                check()
        except Refusal as r:
            return self.finish({"outcome": "not_run", "reason": r.reason}, EXIT_REFUSED)
        try:
            res = self.analyze()
        except Exception as ex:  # an analysis crash is recorded as a refusal with its type
            self.deviations.append("analysis raised " + type(ex).__name__ + ": " +
                                   traceback.format_exception_only(type(ex), ex)[-1].strip())
            return self.finish({"outcome": "not_run", "reason": f"analysis_error: {type(ex).__name__}"}, EXIT_REFUSED)
        refused = self.check_cluster_counts()
        if refused:
            return self.finish({"outcome": "not_run", "reason": refused}, EXIT_REFUSED)
        problems = validate(res, self.entry, freeze.read_registry(self.root))
        if self.registered and isinstance(res, dict) and "overrides" in res:  # MG-930 D5
            problems.append("a registered result carries test overrides")
        if problems:
            for p in problems:
                print(f"error: invalid analysis result: {p}", file=sys.stderr)
            self.deviations.append("analysis result rejected: " + "; ".join(problems))
            return self.finish({"outcome": "not_run", "reason": "invalid_result: " + "; ".join(problems)},
                               EXIT_VALIDATION)
        return self.finish(res, EXIT_REFUSED if res["outcome"] == "not_run" else EXIT_OK)


def ctx_rel(root: Path, p: Path) -> str:
    try:
        return p.relative_to(root).as_posix()
    except ValueError:
        return p.name


def utc_now():
    return datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")


ENTRY_RUN_SCHEMA = "mg.r6.experiment.run/1"
LOCKED = (("prereg_sha256", "prereg.md"), ("run_sha256", "run.py"), ("fixtures_sha256", "fixtures.json"))


def entry_main(argv) -> int:
    """MG-752: `--entry docs/lab/experiments/<name>/prereg.md [--bin DIR] [--root DIR]` runs a frozen research
    experiment: the three sha256 in prereg.lock.json (written by `studio.py op freeze`) must still match, as an E-NN
    entry hash must (refusal freeze_mismatch, exit 7, nothing run); then `python -I run.py [--bin DIR]` runs once in
    the experiment folder and results/run.json records the lock, the exit and the outcome."""
    ap = argparse.ArgumentParser(prog="run_experiment.py --entry")
    for opt in ("--entry", "--bin", "--root"):
        ap.add_argument(opt)
    try:
        a = ap.parse_args(argv)
    except SystemExit as e:
        return EXIT_OK if e.code == 0 else EXIT_USAGE
    root = Path(a.root).resolve() if a.root else Path(__file__).resolve().parents[2]
    prereg = (root / a.entry).resolve()
    folder = prereg.parent
    if prereg.name != "prereg.md" or folder.parent != (root / "docs/lab/experiments").resolve() or not prereg.is_file():
        print("error: --entry names docs/lab/experiments/<name>/prereg.md", file=sys.stderr)
        return EXIT_USAGE
    lock = read_json(folder / "prereg.lock.json")
    if not isinstance(lock, dict):
        print(f"error: not_frozen: {folder.name} has no prereg.lock.json (run studio.py op freeze first)", file=sys.stderr)
        return EXIT_REFUSED
    changed = [name for key, name in LOCKED if not (folder / name).is_file() or sha256_path(folder / name) != lock.get(key)]
    if changed:
        print(f"error: freeze_mismatch: {', '.join(changed)} changed after freeze; a frozen entry never changes",
              file=sys.stderr)
        return EXIT_REFUSED
    for fx in (read_json(folder / "fixtures.json") or {}).get("fixtures", []):
        if not (root / fx["path"]).is_file() or sha256_path(root / fx["path"]) != fx.get("sha256"):
            print(f"error: fixture_mismatch: {fx['path']} differs from its frozen sha256", file=sys.stderr)
            return EXIT_REFUSED
    cmd = [sys.executable, "-I", str(folder / "run.py")] + (["--bin", str(Path(a.bin).resolve())] if a.bin else [])
    proc = subprocess.run(cmd, cwd=str(folder), timeout=3600)
    (folder / "results").mkdir(exist_ok=True)
    write_json(folder / "results" / "run.json", {"schema": ENTRY_RUN_SCHEMA, "name": folder.name, "lock": lock,
                                                 "exit": proc.returncode,
                                                 "outcome": "completed" if proc.returncode == 0 else "failed"})
    return EXIT_OK if proc.returncode == 0 else EXIT_VALIDATION


# ------------------------------------------------------------------------------------- analysis step (MG-951, Round 7)
# `mg_evidence run --entry Exx` runs the checks, the result check and the finish in C++ and starts this step for the
# analysis only: `run_experiment.py analysis-step --state RUN_OUT/.mg-run/state.json`. The analysis gets a
# ForwardingContext: the Context's attributes, and methods that hand each call to `mg_evidence run step <kind>` (which
# writes the attempt line, the recorded file and the kept songs) and raise RuntimeError/ValueError as Context does.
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


def main(argv) -> int:
    sys.modules.setdefault("run_experiment", sys.modules[__name__])  # MG-909: analyses import the running module
    if argv and argv[0] == "analysis-step":
        return analysis_step(argv[1:])
    if argv and argv[0] in ("deviations", "deviation-summary"):
        return deviation_main(argv[0], argv[1:])
    if "--entry" in argv:
        return entry_main(argv)
    ap = argparse.ArgumentParser(prog="run_experiment.py")
    ap.add_argument("entry")
    for opt in ("--bin-root", "--dev-bin", "--dry-run", "--mock", "--use-fallback", "--seeds", "--out",
                "--evidence-dir", "--root", "--clock"):
        if opt in ("--dry-run", "--mock", "--use-fallback"):
            ap.add_argument(opt, action="store_true")
        else:
            ap.add_argument(opt)
    try:
        a = ap.parse_args(argv)
    except SystemExit as e:
        return EXIT_OK if e.code == 0 else EXIT_USAGE
    root = Path(a.root).resolve() if a.root else Path(__file__).resolve().parents[2]
    eid = a.entry.upper()
    if not freeze.ENTRY_ID.match(eid):
        print(f"error: entry id {a.entry!r} is not of the form Exx", file=sys.stderr)
        return EXIT_USAGE
    if a.bin_root and a.dev_bin:
        print("error: --bin-root and --dev-bin exclude each other", file=sys.stderr)
        return EXIT_USAGE
    seeds = None
    if a.seeds:
        try:
            seeds = [int(s) for s in a.seeds.split(",") if s.strip()]
        except ValueError:
            print("error: --seeds takes a comma-separated list of integers", file=sys.stderr)
            return EXIT_USAGE
    mode = "registered" if (a.bin_root and not a.dry_run and not a.mock) else "dry"
    try:
        entries, _ = freeze.load(root)
    except OSError as e:
        print(f"error: cannot read {EXPERIMENTS}: {e}", file=sys.stderr)
        return EXIT_IO
    entry = entries.get(eid)
    if entry is None:
        print(f"error: entry {eid} is not registered in {EXPERIMENTS}", file=sys.stderr)
        return EXIT_USAGE
    nn = entry.number.zfill(2)
    # read the driving tree's state before writing anything (a registered result folder lives in it)
    head, status = git(root, "rev-parse", "HEAD"), git(root, "status", "--porcelain")
    tree = (head.strip() if head else None, status is not None and status.strip() == "",
            "not a git tree" if status is None else ("uncommitted changes" if status.strip() else "clean"))
    if mode == "registered":
        # MG-786: a pipeline re-run names its own --out folder, so a committed result is never overwritten
        out_dir = Path(a.out).resolve() if a.out else root / RESULTS / f"E-{nn}"
        if (out_dir / "result.json").is_file():
            print(f"error: a recorded result exists in {ctx_rel(root, out_dir)}; a recorded outcome is never re-run",
                  file=sys.stderr)
            return EXIT_REFUSED
    else:
        out_dir = Path(a.out).resolve() if a.out else root / DRY_RESULTS / f"E-{nn}"
    try:
        out_dir.mkdir(parents=True, exist_ok=True)
        for name in RUN_FILES:
            if (out_dir / name).exists():
                (out_dir / name).unlink()
    except OSError as e:
        print(f"error: output folder not writable: {e}", file=sys.stderr)
        return EXIT_IO
    return Run(a, root, entry, mode, out_dir, seeds, tree).execute()


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
