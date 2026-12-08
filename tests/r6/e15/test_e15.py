"""research.r6_e15 (MG-779, R6-048): the E15 canary egress test. User Story 2: the runner's endpoint poller sees a
planted loopback TCP listener and UDP socket (and agrees with Get-NetTCPConnection/Get-NetUDPEndpoint). User Story 1
and 3: the analysis on a simulated studio CLI (planted endpoints and mock categories), then the real E15 entry through
the repository's runner on a planted root with the slot's binaries (a dry run, never of record). The only sockets
opened are the planted child's loopback ones; nothing connects anywhere. macOS and Linux (MAC-TEST-009): the poller
reads lsof, and plain lsof output stands in for the cmdlets (the same tool, so there it checks the parsing only). Linux
(fix round F2): a bound-only TCP socket has no readable address there, so the Bound sweep reports it with an empty local
address and the checks accept that form (bound_seen)."""
import importlib.util
import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
import entry_plant as EP  # noqa: E402

import run_experiment as RX  # noqa: E402  (entry_plant put scripts/experiments on sys.path)

DEV_SONGS, DEV_BRIEFS = 4, 4  # fixed dev-run subset (main()); the run of record uses all 24 of each
RUN_TIMEOUT = 3300  # the runner subprocess; inside ctest's TIMEOUT 3600 with margin (about 1085 s alone, C8)
# MG-948 (B2): the pre-migration analysis from the oracle export (tests/evidence/entries/m7/CMakeLists.txt)
ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e15" / "analysis.py"
# Load-robust (chore C8, 2026-12-06): research.r6_e15 failed under parallel ctest and build load and passed alone. The
# planted child slept a fixed 3 s and the cmdlet comparison ran 0.5 s after its start, so a slow PowerShell start
# could miss a child that had already ended. The child now keeps its sockets until its stdin closes (after the cmdlets
# ran) and then lives {hold} s more for the poller; the timing checks (100 ms polling, two Bound sweeps) are measured
# again on a fresh child with a longer hold, up to three tries, and fail only when every try misses them.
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


def listed_ports(pid):
    """'<tcp ports>;<udp ports>' of `pid`, comma separated: the cmdlets on Windows, plain lsof on macOS and Linux."""
    if os.name == "nt":
        r = subprocess.run(["powershell.exe", "-NoProfile", "-NonInteractive", "-Command", PS.format(pid=pid)],
                           capture_output=True, text=True, timeout=120)
        return r.stdout.strip()
    r = subprocess.run(["lsof", "-nP", "-a", "-i", "-p", str(pid)], capture_output=True, text=True, timeout=120)
    ports = {"TCP": [], "UDP": []}
    for f in (line.split() for line in r.stdout.splitlines()[1:]):  # ... NODE NAME [(STATE)]; NODE is TCP or UDP
        i = next((k for k, x in enumerate(f) if x in ports), None)
        if i is not None and i + 1 < len(f):
            ports[f[i]].append(f[i + 1].partition("->")[0].rpartition(":")[2])
    return ",".join(ports["TCP"]) + ";" + ",".join(ports["UDP"])


def bound_seen(rows, port):
    """True when the Bound sweep rows hold the planted bound-only socket on 127.0.0.1:`port`; on Linux lsof lists it
    only as a TCP `sock` file, reported with an empty local address (run_experiment.lsof_unnamed_tcp)."""
    want = {f"127.0.0.1:{port}", ""} if RX.LINUX else {f"127.0.0.1:{port}"}
    return any(e.get("state") == "bound" and e["local"] in want for e in rows)


def load():
    spec = importlib.util.spec_from_file_location("e15_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def poller_checks(c):
    """US2: the poller sees the planted child's endpoints; the cmdlets agree; a quiet child shows none."""
    cmdlets = {}

    def on_start(pid):  # the cmdlets while the child is alive (it waits on stdin): until both lists show, at most 20 tries
        import time
        for _ in range(20):
            time.sleep(0.5)
            cmdlets["out"] = listed_ports(pid)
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
    c.expect(code == 0 and ("tcp", f"127.0.0.1:{tcp_port}") in eps and ("udp", f"127.0.0.1:{udp_port}") in eps,
             f"SC-001 the poller sees the planted TCP and UDP endpoints: {sorted(eps)} {poll.get('error')}")
    c.expect(poll["interval_ms"] == 100 and poll["samples"] >= 5 and (poll["achieved_interval_ms"] or 0) < 250,
             f"100 ms polling holds: samples {poll['samples']}, achieved {poll['achieved_interval_ms']} ms")
    c.expect(any(e["proto"] == "tcp" and e.get("state") == "listen" for e in poll["endpoints"]), "TCP state recorded")
    tcp, _, udp = cmdlets.get("out", "").partition(";")
    c.expect(str(tcp_port) in tcp.split(",") and str(udp_port) in udp.split(","),
             f"the cmdlets list the same ports: {cmdlets.get('out')!r} vs {tcp_port} {udp_port}")
    # MG-779 research review (option i): a bound-only TCP socket (bound, never listening or connecting) is not in the
    # owner-pid tables; the 1 s Get-NetTCPConnection -State Bound sweep must report it like any other endpoint.
    for hold in HOLDS:
        code, out, poll = RX.poll_process([sys.executable, "-I", "-c", BOUND_CHILD.format(hold=hold)], None, 120, None)
        if poll["bound_sweeps"] >= 2:
            break
        print(f"[timing] Bound sweep: {poll['bound_sweeps']} sweeps in a {hold} s child; measuring again")
    port = int(out.decode().split()[0])
    bound = [e for e in poll["endpoints"] if e.get("state") == "bound"]
    c.expect(code == 0 and bound_seen(bound, port) and poll["bound_sweeps"] >= 2
             and poll["bound_interval_ms"] == 1000,
             f"the Bound sweep sees the planted bound-only socket: {bound} sweeps {poll.get('bound_sweeps')} "
             f"{poll.get('error')}")
    code, _, poll = RX.poll_process([sys.executable, "-I", "-c", "import time; time.sleep(0.5)"], None, 60, None)
    c.expect(code == 0 and poll["endpoints"] == [] and poll["samples"] >= 2, f"a quiet child owns nothing: {poll}")



class FailingStarts:
    """Chore C16: the next `fails` Bound-sweep starts (PowerShell; lsof on macOS and Linux) fail (alternately a start
    OSError and exit 0xC0000142 as in the machine-wide start-failure bursts on Windows, exit 127 elsewhere); every other
    process call goes through unchanged. `failed` keeps the -Command
    text of each failed start (its last argument names the pid the sweep was asked about)."""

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
                raise OSError("[WinError 1114] planted start failure" if os.name == "nt" else "planted start failure")
            return subprocess.CompletedProcess(cmd, 0xC0000142 if os.name == "nt" else 127, "", "")
        return self.real(cmd, *a, **kw)


def start_retry_checks(c, mod):
    """Chore C16: a failed poller start is retried (3 tries) before the measured process is launched; the rows equal a
    run without failures, and three failures in a row still make the unit poller_unavailable."""
    tries, wait = RX.POLLER_START_TRIES, RX.POLLER_RETRY_WAIT_S
    names_me = f"-OwningProcess {os.getpid()} " if os.name == "nt" else str(os.getpid())
    child = subprocess.Popen([sys.executable, "-I", "-c", BOUND_CHILD.format(hold=60)], stdout=subprocess.PIPE)
    try:
        port = int(child.stdout.readline().split()[0])
        clean = RX.bound_rows(child.pid, tries, wait)
        for fails in (1, 2):
            retries = []
            with FailingStarts(fails):
                rows = RX.bound_rows(child.pid, tries, wait, retries)
            c.expect(rows == clean and len(retries) == fails and bound_seen(rows, port),
                     f"C16 {fails} failed start(s) then success: same rows {rows == clean}, retries {retries}")
        with FailingStarts(3):
            try:
                RX.bound_rows(child.pid, tries, wait)
                c.expect(False, "C16 three failed starts raise OSError")
            except OSError as e:
                c.expect("bound sweep" in str(e), f"C16 three failed starts raise OSError: {e}")
    finally:
        child.kill()
        child.wait()

    class Ctx:  # run_unit through the real poller on a quiet child
        last_poll = None

        def studio(self, *a, **kw):
            code, out, self.last_poll = RX.poll_process([sys.executable, "-I", "-c", "import time; time.sleep(1)"],
                                                        None, 60, None)
            return code, {"ok": True, "result": {}}

        def exclude(self, *a):
            pass
    with tempfile.TemporaryDirectory() as td:
        for fails, want in ((0, "observed"), (1, "observed"), (3, "poller_unavailable")):
            ctx = Ctx()
            with FailingStarts(fails) as fs:
                row = mod.run_unit(ctx, "catalog:info|planted", [], "MGCANARYPLANTED", Path(td))
            st = ctx.last_poll["poller_start"]
            c.expect(row.get("status") == want and st["attempts"] == min(fails + 1, tries)
                     and all(names_me in f for f in fs.failed)
                     and st["ready_at"] <= st["launched_at"]
                     and (fails == 3) == ctx.last_poll.get("error", "").startswith("poller start"),
                     f"C16 {fails} failed start(s): unit {row.get('status')}, attempts {st['attempts']}, the failed "
                     f"starts were the start check before launch, poller ready before the CLI launch "
                     f"({st['ready_at']:.3f} <= {st['launched_at']:.3f})")


class Sim:
    """A simulated studio CLI with planted endpoints, canaries and mock categories (no process is started)."""

    def __init__(self, tmp, flow=True, mock=True, endpoint_unit=None, leak_unit=None, echo=False, no_categories=False,
                 poll_error=False, bound_unit=None):
        self.root, self.out_dir, self.bin_dirs, self.seeds = tmp, tmp / "out", {"release": tmp}, [20261203]
        self.endpoint_unit, self.leak_unit, self.echo, self.no_categories = endpoint_unit, leak_unit, echo, no_categories
        self.excluded, self.notes, self.calls, self.last_poll = [], [], [], None
        self.poll_error, self.bound_unit = poll_error, bound_unit
        cmds = [{"id": "info", "examples": [{"args": ["studio", "info", "--input", "{song}", "--json"]}]}]
        if flow:
            ex = ["studio", "song", "create", "--brief", "{brief}", "--out", "{outdir}/song.mid", "--json"]
            if mock:
                ex = ex[:-1] + ["--provider", "mock:{outdir}/s.json", "--json"]
            cmds.append({"id": "song create", "params_schema": {"properties": {"provider": {}} if mock else {}},
                         "examples": [{"args": ex}]})
        self.catalog = {"ok": True, "result": {"commands": cmds}}
        for d in ("songs", "briefs"):
            (tmp / "tests/fixtures/r6/main" / d).mkdir(parents=True, exist_ok=True)
        for i in (1, 2):
            (tmp / f"tests/fixtures/r6/main/songs/main-0{i}.mgl").write_text(
                f'// header\nMGL 1\nCOMPOSITION "Song {i}"\nTEMPO 120\n', encoding="utf-8")
            (tmp / f"tests/fixtures/r6/main/briefs/main-0{i}.md").write_text(
                f"<!-- provenance -->\nA calm piece number {i}.\n", encoding="utf-8")

    def check(self, *a):
        pass

    def exclude(self, unit, reason):
        self.excluded.append((unit, reason))

    def log(self, note):
        self.notes.append(note)

    def studio(self, config, program, args, request=None, timeout=300, poll=False):
        assert program == "midigenesis_ws" and poll is (args != ["--help"])
        self.calls.append(list(args))
        if args == ["--help"]:
            return 0, self.catalog
        text = ""
        for flag in ("--input", "--brief"):
            if flag in args:
                text = Path(args[args.index(flag) + 1]).read_text(encoding="utf-8")
        canary = next((w.strip('".,') for w in text.replace("\n", " ").split() if w.strip('".,').startswith("MGCANARY")),
                      None)
        unit = ("mock" if "--provider" in args else "flow" if "--brief" in args else "catalog:info")
        eps = [{"proto": "tcp", "family": 4, "local": "127.0.0.1:5000", "remote": "0.0.0.0:0", "state": "listen"}] \
            if self.endpoint_unit and self.endpoint_unit[0] == unit and self.endpoint_unit[1] in text else []
        if self.bound_unit and self.bound_unit[0] == unit and self.bound_unit[1] in text:
            eps.append({"proto": "tcp", "family": 4, "local": "127.0.0.1:5001", "remote": "", "state": "bound"})
        self.last_poll = {"method": "sim", "interval_ms": 100, "samples": 3, "achieved_interval_ms": 101,
                          "endpoints": eps}
        if self.poll_error:
            self.last_poll["error"] = "info table: error 87"
        res = {"ok": True, "result": {"echo": canary if self.echo else None, "transport_attempts": 0}}
        if unit == "mock" and not self.no_categories:
            leak = self.leak_unit and self.leak_unit in text
            res["result"]["declared_categories"] = ["brief"]
            res["result"]["payload_categories"] = [{"category": "brief", "text": canary}] + (
                [{"category": "notes", "text": canary}] if leak else [])
        return 0, res


def analysis_checks(c, mod):
    a1, a2 = mod.canary(20261203, "flow|main-01"), mod.canary(20261203, "flow|main-02")
    c.expect(a1 != a2 and a1 == mod.canary(20261203, "flow|main-01") and a1.startswith("MGCANARY") and len(a1) == 24,
             "canaries unique per unit and derived from seed and unit")

    def run(**kw):
        with tempfile.TemporaryDirectory() as td:
            sim = Sim(Path(td), **kw)
            return mod.analyze(sim), sim

    res, sim = run()  # AC1
    pr = res.get("primary", {})
    c.expect(res["outcome"] == "support" and pr.get("endpoints_owned") == 0 and pr.get("canary_egress") == 0
             and pr.get("estimate") == 0, f"AC1 support: {res.get('outcome')} {res.get('reason')}")
    c.expect(pr.get("units_observed") == 6 and len(sim.calls) == 1 + 6, f"2 songs x info + 2 flow + 2 mock: {sim.calls}")
    c.expect(pr.get("mde", "").startswith("not_applicable") and "interval" not in pr, "census: no interval, no p")
    sec = res["secondary"]
    c.expect(sec["poll"]["interval_ms"] == 100 and "shorter" in sec["poll"]["limit"], "the interval limit is stated")
    c.expect(sec["network_counters"] == {"transport_attempts": 0}, f"network counters reported: {sec['network_counters']}")
    c.expect(sec["payload_categories"]["undeclared_with_canary"] == 0 and sec["payload_categories"]["runs"] == 2,
             "payload category census on mock runs")
    c.expect(any("GetExtendedTcpTable" in n for n in sim.notes), "the polling method note goes to deviations.md")
    c.expect(any("preregistration deviation" in d for d in mod.DEVIATIONS)
             and any("-State Bound" in d for d in mod.DEVIATIONS) and any("svchost" in d for d in mod.DEVIATIONS),
             "the method note (100 ms tables, 1 s Bound sweep, DNS through svchost) is declared for deviations.md")
    c.expect("svchost" in sec["dns"] and "outside the frozen primary" in sec["dns"], "the result states the DNS limit")
    c.expect(sec["poll"]["bound_sweep"]["interval_ms"] == 1000 and "note" in sec["diagnostic_imports"]
             and "primary" not in json.dumps(pr.get("by_arm")), "Bound sweep and import diagnostic reported")

    res, _ = run(endpoint_unit=("catalog:info", "Song 2"))  # AC2: an endpoint
    c.expect(res["outcome"] == "contrary" and res["primary"]["endpoints_owned"] == 1
             and res["primary"]["violations"] == ["catalog:info|main-02"], f"AC2 endpoint named: {res.get('primary')}")
    res, _ = run(bound_unit=("flow", "number 2"))  # a bound-only socket counts like any other endpoint
    c.expect(res["outcome"] == "contrary" and res["primary"]["endpoints_owned"] == 1
             and res["primary"]["violations"] == ["flow|main-02"]
             and res["secondary"]["poll"]["bound_sweep"]["bound_endpoints"] == 1, f"bound-only socket: {res.get('primary')}")
    res, _ = run(leak_unit="number 1")  # US3: a canary in an undeclared category
    c.expect(res["outcome"] == "contrary" and res["primary"]["canary_egress"] == 1
             and res["primary"]["violations"] == ["mock|main-01"], f"US3 egress named: {res.get('primary')}")
    res, _ = run(flow=False, endpoint_unit=("catalog:info", "Song 1"))  # falsifier wins over unobserved units
    c.expect(res["outcome"] == "contrary", "contrary even when flow and mock units are not observed")
    res, _ = run(echo=True)  # own outputs: transcript content census, not egress (6 echoes + 2 mock payload copies)
    c.expect(res["outcome"] == "support" and res["secondary"]["transcript_content"]["canary_occurrences"] == 8,
             f"canary in the envelope is transcript content: {res['secondary'].get('transcript_content')}")
    res, _ = run(no_categories=True)
    st = {r["status"] for r in res.get("coverage", [])}
    c.expect(res["outcome"] == "not_estimable" and st == {"unobservable:payload_categories"}, f"unreported: {st}")
    res, _ = run(poll_error=True)  # edge: the endpoint tables cannot be read
    st = {r["status"] for r in res.get("coverage", [])}
    c.expect(res["outcome"] == "not_estimable" and st == {"poller_unavailable"}, f"unreadable tables: {st}")
    res, _ = run(flow=False)  # AC3 on the simulated catalog
    st = sorted({r["status"] for r in res.get("coverage", [])})
    c.expect(res["outcome"] == "not_estimable" and st == ["no_provider_command", "no_song_flow_command"]
             and len(res["coverage"]) == 4, f"AC3 missing commands: {st}")
    text = json.dumps(res)
    c.expect("calm piece" not in text and "Song 1" not in text, "FR-008 no brief or song text in the result")


def has_ws(dev_bin) -> bool:
    """True when this build has the studio CLI the real-entry dry run calls (the Qt-free core build has none)."""
    import run_experiment as RX
    return bool(dev_bin) and Path(RX.exe(Path(dev_bin).resolve(), "midigenesis_ws")).is_file()


def build_catalog(dev_bin):
    """The studio command catalog this build reports (`midigenesis_ws studio --help --json`, as the analysis reads it
    through the runner), or None."""
    folder = Path(dev_bin).resolve()
    try:
        cmd = [str(RX.exe(folder, "midigenesis_ws")), "studio", "--help", "--json"]
        out = subprocess.run(cmd, capture_output=True, text=True, timeout=120, env=RX.qt_path_env(folder)).stdout
        return json.loads(out)
    except (OSError, ValueError, subprocess.TimeoutExpired):
        return None


def parse_part(argv):
    """--part all (default: everything in one process), checks (US2 poller, C16 start retries, the simulated analysis)
    or entry<K> (the AC3 real-entry dry run on the K-th dev song and brief only). Chore C31 (2026-12-07): ctest runs
    `checks` and entry1..entry4 as five parallel tests, so the four dry runs (each 1 song x every catalogued command,
    with its PowerShell Bound sweeps) no longer run one after another; together they plant the same 4 songs and 4
    briefs and make the same checks as `all`."""
    import argparse
    ap = argparse.ArgumentParser()
    ap.add_argument("--part", default="all")
    part = ap.parse_known_args(argv)[0].part
    if part in ("all", "checks"):
        return part, None
    if part.startswith("entry") and part[5:].isdigit() and 1 <= int(part[5:]) <= min(DEV_SONGS, DEV_BRIEFS):
        return "entry", int(part[5:])
    raise SystemExit(f"test_e15: unknown --part {part!r}")


def main(argv=None) -> int:
    a = EP.args(argv)
    part, k = parse_part(argv)
    c = EP.Checks("r6_e15")
    mod = load()
    if part in ("all", "checks"):
        poller_checks(c)
        start_retry_checks(c, mod)
        analysis_checks(c, mod)
        if part == "checks":
            return c.done()
    if not has_ws(a.dev_bin):  # the core-only build has no midigenesis_ws: the planted checks above still ran
        print("skip: AC3 real-entry dry run needs midigenesis_ws, which this build (Qt-free core) does not have")
        return c.done()
    # The dev run plants a fixed subset: the first DEV_SONGS songs and DEV_BRIEFS briefs in sorted name order (dry runs
    # skip the fixture-set check). Arm A grows with the catalog (24 songs x every command took over 15 minutes at
    # 26 commands); every catalogued command is still measured on each planted song and every count below follows
    # the catalog and the planted set. The frozen E15 entry and its run of record use all 24 songs and briefs.
    songs = sorted((EP.REPO / "tests/fixtures/r6/main/songs").glob("*.mgl"))[:DEV_SONGS]
    briefs = sorted((EP.REPO / "tests/fixtures/r6/main/briefs").glob("*.md"))[:DEV_BRIEFS]
    if part == "entry":  # one shard of the dev subset (chore C31)
        songs, briefs = songs[k - 1:k], briefs[k - 1:k]
    with EP.EntryRoot("E15", {"tests/fixtures/r6/main/songs/" + s.name: None for s in songs}
                      | {"tests/fixtures/r6/main/briefs/" + b.name: None for b in briefs}) as p:  # AC3
        r, res = p.run(dev_bin=a.dev_bin, timeout=RUN_TIMEOUT)
        # The expectation follows the catalog this build reports (it grows as studio commands land), split into arms
        # by the analysis's own discover(): arm A = every catalogued command x every song, the flow and mock arms
        # = every brief when the catalog offers them; an arm the catalog lacks is one coverage row per brief.
        arms = mod.discover(build_catalog(a.dev_bin))
        n_a = len(songs) * len(arms["catalog"])
        missing = {"no_song_flow_command": arms["flow"] is None, "no_provider_command": arms["mock"] is None}
        want_missing = {s for s, gone in missing.items() if gone}
        measured = len(briefs) * sum(arms[k] is not None for k in ("flow", "mock"))
        cov = (res or {}).get("coverage", [])
        got_missing = [x for x in cov if x["status"] in missing]
        c.expect(res and arms["catalog"] and len(got_missing) == len(briefs) * len(want_missing)
                 and {x["status"] for x in got_missing} == want_missing
                 and res["outcome"] == ("not_estimable" if cov else "support")
                 and all(x["status"] in missing or not x["unit"].startswith("catalog:") for x in cov),
                 f"AC3 coverage follows the catalog ({len(arms['catalog'])} commands, missing {sorted(want_missing)}): "
                 f"{r.stdout[-300:]} {r.stderr[-300:]}")
        arm = (res or {}).get("primary", {}).get("by_arm", {})
        cat = [v for k, v in arm.items() if k.startswith("catalog:")]  # the catalogued commands of this build
        c.expect(res and res["primary"]["endpoints_owned"] == 0 and res["primary"]["canary_egress"] == 0
                 and sum(v["units"] for v in cat) == n_a,
                 f"arm A measured on {len(songs)} songs x {len(arms['catalog'])} commands with 0 endpoints: {arm}")
        calls = [x for x in p.attempts() if x.get("kind") == "call" and x["args"] != ["--help"]]
        c.expect(len(calls) == n_a + measured and all("endpoints" in x and x["poll"]["interval_ms"] == 100
                                                      and x["poll"]["bound_sweeps"] >= 1 for x in calls),
                 f"every product call polled (100 ms tables and the Bound sweep): {len(calls)} of {n_a + measured}")
        c.expect(all(x["endpoints"] == [] for x in calls), "no studio CLI process owned an endpoint")
        text = (p.out / "result.json").read_text(encoding="utf-8") if (p.out / "result.json").is_file() else ""
        c.expect(text and "Summer Signal" not in text and "radio-friendly" not in text, "FR-008 on the real run")
        dev = (p.out / "deviations.md").read_text(encoding="utf-8") if (p.out / "deviations.md").is_file() else ""
        c.expect("GetExtendedTcpTable" in dev and "preregistration deviation" in dev and "-State Bound" in dev
                 and "svchost" in dev, "method note in deviations.md")
        diag = (res or {}).get("secondary", {}).get("diagnostic_imports", {})
        c.expect(isinstance(diag.get("binaries"), dict)
                 and ("midigenesis_ws.exe" in diag["binaries"] or os.name != "nt"),
                 f"import-table diagnostic line for the studio CLI (Windows import tables only): {diag}")
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
