"""RP-172: plain timing and traced profile of the slow Python checks (research tool, read-only on the repo).

Usage: python -I docs/lab/eng-support/tools/rp172_run.py [--only NAME[,NAME]] [--mode plain|trace|both] [--jobs 2]

For each check the plain run executes the exact CTest command line from tests/CMakeLists.txt, tests/round3_guides.cmake,
tests/round3_ux.cmake and tests/round5_handoff.cmake (same interpreter flags, same arguments, mg_unittest_parallel.py
wrapper included) and records wall time and exit code. The trace run executes rp172_trace.py on the same script (for
unittest modules: all cases serially in one process) and writes <name>.prof and <name>.trace.json. Processes run at
below-normal priority (BELOW_NORMAL_PRIORITY_CLASS, inherited by children) with at most --jobs at once.
Results go to out/eng-support/rp172/ (gitignored): plain.json (merged per run) and the trace files.

Status 2026-12-05: RP-172 is a finished measurement. The Round 6 C++ tooling work (MG-836..869) ported most of
these checks to `mg_repo_check` or `cmake -P` under unchanged CTest names (map: docs/lab/process/cpp-tooling-renames.md),
so the tool now skips every check whose Python script no longer exists and says which it skipped.
Status 2026-12-07: MG-969 removes tests/scripts/mg_unittest_parallel.py (it had no callers). The PAR
wrapper below is kept as a record of how RP-172 measured; a check whose wrapper or script is gone is skipped.
"""
from __future__ import annotations

import argparse
import ctypes
import json
import os
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

REPO = Path(__file__).resolve().parents[4]
OUT = REPO / "out" / "eng-support" / "rp172"
TRACE = Path(__file__).resolve().parent / "rp172_trace.py"
PAR = "tests/scripts/mg_unittest_parallel.py"
BELOW_NORMAL = 0x00004000

# name -> (script, args, wrapped in mg_unittest_parallel, RP-166 MG-638 seconds or None)
CHECKS: dict[str, tuple[str, list[str], bool, float | None]] = {
    "governance.threat_model": ("scripts/threat_check.py", [], False, 204.1),
    "policy.repo_hygiene": ("tests/cmake/repo_hygiene_test.cmake", [], False, 181.8),
    "governance.architecture": ("scripts/arch_check.py", [], False, 165.0),
    "docs.guide_facts_negative": ("scripts/guide_facts_check.py", ["--self-test"], False, 150.9),
    "docs.guide_developer_architecture": ("scripts/guide_facts_check.py", ["--guide", "developer-architecture"], False, 150.2),
    "docs.guide_privacy_security": ("scripts/guide_facts_check.py", ["--guide", "privacy-security"], False, 149.9),
    "docs.guide_ai_composer": ("scripts/guide_facts_check.py", ["--guide", "ai-composer"], False, 149.9),
    # governance.baseline_negative (139.9 s at RP-166) left the Python set: MG-839 (d953cd02) replaced
    # tests/scripts/test_baseline_check.py with the C++ `mg_ledger baseline`, same CTest names
    "governance.quality_gate": ("scripts/quality_gate.py", ["check"], False, 119.8),
    "governance.ledger_extend_round5_negative": ("tests/scripts/test_ledger_extend_round5.py", [], True, 110.8),
    "governance.ledger_extend_negative": ("tests/scripts/test_ledger_extend.py", [], True, 104.1),
    "governance.quality_gate_negative": ("tests/scripts/test_quality_gate.py", [], True, 88.5),
    "governance.final_reconcile_round3_negative": ("tests/scripts/test_final_reconcile_round3.py", [], True, 76.3),
    "governance.round4_migration_negative": ("tests/scripts/test_round4_migration.py", [], True, 69.4),
    "governance.round2_audit": ("tests/scripts/test_round2_audit.py", [], True, 69.2),
    "governance.final_reconcile_round5_negative": ("tests/scripts/test_final_reconcile_round5.py", [], False, 52.7),
    "governance.final_reconcile_round4_negative": ("tests/scripts/test_final_reconcile_round4.py", [], False, 46.2),
    "governance.final_reconcile_negative": ("tests/scripts/test_final_reconcile.py", [], True, 45.1),
    "governance.round5_migration_negative": ("tests/scripts/test_round5_migration.py", [], True, 41.9),
    # ux.capability_map_negative (38.4 s at RP-166) left the Python set: MG-844 (b58bb606) ported the UX checks
    # to C++ (mg_repo_check), same CTest names
    # governance.owner_scripts left the Python set: MG-865 replaced scripts/owner_scripts_check.py with
    # `mg_repo_check owner-scripts`, same CTest name
}


def is_unittest(script: str) -> bool:
    return script.startswith("tests/scripts/test_")


class _JobAccounting(ctypes.Structure):
    _fields_ = [("TotalUserTime", ctypes.c_int64), ("TotalKernelTime", ctypes.c_int64),
                ("ThisPeriodTotalUserTime", ctypes.c_int64), ("ThisPeriodTotalKernelTime", ctypes.c_int64),
                ("TotalPageFaultCount", ctypes.c_uint32), ("TotalProcesses", ctypes.c_uint32),
                ("ActiveProcesses", ctypes.c_uint32), ("TotalTerminatedProcesses", ctypes.c_uint32)]


def run(cmd: list[str], log: Path, timeout: int = 1500) -> tuple[float, int, float | None, int | None]:
    """Wall seconds, exit code, CPU seconds (user+kernel) of the whole process tree and its process count.

    CPU time is taken from a Windows job object that the child joins right after it starts (its own children join
    automatically), so it is robust against a machine shared with a running gate, unlike wall time."""
    cwd = OUT / "cwd"
    cwd.mkdir(parents=True, exist_ok=True)
    k32 = ctypes.WinDLL("kernel32", use_last_error=True)
    k32.CreateJobObjectW.restype = ctypes.c_void_p
    job = k32.CreateJobObjectW(None, None)
    start = time.perf_counter()
    cpu = nproc = None
    with log.open("w", encoding="utf-8", errors="replace") as fh:
        proc = subprocess.Popen(cmd, cwd=cwd, stdout=fh, stderr=subprocess.STDOUT, creationflags=BELOW_NORMAL)
        if job:
            k32.AssignProcessToJobObject(ctypes.c_void_p(job), ctypes.c_void_p(int(proc._handle)))
        try:
            rc = proc.wait(timeout=timeout)
        except subprocess.TimeoutExpired:
            proc.kill()
            proc.wait()
            rc = -999
    wall = round(time.perf_counter() - start, 2)
    if job:
        info = _JobAccounting()
        if k32.QueryInformationJobObject(ctypes.c_void_p(job), 1, ctypes.byref(info), ctypes.sizeof(info), None):
            cpu = round((info.TotalUserTime + info.TotalKernelTime) / 1e7, 2)
            nproc = info.TotalProcesses
        k32.CloseHandle(ctypes.c_void_p(job))
    return wall, rc, cpu, nproc


def plain(name: str) -> dict:
    script, args, wrapped, _ = CHECKS[name]
    if script.endswith(".cmake"):
        cmd = ["cmake", "-P", str(REPO / script)]
    elif wrapped:
        cmd = [sys.executable, "-I", str(REPO / PAR), str(REPO / script)] + args
    else:
        cmd = [sys.executable, "-I", str(REPO / script)] + args
    wall, rc, cpu, nproc = run(cmd, OUT / f"{name}.plain.log")
    return {"name": name, "wall_s": wall, "exit_code": rc, "cpu_s": cpu, "processes": nproc, "cmd": " ".join(cmd[1:])}


def trace(name: str) -> dict:
    script, args, _, _ = CHECKS[name]
    if script.endswith(".cmake"):
        return {"name": name, "skipped": "cmake -P script: profiled by rp172_hygiene_probe.py"}
    cmd = [sys.executable, "-I", str(TRACE), "--name", name, "--out-dir", str(OUT)]
    if is_unittest(script):
        cmd.append("--unittest")
    cmd += ["--", str(REPO / script)] + args
    wall, rc, cpu, nproc = run(cmd, OUT / f"{name}.trace.log")
    return {"name": name, "wall_s": wall, "exit_code": rc, "cpu_s": cpu, "processes": nproc}


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--only", default="")
    ap.add_argument("--mode", default="both", choices=["plain", "trace", "both"])
    ap.add_argument("--jobs", type=int, default=2)
    ap.add_argument("--results", default="plain.json", help="results file name under out/eng-support/rp172/")
    opts = ap.parse_args()
    names = [n for n in CHECKS if not opts.only or n in opts.only.split(",")]
    gone = [n for n in names if not (REPO / CHECKS[n][0]).exists()]
    if gone:
        print("skipped (script no longer in the repository; ported to C++): " + ", ".join(gone))
    names = [n for n in names if n not in gone]
    OUT.mkdir(parents=True, exist_ok=True)
    jobs = []
    if opts.mode in ("plain", "both"):
        jobs += [("plain", n) for n in names]
    if opts.mode in ("trace", "both"):
        jobs += [("trace", n) for n in names]
    results_path = OUT / opts.results
    results = json.loads(results_path.read_text(encoding="utf-8")) if results_path.exists() else {}

    def go(job):
        kind, n = job
        r = plain(n) if kind == "plain" else trace(n)
        print(kind, json.dumps(r), flush=True)
        return kind, r

    with ThreadPoolExecutor(max_workers=max(1, min(opts.jobs, 2))) as pool:
        for kind, r in pool.map(go, jobs):
            results.setdefault(r["name"], {})[kind] = r
            results[r["name"]]["rp166_s"] = CHECKS[r["name"]][3]
    results_path.write_text(json.dumps(results, indent=1), encoding="utf-8")
    return 0


if __name__ == "__main__":
    sys.exit(main())
