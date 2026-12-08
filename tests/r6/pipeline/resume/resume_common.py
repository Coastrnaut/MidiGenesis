"""MG-789 helpers for the resume tests: start `evidence.py run-all` on a planted root paused at a kill point, kill its
whole process tree (kill_tree: taskkill /F /T on Windows, SIGKILL to the run's own process group elsewhere), resume
it, and read the bundle's content root. Nothing here touches the repository itself; every run folder is called `run`
so content roots compare across parents."""
import json
import os
import signal
import subprocess
import sys
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "orchestrator"))
import pipeline_plant as PP  # noqa: E402,F401  (re-exported for the tests)

KINDS = ("start:", "done:", "atomic:", "bundle:")


def run_args(p, bins, out):
    return ["run-all", "--dev-bin", PP.dev_bin(bins), "--out", str(out)]


def resume(p, bins, out, *extra):
    return p.run("run-all", "--resume", str(out), "--dev-bin", PP.dev_bin(bins), *extra)


def reference(p, bins, parent):
    """An uninterrupted run in <tmp>/<parent>/run; returns (folder, content root, kill point labels in order)."""
    out = p.tmp / parent / "run"
    marker = p.tmp / f"{parent}-points.txt"
    r = p.run(*run_args(p, bins, out), "--test-pause-file", str(marker), "--test-pause-at", "0")
    if r.returncode or (r.doc or {}).get("outcome") != "complete":
        raise SystemExit(f"reference run failed: exit {r.returncode} {r.stdout[-300:]} {r.stderr[-300:]}")
    labels = [ln.split(" ", 1)[1] for ln in marker.read_text(encoding="utf-8").splitlines() if ln and ln[0].isdigit()]
    return out, PP.content_root(out), labels


def killed(p, bins, parent, at, timeout=300):
    """Start a run paused at kill point `at` (1-based), kill its process tree there; returns (folder, label) or
    (folder, None) when the run ended without reaching the point."""
    out = p.tmp / parent / "run"
    marker = p.tmp / f"{parent}-pause.txt"
    cmd = [sys.executable, "-I", str(PP.EVIDENCE), *run_args(p, bins, out), "--root", str(p.root),
           "--test-pause-file", str(marker), "--test-pause-at", str(at)]
    # Off Windows the run gets its own session, so its process group is exactly the tree this test started
    # (fix round F2, MAC-TEST-019 and Linux: there is no taskkill there).
    proc = subprocess.Popen(cmd, cwd=str(p.tmp), stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                            start_new_session=(os.name != "nt"))
    label, end = None, time.monotonic() + timeout
    while time.monotonic() < end:
        if marker.is_file():
            paused = [ln for ln in marker.read_text(encoding="utf-8").splitlines() if ln.startswith("PAUSED ")]
            if paused:
                label = paused[0].split(" ", 2)[2]
                break
        if proc.poll() is not None:
            break
        time.sleep(0.05)
    # Load-robust (chore C8, 2026-12-06): under parallel ctest and build load taskkill itself can fail to start
    # (0xC0000142) or the tree can take long to end; the kill is tried again, at most 3 times, and the wait is 300 s.
    for _ in range(3):
        kill_tree(proc)
        try:
            proc.wait(timeout=300)
            break
        except subprocess.TimeoutExpired:
            continue
    return out, label


def kill_tree(proc):
    """Kill the process tree this test started: taskkill /F /T on Windows, else SIGKILL to its process group."""
    if os.name == "nt":
        subprocess.run(["taskkill", "/F", "/T", "/PID", str(proc.pid)], capture_output=True)
        return
    try:
        os.killpg(proc.pid, signal.SIGKILL)  # the group id is the run's pid (start_new_session)
    except ProcessLookupError:
        pass  # the whole group has already ended


def resume_doc(out):
    p = out / "resume.json"
    return json.loads(p.read_text(encoding="utf-8")) if p.is_file() else {}


def snapshot(out):
    """path -> bytes of every file in a run folder."""
    return {f.relative_to(out).as_posix(): f.read_bytes() for f in out.rglob("*") if f.is_file()}
