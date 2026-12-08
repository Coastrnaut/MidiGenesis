"""Residual Python of research.r6_e15 (MG-981; MG-975 template): the checks of the runner's endpoint poller stay here,
because the code they test is the runner's own Python (scripts/experiments/run_experiment.py poll_process and
bound_rows) and the step list's run_unit, which stay Python (R-runner, contracts/residual-dispositions.md). Every other
old assertion of tests/r6/e15/test_e15.py is in tests/r6/e15/test_e15.cpp. The only sockets opened are a planted
child's loopback ones; nothing connects anywhere.
  python -I tests/r6/e15/residual_e15.py [--evidence MG_EVIDENCE] [--mutate <check id>[,<id>...]]
--mutate (MG-981 T036, mutation runs only, never in CTest; test_e15.cpp passes it on from --residual-mutate) inverts
the verdict of the named checks, so the mutation run can show a residual check is live. Check ids: P-endpoints,
P-interval, P-state, P-cmdlets, P-bound, P-quiet (poller); R-rows, R-raise, R-unit (chore C16 start retry).
The R-* rows of specs/981-mg-981-convert-entry-tests-e10-e60-e14-e15-e26/contracts/residual-dispositions.md kept here
(old tests/r6/e15/test_e15.py lines at cac9854ca; none is a docs/lab/round7/residual-python-baseline.md site):
  RX.poll_process 91, 109, 119, 179 (poller_checks, Ctx.studio); RX.LINUX 66 (Windows form only, amendments/001.md);
  RX.subprocess.run 131, 134, 138 and RX.bound_command 141 (FailingStarts); RX.POLLER_START_TRIES,
  RX.POLLER_RETRY_WAIT_S 153 and RX.bound_rows 158, 162, 167 (start_retry_checks); run_unit 189 (the step list's).
"""
import importlib.util
import os
import subprocess
import sys
import tempfile
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "scripts" / "experiments"))
import run_experiment as RX  # noqa: E402

NAME = "r6_e15_residual"
# Load-robust (chore C8): the child keeps its sockets until its stdin closes (after the cmdlets ran), then lives
# {hold} s more; the timing checks are measured again on a fresh child with a longer hold, up to three tries.
CHILD = """import socket, sys, time
t = socket.socket(socket.AF_INET, socket.SOCK_STREAM); t.bind(("127.0.0.1", 0)); t.listen(1)
u = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); u.bind(("127.0.0.1", 0))
print(t.getsockname()[1], u.getsockname()[1], flush=True)
sys.stdin.read()
time.sleep({hold})
"""
BOUND_CHILD = """import socket, time
t = socket.socket(socket.AF_INET, socket.SOCK_STREAM); t.bind(("127.0.0.1", 0))
print(t.getsockname()[1], flush=True)
time.sleep({hold})
"""
HOLDS = (3.0, 8.0, 20.0)
PS = ("$p={pid}; (@(Get-NetTCPConnection -OwningProcess $p -ErrorAction SilentlyContinue | % LocalPort) -join ',')"
      " + ';' + (@(Get-NetUDPEndpoint -OwningProcess $p -ErrorAction SilentlyContinue | % LocalPort) -join ',')")
failures, checks = [], [0]
MUTATE = set()  # --mutate ids (mutation runs only)


def expect(ok, msg, cid):
    checks[0] += 1
    if cid in MUTATE:
        ok, msg = not ok, f"{msg} (mutated: --mutate {cid})"
    if not ok:
        failures.append(f"{cid}: {msg}")


def poller_checks():
    """US2 (old sites 1-6): the poller sees the planted child's endpoints; the cmdlets agree; a quiet child shows none."""
    cmdlets = {}

    def on_start(pid):  # the cmdlets while the child is alive (it waits on stdin): until both lists show, 20 tries
        for _ in range(20):
            time.sleep(0.5)
            r = subprocess.run(["powershell.exe", "-NoProfile", "-NonInteractive", "-Command", PS.format(pid=pid)],
                               capture_output=True, text=True, timeout=120)
            cmdlets["out"] = r.stdout.strip()
            tcp, _, udp = cmdlets["out"].partition(";")
            if tcp and udp:
                return

    for hold in HOLDS:
        code, out, poll = RX.poll_process([sys.executable, "-I", "-c", CHILD.format(hold=hold)], b"", 120, None,
                                          on_start=on_start)
        if poll["samples"] >= 5 and (poll["achieved_interval_ms"] or 0) < 250:
            break
        print(f"[timing] poller: samples {poll['samples']}, achieved {poll['achieved_interval_ms']} ms; measuring again")
    tcp_port, udp_port = (int(x) for x in out.decode().split())
    eps = {(e["proto"], e["local"]) for e in poll["endpoints"]}
    expect(code == 0 and ("tcp", f"127.0.0.1:{tcp_port}") in eps and ("udp", f"127.0.0.1:{udp_port}") in eps,
           f"SC-001 the poller sees the planted TCP and UDP endpoints: {sorted(eps)} {poll.get('error')}",
           "P-endpoints")
    expect(poll["interval_ms"] == 100 and poll["samples"] >= 5 and (poll["achieved_interval_ms"] or 0) < 250,
           f"100 ms polling holds: samples {poll['samples']}, achieved {poll['achieved_interval_ms']} ms", "P-interval")
    expect(any(e["proto"] == "tcp" and e.get("state") == "listen" for e in poll["endpoints"]), "TCP state recorded",
           "P-state")
    tcp, _, udp = cmdlets.get("out", "").partition(";")
    expect(str(tcp_port) in tcp.split(",") and str(udp_port) in udp.split(","),
           f"the cmdlets list the same ports: {cmdlets.get('out')!r} vs {tcp_port} {udp_port}", "P-cmdlets")
    # A bound-only TCP socket is not in the owner-pid tables; the 1 s -State Bound sweep must report it.
    for hold in HOLDS:
        code, out, poll = RX.poll_process([sys.executable, "-I", "-c", BOUND_CHILD.format(hold=hold)], None, 120, None)
        if poll["bound_sweeps"] >= 2:
            break
        print(f"[timing] Bound sweep: {poll['bound_sweeps']} sweeps in a {hold} s child; measuring again")
    port = int(out.decode().split()[0])
    bound = [e for e in poll["endpoints"] if e.get("state") == "bound"]
    expect(code == 0 and any(e["local"] == f"127.0.0.1:{port}" for e in bound) and poll["bound_sweeps"] >= 2
           and poll["bound_interval_ms"] == 1000,
           f"the Bound sweep sees the planted bound-only socket: {bound} sweeps {poll.get('bound_sweeps')} "
           f"{poll.get('error')}", "P-bound")
    code, _, poll = RX.poll_process([sys.executable, "-I", "-c", "import time; time.sleep(0.5)"], None, 60, None)
    expect(code == 0 and poll["endpoints"] == [] and poll["samples"] >= 2, f"a quiet child owns nothing: {poll}",
           "P-quiet")


class FailingStarts:
    """Chore C16: the next `fails` Bound-sweep starts fail (alternately a start OSError and exit 0xC0000142); every
    other process call goes through unchanged. A Bound-sweep start is matched as the old test matched it: the first
    four argv items of RX.bound_command(0) (powershell.exe -NoProfile -NonInteractive -Command on Windows; MG-981
    T035). `failed` keeps the -Command text of each failed start."""

    def __init__(self, fails):
        self.fails, self.real, self.failed = fails, RX.subprocess.run, []

    def __enter__(self):
        RX.subprocess.run = self.run
        return self

    def __exit__(self, *exc):
        RX.subprocess.run = self.real

    def run(self, cmd, *a, **kw):
        if cmd and cmd[:4] == RX.bound_command(0)[:4] and self.fails > 0:
            self.fails -= 1
            self.failed.append(cmd[-1])
            if self.fails % 2:
                raise OSError("[WinError 1114] planted start failure")
            return subprocess.CompletedProcess(cmd, 0xC0000142, "", "")
        return self.real(cmd, *a, **kw)


def step_list():
    path = ROOT / "scripts" / "experiments" / "e15" / "analysis.py"
    spec = importlib.util.spec_from_file_location("e15_step_list", path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def start_retry_checks():
    """Chore C16 (old sites 7-9): a failed poller start is retried (3 tries) before the measured process is launched;
    the rows equal a run without failures, and three failures in a row leave the poll record with a `poller start`
    error (the analysis reads such a unit as poller_unavailable: test_e15.cpp poll-error case)."""
    tries, wait = RX.POLLER_START_TRIES, RX.POLLER_RETRY_WAIT_S
    child = subprocess.Popen([sys.executable, "-I", "-c", BOUND_CHILD.format(hold=60)], stdout=subprocess.PIPE)
    try:
        port = int(child.stdout.readline().split()[0])
        clean = RX.bound_rows(child.pid, tries, wait)
        for fails in (1, 2):
            retries = []
            with FailingStarts(fails):
                rows = RX.bound_rows(child.pid, tries, wait, retries)
            expect(rows == clean and len(retries) == fails and any(e["local"] == f"127.0.0.1:{port}" for e in rows),
                   f"C16 {fails} failed start(s) then success: same rows {rows == clean}, retries {retries}", "R-rows")
        with FailingStarts(3):
            try:
                RX.bound_rows(child.pid, tries, wait)
                expect(False, "C16 three failed starts raise OSError", "R-raise")
            except OSError as e:
                expect("bound sweep" in str(e), f"C16 three failed starts raise OSError: {e}", "R-raise")
    finally:
        child.kill()
        child.wait()

    class Ctx:  # the step list's run_unit through the real poller on a quiet child
        calls, last_poll = 0, None

        def studio(self, *a, **kw):
            self.calls += 1
            _, _, self.last_poll = RX.poll_process([sys.executable, "-I", "-c", "import time; time.sleep(1)"], None,
                                                   60, None)
            return 0, {"ok": True, "result": {}}

    mod = step_list()
    with tempfile.TemporaryDirectory() as td:
        for fails in (0, 1, 3):
            ctx, steps = Ctx(), {"units": []}
            unit = {"unit": "catalog:info|planted", "outdir": str(Path(td) / f"out-{fails}"), "song": None,
                    "brief": None, "notes": None, "schedule": None, "args": ["info"]}
            with FailingStarts(fails) as fs:
                mod.run_unit(ctx, steps, unit)
            poll = steps["units"][0]["poll"]
            st = poll["poller_start"]
            expect(st["attempts"] == min(fails + 1, tries) and all(f"-OwningProcess {os.getpid()} " in f for f in fs.failed)
                   and st["ready_at"] <= st["launched_at"]
                   and (fails == 3) == poll.get("error", "").startswith("poller start"),
                   f"C16 {fails} failed start(s): attempts {st['attempts']}, the failed starts were the start check "
                   f"before launch, poller ready before the CLI launch ({st['ready_at']:.3f} <= {st['launched_at']:.3f})",
                   "R-unit")


def main(argv) -> int:
    if "--mutate" in argv[:-1]:
        MUTATE.update(x for x in argv[argv.index("--mutate") + 1].split(",") if x)
    if os.name != "nt":  # the poller reads the Windows TCP/UDP owner tables; off Windows mg_evidence_poll is not_supported
        print(f"{NAME}: OK (0 checks; skipped off Windows: the endpoint poller is a Windows owner-table facility)")
        return 0
    poller_checks()
    start_retry_checks()
    for f in failures:
        print("FAIL", f)
    print(f"{NAME}: FAILED {len(failures)}" if failures else f"{NAME}: OK ({checks[0]} checks)")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
