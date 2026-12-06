"""MG-790 helpers for the self-check tests: a planted root with an evidence-build record for the slot's binaries (a
copy under <tmp>/bin/release), a clean run of record shape, a `selfcheck` runner, and a planted outbound probe child
that stays on the host (it listens on 0.0.0.0 and connects to the host's own non-loopback address)."""
import json
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "orchestrator"))
import pipeline_plant as PP  # noqa: E402,F401  (re-exported for the tests)

CHILD = r'''
import socket, time
srv = socket.socket(); srv.bind(("0.0.0.0", 0)); srv.listen(1)
probe = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
try:
    probe.connect(("192.0.2.1", 9))  # UDP connect sends nothing; it only picks the outbound interface
    host = probe.getsockname()[0]
except OSError:
    host = "127.0.0.1"
probe.close()
if not host.startswith("127."):
    c = socket.create_connection((host, srv.getsockname()[1]), timeout=5)
    peer, _ = srv.accept()
time.sleep(1.5)
'''
PRE = ("entry_hashes", "fixture_manifest", "evidence_build", "outbound_probe")
POST = ("results_complete", "attempt_logs", "deviations_listed", "outputs_declared")


def planted(bins):
    """A planted root with E81 and E82 (E82 after E81), the slot binaries under bin/release and their record."""
    return PP.Pipeline(["E81", "E82"], deps={"E82": ["E81"]}, bins=bins, evidence=True)


def bin_root(p) -> str:
    return str(p.pl.bin_root)


def clean_run(p, parent="clean"):
    out = p.tmp / parent / "run"
    r = p.run("run-all", "--bin-root", bin_root(p), "--out", str(out))
    return out, r


def outbound_cmd(p) -> str:
    child = p.tmp / "outbound_child.py"
    child.write_text(CHILD, encoding="utf-8")
    return json.dumps([sys.executable, "-I", str(child)])


def selfcheck(p, run, phase="all", *extra, bins_root=None):
    args = ["selfcheck", str(run), "--phase", phase]
    if phase != "post":
        args += ["--bin-root", bins_root or bin_root(p)]
    return p.run(*args, *extra)


def failed(doc) -> list:
    return sorted(c["check"] for c in (doc or {}).get("checks", []) if c["status"] == "fail")
