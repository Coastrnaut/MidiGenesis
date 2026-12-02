"""MG-297 offline probe tests (standard library only; loopback traffic only, nothing leaves the machine).

Usage: python -I tests/scripts/test_offline_probe.py
Covers: endpoint classification fixtures, the seeded loopback child detected when loopback is denied, the same child
clean when loopback is allowed, a quiet child with zero endpoints, the counting proxy sink, environment scrubbing
(names only, values never echoed), expected-exit mismatch and the `watch` command-line exit codes.
Prints "test_offline_probe: OK (<n> checks)" and exits 0 when every check passes.
"""
import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "scripts"))
import offline_probe as op  # noqa: E402

FAILS = []
COUNT = 0

# Child that listens on loopback, connects to itself and holds both sockets open briefly.
SEEDED_CHILD = (
    "import socket,time\n"
    "s=socket.socket();s.bind(('127.0.0.1',0));s.listen(1)\n"
    "c=socket.create_connection(s.getsockname());a,_=s.accept()\n"
    "time.sleep(0.4)\n"
    "c.close();a.close();s.close()\n"
)
QUIET_CHILD = "import time\ntime.sleep(0.3)\n"


def check(cond, what):
    global COUNT
    COUNT += 1
    if not cond:
        FAILS.append(what)
        print("FAIL:", what)


def main() -> int:
    # 1. Classification fixtures (independent oracle: RFC 1122 / RFC 4291 loopback definitions).
    cases = [
        ("tcp4", "ESTABLISHED", "127.0.0.1", "127.0.0.1", "loopback"),
        ("tcp4", "ESTABLISHED", "127.0.0.1", "127.12.0.9", "loopback"),
        ("tcp6", "ESTABLISHED", "::1", "::1", "loopback"),
        ("tcp6", "ESTABLISHED", "::ffff:127.0.0.1", "::ffff:127.0.0.1", "loopback"),
        ("tcp4", "SYN_SENT", "10.0.0.5", "93.184.216.34", "external"),
        ("tcp6", "ESTABLISHED", "2001:db8::2", "2001:db8::1", "external"),
        ("tcp4", "LISTEN", "127.0.0.1", "0.0.0.0", "loopback"),
        ("tcp4", "LISTEN", "0.0.0.0", "0.0.0.0", "listener-external"),
        ("tcp6", "LISTEN", "::", "::", "listener-external"),
        ("udp4", "", "0.0.0.0", "", "udp-external"),
        ("udp4", "", "127.0.0.1", "", "loopback"),
        ("udp6", "", "::1", "", "loopback"),
    ]
    for proto, state, local, remote, want in cases:
        got = op.classify(proto, state, local, remote)
        check(got == want, f"classify({proto},{state},{local},{remote}) = {got}, want {want}")

    # 2. Seeded child, loopback denied: the observer must see its connection and report a violation.
    denied = op.watch([sys.executable, "-I", "-c", SEEDED_CHILD], allow_loopback=False, timeout=30)
    check(denied["samples"] > 0, "seeded/deny: samples taken")
    check(any(e["proto"] == "tcp4" and e["class"] == "loopback" for e in denied["endpoints"]),
          f"seeded/deny: loopback tcp endpoint observed ({denied['endpoints']})")
    check(len(denied["violations"]) > 0 and not denied["ok"], "seeded/deny: violation reported and not ok")

    # 3. Same child, loopback allowed: endpoints observed, no violation.
    allowed = op.watch([sys.executable, "-I", "-c", SEEDED_CHILD], allow_loopback=True, timeout=30)
    check(len(allowed["endpoints"]) > 0, "seeded/allow: endpoints observed")
    check(allowed["violations"] == [] and allowed["ok"], f"seeded/allow: ok ({allowed['violations']})")

    # 4. Quiet child: zero endpoints, samples taken.
    quiet = op.watch([sys.executable, "-I", "-c", QUIET_CHILD], allow_loopback=False, timeout=30)
    check(quiet["samples"] > 0 and quiet["endpoints"] == [] and quiet["ok"], f"quiet: clean ({quiet})")

    # 5. Expected-exit mismatch is not ok even without endpoints.
    bad_exit = op.watch([sys.executable, "-I", "-c", "raise SystemExit(3)"], expect_exit=0, timeout=30)
    check(bad_exit["exit_code"] == 3 and not bad_exit["ok"], "exit mismatch: not ok")
    good_exit = op.watch([sys.executable, "-I", "-c", "raise SystemExit(3)"], expect_exit=3, timeout=30)
    check(good_exit["ok"], "expected non-zero exit: ok")

    # 6. Proxy sink counts every attempt and refuses it.
    import socket
    with op.ProxySink() as sink:
        for _ in range(2):
            with socket.create_connection(("127.0.0.1", sink.port), timeout=5) as c:
                c.settimeout(5)
                try:
                    c.recv(1)
                except OSError:
                    pass
        sink.wait_idle()
        check(sink.attempts == 2, f"proxy sink counted {sink.attempts}, want 2")

    # 7. Environment scrub: names stripped and recorded, values never in the record; proxies point at the sink.
    secret = "fake-value-not-a-key-0001"
    env_in = {"PATH": "x", "ANTHROPIC_API_KEY": secret, "MY_OPENAI_TOKEN": secret, "https_proxy": "http://h:1",
              "LMSTUDIO_HOST": secret, "HARMLESS": "1"}
    env_out, stripped = op.scrub_env(env_in, proxy_port=4321)
    check("ANTHROPIC_API_KEY" not in env_out and "MY_OPENAI_TOKEN" not in env_out and "LMSTUDIO_HOST" not in env_out,
          "scrub: key variables removed")
    check(env_out.get("HARMLESS") == "1" and env_out.get("PATH") == "x", "scrub: other variables kept")
    check(env_out.get("HTTPS_PROXY") == "http://127.0.0.1:4321" and env_out.get("https_proxy") == "http://127.0.0.1:4321",
          "scrub: proxies point at the sink")
    check(env_out.get("NO_PROXY") == "" and env_out.get("no_proxy") == "", "scrub: NO_PROXY emptied")
    check(secret not in json.dumps(stripped) and "ANTHROPIC_API_KEY" in stripped, "scrub: names only recorded")

    # 8. Command line: watch exit codes (0 clean, 1 violation).
    cli = [sys.executable, "-I", str(ROOT / "scripts" / "offline_probe.py"), "watch"]
    r = subprocess.run(cli + ["--deny-loopback", "--", sys.executable, "-I", "-c", SEEDED_CHILD], capture_output=True, text=True, timeout=60)
    check(r.returncode == 1, f"cli watch deny exit {r.returncode}: {r.stderr[-300:]}")
    r = subprocess.run(cli + ["--", sys.executable, "-I", "-c", QUIET_CHILD], capture_output=True, text=True, timeout=60)
    check(r.returncode == 0 and json.loads(r.stdout)["ok"] is True, f"cli watch quiet exit {r.returncode}")

    # 9. Self-test subcommand.
    r = subprocess.run([sys.executable, "-I", str(ROOT / "scripts" / "offline_probe.py"), "selftest"], capture_output=True, text=True, timeout=120)
    check(r.returncode == 0 and "offline_probe selftest: OK" in r.stdout, f"selftest exit {r.returncode}: {r.stdout[-300:]}")

    # 10. MG-585 pre-acceptance verdict (pure function over a watch record, the proxy count and the state line).
    def rec(exit_code=0, endpoints=(), violations=(), samples=40, error=None, timed_out=False,
            stdout="online-offer: mode=offered contact=refused reason=offer.not_accepted\n"):
        return {"exit_code": exit_code, "expected_exit": 0, "endpoints": list(endpoints), "violations": list(violations),
                "samples": samples, "observer_error": error, "timed_out": timed_out, "stdout_tail": stdout,
                "ok": exit_code == 0 and not violations and samples > 0 and error is None and not timed_out}
    verdict = getattr(op, "pre_acceptance_verdict", None)
    check(callable(verdict), "pre_acceptance_verdict exists")
    if callable(verdict):
        loop_ep = {"proto": "tcp4", "class": "loopback", "remote": "127.0.0.1:1234"}
        ext_ep = {"proto": "tcp4", "class": "external", "remote": "93.184.216.34:443"}
        ok, why = verdict(rec(), 0)
        check(ok and why == "", f"pre-acceptance clean passes ({why})")
        ok, why = verdict(rec(endpoints=[loop_ep]), 0)
        check(ok, f"pre-acceptance loopback endpoint allowed ({why})")
        ok, why = verdict(rec(endpoints=[ext_ep], violations=[ext_ep]), 0)
        check(not ok and "outbound" in why, f"pre-acceptance external endpoint fails ({why})")
        ok, why = verdict(rec(), 2)
        check(not ok and "proxy" in why, f"pre-acceptance proxy attempt fails ({why})")
        ok, why = verdict(rec(stdout="no state here\n"), 0)
        check(not ok and "state line" in why, f"pre-acceptance missing state line fails ({why})")
        ok, why = verdict(rec(stdout="online-offer: mode=connected contact=allowed reason=none\n"), 0)
        check(not ok and "contact" in why, f"pre-acceptance contact=allowed fails ({why})")
        ok, why = verdict(rec(exit_code=3), 0)
        check(not ok and "exit" in why, f"pre-acceptance non-zero exit fails ({why})")
        ok, why = verdict(rec(samples=0), 0)
        check(not ok, f"pre-acceptance without samples fails ({why})")
        ok, why = verdict(rec(timed_out=True), 0)
        check(not ok, f"pre-acceptance timeout fails ({why})")

    if FAILS:
        print(f"test_offline_probe: FAILED ({len(FAILS)} of {COUNT})")
        return 1
    print(f"test_offline_probe: OK ({COUNT} checks)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
