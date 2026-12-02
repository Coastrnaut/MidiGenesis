#!/usr/bin/env python3
"""MG-297 offline probe: proves a program and its child processes open no network connection (standard library only).

Usage:
  python -I scripts/offline_probe.py selftest
  python -I scripts/offline_probe.py watch [--allow-loopback|--deny-loopback] [--expect-exit N] [--timeout S] -- CMD...
  python -I scripts/offline_probe.py smoke --origin build-tree --cli EXE --mcp EXE --studio EXE [--qt-bin DIR] --out JSON
  python -I scripts/offline_probe.py smoke --package-zip ZIP --mcp EXE --qt-bin DIR --out JSON
  python -I scripts/offline_probe.py pre-acceptance --studio EXE [--qt-bin DIR] [--out JSON]   (MG-585)

MG-585 (owner amendment 2026-12-01): the studio offers AI generation first. The `smoke` command still proves the
offline paths stay offline; `pre-acceptance` proves the launched studio opens no outbound connection while the AI
offer is pending (not accepted).

Observer: while the command runs, the Windows IP Helper tables (GetExtendedTcpTable for IPv4 and IPv6 with
TCP_TABLE_OWNER_PID_ALL, GetExtendedUdpTable with UDP_TABLE_OWNER_PID; layouts from the Windows SDK headers
tcpmib.h/udpmib.h/iprtrmib.h) are sampled every 5 ms and every row owned by the process or one of its descendants
is recorded. A non-loopback remote endpoint, a listener on a non-loopback address or a UDP socket bound to a
non-loopback address is a violation. No administrator rights, firewall rules or drivers are used.

Blocking: the standard proxy variables point at a local sink that counts and refuses every connection, and
inherited provider-key/proxy variables are stripped from the child environment (the report keeps only their count;
names can describe the operator's environment and values are never read out).

Limit: a connection opened and closed entirely between two samples outside the proxy path can be missed; the
sampling rate and the proxy sink reduce, but do not remove, that blind spot.

Exit codes: 0 clean, 1 violation/failed check, 2 observer unavailable or usage error.
"""
from __future__ import annotations

import argparse
import ctypes
import ipaddress
import json
import os
import socket
import struct
import subprocess
import sys
import tempfile
import threading
import time
import zipfile
from ctypes import wintypes
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SAMPLE_PERIOD_S = 0.005
PID_REFRESH_EVERY = 10  # samples between descendant-process refreshes

AF_INET, AF_INET6 = 2, 23
TCP_TABLE_OWNER_PID_ALL = 5  # iprtrmib.h TCP_TABLE_CLASS
UDP_TABLE_OWNER_PID = 1      # iprtrmib.h UDP_TABLE_CLASS
ERROR_INSUFFICIENT_BUFFER = 122
TCP_STATES = {1: "CLOSED", 2: "LISTEN", 3: "SYN_SENT", 4: "SYN_RCVD", 5: "ESTABLISHED", 6: "FIN_WAIT1",
              7: "FIN_WAIT2", 8: "CLOSE_WAIT", 9: "CLOSING", 10: "LAST_ACK", 11: "TIME_WAIT", 12: "DELETE_TCB"}
# Variable-name fragments stripped from smoke children (provider credentials, tokens, proxies).
SCRUB_FRAGMENTS = ("API_KEY", "ANTHROPIC", "OPENAI", "LMSTUDIO", "TOKEN", "SECRET", "PROXY", "CLAUDE")
PROXY_NAMES = ("HTTP_PROXY", "HTTPS_PROXY", "ALL_PROXY", "http_proxy", "https_proxy", "all_proxy")


class TablesUnavailable(RuntimeError):
    """The connection tables could not be read; never treated as a clean result."""


# ---------------------------------------------------------------- classification
def _is_loopback(addr: str) -> bool:
    ip = ipaddress.ip_address(addr)
    if isinstance(ip, ipaddress.IPv6Address) and ip.ipv4_mapped is not None:
        ip = ip.ipv4_mapped
    return ip.is_loopback


def classify(proto: str, state: str, local: str, remote: str) -> str:
    """loopback | external | listener-external | udp-external (see module docstring)."""
    if proto.startswith("udp"):
        return "loopback" if _is_loopback(local) else "udp-external"
    if state == "LISTEN":
        return "loopback" if _is_loopback(local) else "listener-external"
    return "loopback" if _is_loopback(remote) else "external"


# ---------------------------------------------------------------- Win32 tables
class _Tables:
    def __init__(self):
        if os.name != "nt":
            raise TablesUnavailable("the observer needs Windows (IP Helper API)")
        try:
            self.iphlp = ctypes.WinDLL("iphlpapi.dll")
            self.k32 = ctypes.WinDLL("kernel32.dll", use_last_error=True)
        except OSError as e:
            raise TablesUnavailable(f"cannot load iphlpapi/kernel32: {e}") from e
        for fn in (self.iphlp.GetExtendedTcpTable, self.iphlp.GetExtendedUdpTable):
            fn.restype = wintypes.DWORD
            fn.argtypes = [ctypes.c_void_p, ctypes.POINTER(wintypes.DWORD), wintypes.BOOL, wintypes.ULONG,
                           ctypes.c_int, wintypes.ULONG]
        self.bufs = {}

    def _raw(self, fn, af, cls):
        key = (fn.__name__, af)
        size = wintypes.DWORD(len(self.bufs.get(key, b"")) or 65536)
        for _ in range(8):
            buf = self.bufs.get(key)
            if buf is None or len(buf) < size.value:
                buf = ctypes.create_string_buffer(size.value)
                self.bufs[key] = buf
            size = wintypes.DWORD(len(buf))
            rc = fn(buf, ctypes.byref(size), False, af, cls, 0)
            if rc == 0:
                return buf.raw[:size.value]
            if rc != ERROR_INSUFFICIENT_BUFFER:
                raise TablesUnavailable(f"IP Helper call failed with {rc} (af={af}, class={cls})")
            size = wintypes.DWORD(size.value + 4096)
        raise TablesUnavailable("connection table kept growing")

    def rows(self):
        """Yields (proto, pid, state, local, lport, remote, rport) for every TCP/UDP row on the machine."""
        port = lambda v: socket.ntohs(v & 0xFFFF)  # noqa: E731 (network byte order in the low 16 bits)
        ip4 = lambda v: socket.inet_ntop(socket.AF_INET, struct.pack("<I", v))  # noqa: E731
        ip6 = lambda b: str(ipaddress.IPv6Address(b))  # noqa: E731
        raw = self._raw(self.iphlp.GetExtendedTcpTable, AF_INET, TCP_TABLE_OWNER_PID_ALL)
        n = struct.unpack_from("<I", raw, 0)[0]
        for i in range(n):  # MIB_TCPROW_OWNER_PID: state, laddr, lport, raddr, rport, pid
            st, la, lp, ra, rp, pid = struct.unpack_from("<6I", raw, 4 + i * 24)
            yield "tcp4", pid, TCP_STATES.get(st, str(st)), ip4(la), port(lp), ip4(ra), port(rp)
        raw = self._raw(self.iphlp.GetExtendedTcpTable, AF_INET6, TCP_TABLE_OWNER_PID_ALL)
        n = struct.unpack_from("<I", raw, 0)[0]
        for i in range(n):  # MIB_TCP6ROW_OWNER_PID: laddr[16], lscope, lport, raddr[16], rscope, rport, state, pid
            la, _ls, lp, ra, _rs, rp, st, pid = struct.unpack_from("<16sII16sIIII", raw, 4 + i * 56)
            yield "tcp6", pid, TCP_STATES.get(st, str(st)), ip6(la), port(lp), ip6(ra), port(rp)
        raw = self._raw(self.iphlp.GetExtendedUdpTable, AF_INET, UDP_TABLE_OWNER_PID)
        n = struct.unpack_from("<I", raw, 0)[0]
        for i in range(n):  # MIB_UDPROW_OWNER_PID: laddr, lport, pid
            la, lp, pid = struct.unpack_from("<3I", raw, 4 + i * 12)
            yield "udp4", pid, "", ip4(la), port(lp), "", 0
        raw = self._raw(self.iphlp.GetExtendedUdpTable, AF_INET6, UDP_TABLE_OWNER_PID)
        n = struct.unpack_from("<I", raw, 0)[0]
        for i in range(n):  # MIB_UDP6ROW_OWNER_PID: laddr[16], lscope, lport, pid
            la, _ls, lp, pid = struct.unpack_from("<16sIII", raw, 4 + i * 28)
            yield "udp6", pid, "", ip6(la), port(lp), "", 0

    def descendants(self, root_pid: int) -> set[int]:
        """root_pid plus every live descendant (Toolhelp32 process snapshot)."""

        class PROCESSENTRY32W(ctypes.Structure):
            _fields_ = [("dwSize", wintypes.DWORD), ("cntUsage", wintypes.DWORD), ("th32ProcessID", wintypes.DWORD),
                        ("th32DefaultHeapID", ctypes.c_size_t), ("th32ModuleID", wintypes.DWORD),
                        ("cntThreads", wintypes.DWORD), ("th32ParentProcessID", wintypes.DWORD),
                        ("pcPriClassBase", ctypes.c_long), ("dwFlags", wintypes.DWORD), ("szExeFile", ctypes.c_wchar * 260)]

        k = self.k32
        k.CreateToolhelp32Snapshot.restype = wintypes.HANDLE
        k.CreateToolhelp32Snapshot.argtypes = [wintypes.DWORD, wintypes.DWORD]
        k.Process32FirstW.argtypes = k.Process32NextW.argtypes = [wintypes.HANDLE, ctypes.POINTER(PROCESSENTRY32W)]
        k.CloseHandle.argtypes = [wintypes.HANDLE]
        snap = k.CreateToolhelp32Snapshot(0x2, 0)  # TH32CS_SNAPPROCESS
        if snap in (None, wintypes.HANDLE(-1).value):
            return {root_pid}
        parent = {}
        try:
            e = PROCESSENTRY32W()
            e.dwSize = ctypes.sizeof(e)
            ok = k.Process32FirstW(snap, ctypes.byref(e))
            while ok:
                parent[e.th32ProcessID] = e.th32ParentProcessID
                ok = k.Process32NextW(snap, ctypes.byref(e))
        finally:
            k.CloseHandle(snap)
        # Windows does not reparent orphans: an unrelated older process can carry a parent id that has since been
        # reused for the watched program. A child is only accepted if it was created after its claimed parent.
        created = {}

        def ctime(p):
            if p not in created:
                created[p] = self._creation_time(p)
            return created[p]

        found, grew = {root_pid}, True
        while grew:
            grew = False
            for pid, ppid in parent.items():
                if ppid in found and pid not in found and pid != ppid:
                    c, pc = ctime(pid), ctime(ppid)
                    if c is not None and pc is not None and c < pc:
                        continue  # stale parent id (older process): not a descendant
                    found.add(pid)
                    grew = True
        return found

    def _creation_time(self, pid: int):
        """Process creation time as a FILETIME integer, or None when the process cannot be opened."""
        k = self.k32
        k.OpenProcess.restype = wintypes.HANDLE
        k.OpenProcess.argtypes = [wintypes.DWORD, wintypes.BOOL, wintypes.DWORD]
        k.GetProcessTimes.argtypes = [wintypes.HANDLE] + [ctypes.POINTER(wintypes.FILETIME)] * 4
        h = k.OpenProcess(0x1000, False, pid)  # PROCESS_QUERY_LIMITED_INFORMATION
        if not h:
            return None
        try:
            t = [wintypes.FILETIME() for _ in range(4)]
            if not k.GetProcessTimes(h, *[ctypes.byref(x) for x in t]):
                return None
            return (t[0].dwHighDateTime << 32) | t[0].dwLowDateTime
        finally:
            k.CloseHandle(h)


# ---------------------------------------------------------------- watcher
def watch(argv, *, allow_loopback=True, expect_exit=0, timeout=120.0, env=None, cwd=None, input_bytes=None) -> dict:
    """Runs argv under the observer; returns the smoke record (see data-model.md)."""
    tables = _Tables()
    list(tables.rows())  # fail early (TablesUnavailable) before starting the program
    t0 = time.monotonic()
    proc = subprocess.Popen(argv, env=env, cwd=cwd, stdin=subprocess.PIPE if input_bytes is not None else subprocess.DEVNULL,
                            stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    seen: dict[tuple, dict] = {}
    pids = {proc.pid}
    state = {"samples": 0, "error": None}
    stop = threading.Event()

    def sampler():
        i = 0
        while not stop.is_set():
            try:
                if i % PID_REFRESH_EVERY == 0:
                    pids.update(tables.descendants(proc.pid))
                for proto, pid, st, la, lp, ra, rp in tables.rows():
                    if pid in pids:
                        key = (proto, pid, la, lp, ra, rp)
                        if key not in seen:
                            seen[key] = {"proto": proto, "pid": pid, "state": st, "local": f"{la}:{lp}",
                                         "remote": f"{ra}:{rp}" if ra else "", "class": classify(proto, st, la, ra)}
                state["samples"] += 1
            except TablesUnavailable as e:
                state["error"] = str(e)
                return
            i += 1
            stop.wait(SAMPLE_PERIOD_S)

    th = threading.Thread(target=sampler, daemon=True)
    th.start()
    timed_out = False
    try:
        out, err = proc.communicate(input=input_bytes, timeout=timeout)
    except subprocess.TimeoutExpired:
        timed_out = True
        proc.kill()
        out, err = proc.communicate()
    stop.set()
    th.join(5)
    endpoints = list(seen.values())
    violations = [e for e in endpoints if e["class"] != "loopback" or not allow_loopback]
    ok = (not timed_out and state["error"] is None and state["samples"] > 0 and proc.returncode == expect_exit
          and not violations)
    return {"argv": [Path(argv[0]).name] + list(argv[1:]), "exit_code": proc.returncode, "expected_exit": expect_exit,
            "timed_out": timed_out, "samples": state["samples"], "observer_error": state["error"],
            "pids_seen": len(pids), "endpoints": endpoints, "violations": violations, "allow_loopback": allow_loopback,
            "duration_s": round(time.monotonic() - t0, 3), "ok": ok,
            "stdout_tail": out.decode(errors="replace")[-400:], "stderr_tail": err.decode(errors="replace")[-400:]}


# ---------------------------------------------------------------- blocking
class ProxySink:
    """Loopback TCP listener that counts and immediately closes every connection."""

    def __init__(self):
        self.sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        self.sock.bind(("127.0.0.1", 0))
        self.sock.listen(16)
        self.sock.settimeout(0.1)
        self.port = self.sock.getsockname()[1]
        self.attempts = 0
        self._stop = threading.Event()
        self._th = threading.Thread(target=self._loop, daemon=True)

    def _loop(self):
        while not self._stop.is_set():
            try:
                c, _ = self.sock.accept()
            except OSError:
                continue
            self.attempts += 1
            c.close()

    def wait_idle(self, seconds=0.3):
        time.sleep(seconds)

    def __enter__(self):
        self._th.start()
        return self

    def __exit__(self, *exc):
        self._stop.set()
        self._th.join(2)
        self.sock.close()


def scrub_env(env: dict, proxy_port: int) -> tuple[dict, list[str]]:
    """Returns (child environment, sorted stripped names). Values are never returned or logged."""
    out, stripped = {}, []
    for k, v in env.items():
        if any(f in k.upper() for f in SCRUB_FRAGMENTS):
            stripped.append(k)
        else:
            out[k] = v
    for name in PROXY_NAMES:
        out[name] = f"http://127.0.0.1:{proxy_port}"
    out["NO_PROXY"] = out["no_proxy"] = ""
    return out, sorted(stripped)


# ---------------------------------------------------------------- smoke
def _smoke(a) -> int:
    if a.package_zip:
        with tempfile.TemporaryDirectory(prefix="mg297_pkg_") as extract:
            with zipfile.ZipFile(a.package_zip) as z:
                for n in z.namelist():
                    if n.startswith("/") or ".." in Path(n).parts:
                        print("offline smoke: FAILED (unsafe path in package)")
                        return 1
                z.extractall(extract)
            tops = [p for p in Path(extract).iterdir() if p.is_dir()]
            if len(tops) != 1:
                print("offline smoke: FAILED (package must contain exactly one top-level directory)")
                return 1
            bin_dir = tops[0] / "bin"
            a.origin, a.cli, a.studio = "package", str(bin_dir / "midigenesis.exe"), str(bin_dir / "midigenesis_studio.exe")
            if (bin_dir / "midigenesis_mcp.exe").is_file():
                a.mcp, a.mcp_origin = str(bin_dir / "midigenesis_mcp.exe"), "package"
            return _smoke_run(a)
    return _smoke_run(a)


def _smoke_run(a) -> int:
    if not (a.cli and a.mcp and a.studio):
        print("offline smoke: FAILED (--cli, --mcp and --studio are required without --package-zip)")
        return 2
    cli, mcp, studio = Path(a.cli).resolve(), Path(a.mcp).resolve(), Path(a.studio).resolve()
    for p in (cli, mcp, studio):
        if not p.is_file():
            print(f"offline smoke: FAILED (missing {p.name})")
            return 1
    sysroot = os.environ.get("SystemRoot", r"C:\Windows")
    qt_bin = Path(a.qt_bin).resolve() if a.qt_bin else None
    commands = []
    with ProxySink() as sink, tempfile.TemporaryDirectory(prefix="mg297_smoke_") as work:
        base, stripped = scrub_env(dict(os.environ), sink.port)
        for k in ("QT_QPA_PLATFORM", "QT_PLUGIN_PATH", "QT_QPA_PLATFORM_PLUGIN_PATH", "QTDIR"):
            base.pop(k, None)
        if a.origin == "package":
            # Same rule as check_package.py --launch: only the package bin directory and the system directories.
            base["PATH"] = os.pathsep.join([str(cli.parent), str(Path(sysroot) / "System32"), sysroot])
        elif qt_bin:
            base["PATH"] = os.pathsep.join([str(qt_bin), str(cli.parent), base.get("PATH", "")])
        studio_env = dict(base, QT_QPA_PLATFORM="offscreen")
        plugin_origin = a.origin
        shipped = [p for d in (studio.parent, studio.parent / "plugins", studio.parent.parent / "plugins")
                   for p in d.glob("platforms/qoffscreen*.dll")]
        if a.origin == "build-tree" and qt_bin:
            studio_env["QT_PLUGIN_PATH"] = str(qt_bin.parent / "plugins")
            plugin_origin = "developer-qt"
        elif not shipped:
            if not qt_bin:
                print("offline smoke: FAILED (package lacks the offscreen platform plugin and --qt-bin was not given)")
                return 1
            studio_env["QT_QPA_PLATFORM_PLUGIN_PATH"] = str(qt_bin.parent / "plugins" / "platforms")
            plugin_origin = "developer-qt"
        w = Path(work)
        plan = [
            ("cli.version", a.origin, [str(cli), "--version"], base, 0),
            ("cli.catalog", a.origin, [str(cli), "catalog"], base, 0),
            ("cli.generate", a.origin, [str(cli), "generate", "--preset", "progressive_trance", "--tempo", "128", "--key", "D:minor",
                                        "--seed", "2026", "--out", str(w / "smoke.mid"), "--project", str(w / "smoke.mgproj")], base, 0),
            ("cli.validate", a.origin, [str(cli), "validate", str(w / "smoke.mid")], base, 0),
            ("cli.export", a.origin, [str(cli), "export", str(w / "smoke.mgproj"), "--dir", str(w), "--name", "Smoke"], base, 0),
            ("mcp.end_to_end", a.mcp_origin, [sys.executable, "-I", str(ROOT / "tests" / "scripts" / "mcp_end_to_end.py"), str(mcp)], base, 0),
            ("studio.smoke_offscreen", a.origin, [str(studio), "--smoke-test"], studio_env, 0),
        ]
        for label, origin, argv, env, expect in plan:
            rec = watch(argv, allow_loopback=True, expect_exit=expect, timeout=a.timeout, env=env, cwd=work)
            rec = {"label": label, "origin": origin, **rec}
            if label.startswith("studio"):
                rec["platform_plugin_origin"] = plugin_origin
            commands.append(rec)
            print(f"[{'ok' if rec['ok'] else 'FAIL'}] {label} exit={rec['exit_code']} samples={rec['samples']} "
                  f"endpoints={len(rec['endpoints'])} violations={len(rec['violations'])}")
            if not rec["ok"]:
                print("  stdout:", rec["stdout_tail"][-200:].strip())
                print("  stderr:", rec["stderr_tail"][-200:].strip())
        sink.wait_idle()
        attempts = sink.attempts
    violations = sum(len(c["violations"]) for c in commands)
    verdict = "offline" if all(c["ok"] for c in commands) and attempts == 0 else "failed"
    report = {"schema": "midigenesis.offline-smoke", "version": 1, "origin": a.origin, "mcp_origin": a.mcp_origin,
              "sample_period_ms": SAMPLE_PERIOD_S * 1000, "proxy_sink_attempts": attempts, "stripped_variable_count": len(stripped),
              "commands": commands, "verdict": verdict,
              "limits": "polling observer: a connection opened and closed between two samples outside the proxy path can be missed"}
    if a.out:
        Path(a.out).parent.mkdir(parents=True, exist_ok=True)
        Path(a.out).write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    if verdict == "offline":
        print(f"offline smoke: OFFLINE ({len(commands)} commands, 0 violations, 0 proxy attempts)")
        return 0
    print(f"offline smoke: FAILED ({len(commands)} commands, {violations} violations, {attempts} proxy attempts)")
    return 1


# ---------------------------------------------------------------- MG-585 pre-acceptance
# Owner amendment 2026-12-01: the studio offers AI generation first, so "offline forever" is no longer the rule.
# What stays provable is "no outbound connection before the person accepts": the studio is launched with the online
# offer pending (`--smoke-offer-pending`, nothing accepted) and must open no non-loopback endpoint and make no proxy
# attempt, while printing the policy state line with contact=refused.
PRE_ACCEPTANCE_FLAG = "--smoke-offer-pending"
STATE_PREFIX = "online-offer:"


def pre_acceptance_verdict(rec: dict, proxy_attempts: int) -> tuple[bool, str]:
    """(passed, reason) for one pre-acceptance watch record; reason is empty when it passed."""
    if rec.get("observer_error"):
        return False, f"observer error: {rec['observer_error']}"
    if rec.get("timed_out"):
        return False, "studio timed out"
    if not rec.get("samples"):
        return False, "observer took no samples"
    if rec.get("exit_code") != 0:
        return False, f"studio exit code {rec.get('exit_code')}"
    if rec.get("violations"):
        return False, f"{len(rec['violations'])} outbound endpoint(s) before acceptance"
    if proxy_attempts:
        return False, f"{proxy_attempts} proxy attempt(s) before acceptance"
    lines = [ln.strip() for ln in str(rec.get("stdout_tail", "")).splitlines() if ln.strip().startswith(STATE_PREFIX)]
    if not lines:
        return False, "online-offer state line missing"
    if "contact=refused" not in lines[-1].split():
        return False, f"policy reports contact not refused: {lines[-1]}"
    return True, ""


def _pre_acceptance(a) -> int:
    studio = Path(a.studio).resolve()
    if not studio.is_file():
        print(f"pre-acceptance: FAILED (missing {studio.name})")
        return 1
    with ProxySink() as sink, tempfile.TemporaryDirectory(prefix="mg585_pre_") as work:
        env, stripped = scrub_env(dict(os.environ), sink.port)
        for k in ("QT_QPA_PLATFORM", "QT_PLUGIN_PATH", "QT_QPA_PLATFORM_PLUGIN_PATH", "QTDIR"):
            env.pop(k, None)
        env["QT_QPA_PLATFORM"] = "offscreen"
        if a.qt_bin:
            qt_bin = Path(a.qt_bin).resolve()
            env["PATH"] = os.pathsep.join([str(qt_bin), str(studio.parent), env.get("PATH", "")])
            env["QT_PLUGIN_PATH"] = str(qt_bin.parent / "plugins")
        # The studio reads the per-user stored offer choice and never writes it in this mode; whatever was stored
        # (undecided, ai, offline), nothing is accepted in this session, so the policy must report contact=refused.
        rec = watch([str(studio), PRE_ACCEPTANCE_FLAG], allow_loopback=True, expect_exit=0, timeout=a.timeout, env=env, cwd=work)
        sink.wait_idle()
        attempts = sink.attempts
    passed, why = pre_acceptance_verdict(rec, attempts)
    report = {"schema": "midigenesis.offline-pre-acceptance", "version": 1, "flag": PRE_ACCEPTANCE_FLAG,
              "sample_period_ms": SAMPLE_PERIOD_S * 1000, "proxy_sink_attempts": attempts,
              "stripped_variable_count": len(stripped), "record": rec, "verdict": "pass" if passed else "failed",
              "reason": why,
              "limits": "polling observer: a connection opened and closed between two samples outside the proxy path can be missed"}
    if a.out:
        Path(a.out).parent.mkdir(parents=True, exist_ok=True)
        Path(a.out).write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    state = [ln for ln in rec["stdout_tail"].splitlines() if ln.startswith(STATE_PREFIX)]
    print(f"studio {PRE_ACCEPTANCE_FLAG}: exit={rec['exit_code']} samples={rec['samples']} endpoints={len(rec['endpoints'])} "
          f"violations={len(rec['violations'])} proxy_attempts={attempts}")
    if state:
        print(state[-1])
    if passed:
        print("pre-acceptance: NO OUTBOUND CONNECTION (offer pending; 0 violations, 0 proxy attempts)")
        return 0
    print(f"pre-acceptance: FAILED ({why})")
    return 1


# ---------------------------------------------------------------- selftest
_SEEDED = ("import socket,time\ns=socket.socket();s.bind(('127.0.0.1',0));s.listen(1)\n"
           "c=socket.create_connection(s.getsockname());a,_=s.accept()\ntime.sleep(0.4)\nc.close();a.close();s.close()\n")


def _selftest() -> int:
    problems = []
    seeded = watch([sys.executable, "-I", "-c", _SEEDED], allow_loopback=False, timeout=30)
    if not seeded["violations"] or seeded["ok"]:
        problems.append(f"seeded loopback connection not detected ({seeded['samples']} samples)")
    quiet = watch([sys.executable, "-I", "-c", "import time; time.sleep(0.3)"], allow_loopback=False, timeout=30)
    if not quiet["ok"] or quiet["endpoints"]:
        problems.append(f"quiet control not clean: {quiet['endpoints']}")
    with ProxySink() as sink:
        socket.create_connection(("127.0.0.1", sink.port), timeout=5).close()
        sink.wait_idle()
        if sink.attempts != 1:
            problems.append(f"proxy sink counted {sink.attempts}, want 1")
    for p in problems:
        print("FAIL:", p)
    if problems:
        print("offline_probe selftest: FAILED")
        return 1
    print(f"offline_probe selftest: OK (seeded detected with {len(seeded['violations'])} violation(s) in "
          f"{seeded['samples']} samples; quiet control {quiet['samples']} samples, 0 endpoints; proxy sink 1/1)")
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    sub = ap.add_subparsers(dest="cmd", required=True)
    sub.add_parser("selftest")
    w = sub.add_parser("watch")
    g = w.add_mutually_exclusive_group()
    g.add_argument("--allow-loopback", dest="allow", action="store_true", default=True)
    g.add_argument("--deny-loopback", dest="allow", action="store_false")
    w.add_argument("--expect-exit", type=int, default=0)
    w.add_argument("--timeout", type=float, default=120.0)
    w.add_argument("command", nargs=argparse.REMAINDER)
    s = sub.add_parser("smoke")
    s.add_argument("--origin", choices=("package", "build-tree"), default="build-tree")
    s.add_argument("--mcp-origin", choices=("package", "build-tree"), default="build-tree")
    s.add_argument("--package-zip", help="extract this CPack ZIP and run its CLI and studio (origin package)")
    s.add_argument("--cli")
    s.add_argument("--mcp", help="MCP server; the package does not ship one today, so the build-tree server is used")
    s.add_argument("--studio")
    s.add_argument("--qt-bin")
    s.add_argument("--timeout", type=float, default=180.0)
    s.add_argument("--out")
    pa = sub.add_parser("pre-acceptance", help="MG-585: launched studio with the AI offer pending opens no outbound connection")
    pa.add_argument("--studio", required=True)
    pa.add_argument("--qt-bin")
    pa.add_argument("--timeout", type=float, default=120.0)
    pa.add_argument("--out")
    a = ap.parse_args()
    try:
        if a.cmd == "selftest":
            return _selftest()
        if a.cmd == "pre-acceptance":
            return _pre_acceptance(a)
        if a.cmd == "smoke":
            return _smoke(a)
        cmd = a.command[1:] if a.command and a.command[0] == "--" else a.command
        if not cmd:
            ap.error("watch needs a command after --")
        rec = watch(cmd, allow_loopback=a.allow, expect_exit=a.expect_exit, timeout=a.timeout)
        print(json.dumps(rec, indent=2))
        return 0 if rec["ok"] else 1
    except TablesUnavailable as e:
        print(f"offline_probe: observer unavailable: {e}")
        return 2


if __name__ == "__main__":
    sys.exit(main())
