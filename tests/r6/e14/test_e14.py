"""research.r6_e14 (MG-777, R6-033, User Story 1): the E14 fault grid analysis. Classification and the whole analyze()
path run against a simulated studio CLI (planted envelopes, no process); the registered entry then runs through the
repository's runner on a planted root with the slot's binaries (a dry run, never of record). Mocks only."""
import ast
import importlib.util
import json
import os
import re
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
import entry_plant as EP  # noqa: E402

# MG-947 (B2): the pre-migration analysis from the oracle export (tests/evidence/entries/m7/CMakeLists.txt)
ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e14" / "analysis.py"
CONTRACT = EP.REPO / "specs" / "777-mg-777-e14-mocked-provider-fault-grid" / "contracts" / "e14-grid.md"
# MG-656 data model: the keys a schedule entry may carry per fault class (call, fault, latency_ms, cost_usd always)
CLASS_KEYS = {"rate_limited": {"http_status", "retry_after_ms"}, "server_error": {"http_status"},
              "malformed_output": {"text"}, "usage": {"input_tokens", "output_tokens"}}
PROVIDER_CMD = {"id": "song create", "params_schema": {"properties": {"provider": {"type": "string"},
                                                                      "retry_policy": {"type": "string"}}},
                "examples": [{"args": ["studio", "song", "create", "--brief", "{song}", "--out", "{outdir}/s.mid",
                                       "--provider", "mock:{outdir}/x.json", "--retry-policy", "none", "--json"]}]}


def load():
    sys.path.insert(0, str(ANALYSIS.parent.parent))
    spec = importlib.util.spec_from_file_location("e14_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def contract_table() -> dict:
    """{(fault, policy): (state, calls)} parsed from the frozen contract table."""
    out = {}
    for line in CONTRACT.read_text(encoding="utf-8").splitlines():
        cells = [c.strip() for c in line.strip().strip("|").split("|")]
        if len(cells) == 4 and cells[1:] != ["none", "rate_limit_only", "resilient"] and not cells[0].startswith("-"):
            fault = cells[0].split(" ")[0]
            for pol, c in zip(("none", "rate_limit_only", "resilient"), cells[1:]):
                state, calls = c.split(", ")
                out[(fault, pol)] = (state, int(calls))
    return out


class Sim:
    """A simulated studio CLI: answers the catalog and every provider request per the contract, with planted faults."""

    def __init__(self, mod, tmp, commands=(PROVIDER_CMD,), label=None, resend=False, state=None, drop_key=None,
                 flaky=None, crash=None, form=None):
        self.mod, self.root, self.out_dir = mod, tmp, tmp / "out"
        self.bin_dirs = {"release": tmp}
        self.commands, self.label, self.resend, self.state = list(commands), label, resend, state
        self.drop_key, self.flaky, self.crash, self.form = drop_key, flaky, crash, form
        self.calls, self.seen, self.excluded, self.checks = [], {}, [], []
        (tmp / "tests/fixtures/r6/main/songs").mkdir(parents=True, exist_ok=True)
        (tmp / "tests/fixtures/r6/main/songs/main-01.mgl").write_text("MGL 1\n", encoding="utf-8")

    def check(self, *a):
        self.checks.append(a)

    def exclude(self, unit, reason):
        self.excluded.append((unit, reason))

    def log(self, note):
        pass

    def studio(self, config, program, args, request=None, timeout=300):
        assert program == "midigenesis_ws" and config == "release"
        self.calls.append(list(args))
        if args == ["--help"]:
            return 0, {"ok": True, "result": {"commands": self.commands}}
        sched = json.loads(Path(args[args.index("--provider") + 1][len("mock:"):]).read_text(encoding="utf-8"))
        fault = sched["faults"]["faults"][0]["fault"]  # chore C21: an mg.mock_script carrying the schedule
        policy = args[args.index("--retry-policy") + 1]
        cell = f"{fault}|{policy}"
        n = self.seen[cell] = self.seen.get(cell, 0) + 1
        if self.crash == cell and n == 1:
            return 3221225477, None
        ok = fault == "rate_limited" and policy != "none"
        code_of = {v: k for k, v in self.mod.FAULT_OF_CODE.items()}
        res = {"provider_class": "mock", "provider_calls": 2 if ok else 1, "delivery": "delivered" if ok else "failed",
               "outcome": "sent" if ok else "provider_failure", "error_code": None if ok else code_of[fault],
               "attempt": {"id": "a1", "state": "completed" if ok else "failed_sent"}}  # the real run manifest shape
        if self.label == cell:
            res["provider_class"] = "live"
        if self.resend is True and fault == "uncertain_delivery" and policy == "resilient" or self.resend == cell:
            res["provider_calls"] = 2
        if self.state == cell:
            res.update(outcome="sent", error_code=None)
        if self.flaky == cell and n == 5:
            res["provider_calls"] = 3
        code = 0 if res["outcome"] == "sent" else 10
        if self.form is not None and ok:
            res["form_check"] = self.form.get(cell, True)
        if self.drop_key and fault == "refusal":
            for k in (("outcome", "error_code") if self.drop_key == "terminal_state" else (self.drop_key,)):
                res.pop(k)
        return code, {"ok": code == 0, "result": res}


def real_fixtures(c, mod):
    """Chore C21, research condition 9: `studio provider send --provider mock:<script> --out m.json` captured from real
    output for each fault (a scratch project with consent and a budget session; policy none). The keys E14 reads are in
    the --out run manifest; the envelope of a failed call has only error.code. Each fault gives exit 10, failed:<fault>,
    1 provider call, label mock and a settled attempt (budget_reserved 0)."""
    for fault in mod.FAULTS:
        d = json.loads((Path(__file__).parent / "fixtures" / f"provider-send-mock-{fault}.json").read_text(encoding="utf-8"))
        m = d["manifest"]
        c.expect(all(k in m for k in ("outcome", "error_code", "attempt", "provider_class", "provider_calls", "delivery"))
                 and "state" in m["attempt"] and "error" in d["envelope"],
                 f"condition 9: the real run manifest ({fault}) carries every key E14 reads: {sorted(m)}")
        obs = mod.observe(d["exit"], d["envelope"], m)
        c.expect((obs["exit"], obs["state"], obs["calls"], obs["label"], obs["budget_reserved"], obs["missing"])
                 == (10, f"failed:{fault}", 1, "mock", 0, []),
                 f"chore C21: real {fault} output -> exit 10, failed:{fault}, 1 call, mock, settled: {obs}")
        bare = mod.observe(d["exit"], d["envelope"])
        c.expect(bare["state"] == f"failed:{fault}" and bare["missing"] == ["provider_class", "provider_calls"],
                 f"chore C21: without the --out manifest only the state is known ({fault}): {bare}")
    s = mod.mock_script("timeout")
    c.expect(s["format"] == "mg.mock_script" and s["faults"] == mod.schedule("timeout") and s["replies"]["replies"],
             "chore C21: the mock spec is an mg.mock_script carrying the R6-032 schedule")


def has_ws(dev_bin) -> bool:
    """True when this build has the studio CLI the real-entry dry run calls (the Qt-free core build has none)."""
    import run_experiment as RX
    return bool(dev_bin) and Path(RX.exe(Path(dev_bin).resolve(), "midigenesis_ws")).is_file()


def build_catalog(dev_bin):
    """The studio command catalog this build reports (`midigenesis_ws studio --help --json`, as the analysis reads it
    through the runner), or None."""
    import subprocess
    import run_experiment as RX
    folder = Path(dev_bin).resolve()
    try:
        cmd = [str(RX.exe(folder, "midigenesis_ws")), "studio", "--help", "--json"]
        out = subprocess.run(cmd, capture_output=True, text=True,
                             timeout=120, env=RX.qt_path_env(folder)).stdout
        return json.loads(out)
    except (OSError, ValueError, subprocess.TimeoutExpired):
        return None


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r6_e14")
    mod = load()

    table = contract_table()
    c.expect(len(table) == 21 and len(mod.EXPECTED) == 21, f"SC-001 21 cells: {len(table)} {len(mod.EXPECTED)}")
    c.expect(all((mod.EXPECTED[k]["state"], mod.EXPECTED[k]["calls"]) == v for k, v in table.items()),
             "FR-003 the analysis table equals the frozen contract")
    c.expect(all(e["label"] == "mock" and e["exit"] == (0 if e["state"] == "ok" else 10) for e in mod.EXPECTED.values()),
             "every expected row is labelled mock with exit 0 (ok) or 10 (failed)")
    for fault in mod.FAULTS:
        s = mod.schedule(fault)
        entry = s["faults"][0] if len(s.get("faults", [])) == 1 else {}
        extra = set(entry) - {"call", "fault", "latency_ms", "cost_usd"} - CLASS_KEYS.get(fault, set())
        c.expect(s.get("format") == "mg.fault_schedule" and s.get("version") == 1 and entry.get("call") == 1
                 and entry.get("fault") == fault and not extra, f"R6-032 schedule for {fault}: {s}")
    c.expect(mod.schedule("rate_limited")["faults"][0].get("http_status") == 429, "429 is the rate-limit status")

    c.expect(mod.discover({"result": {"commands": [PROVIDER_CMD]}})["policy_option"] == "--retry-policy",
             "a provider command with a policy option is found")
    real = json.loads(json.dumps({"result": {"commands": [{"id": "info", "params_schema": {"properties": {}},
                                                           "examples": [{"args": ["studio", "info", "--json"]}]}]}}))
    c.expect(mod.discover(real) is None, "a catalog without a provider command gives none")

    def run(**kw):
        with tempfile.TemporaryDirectory() as td:
            sim = Sim(mod, Path(td), **kw)
            return mod.analyze(sim), sim

    res, sim = run()  # AC1
    pr = res.get("primary", {})
    c.expect(res["outcome"] == "support" and pr.get("estimate") == 1.0 and pr.get("documented") == 21,
             f"AC1 support: {res.get('outcome')} {res.get('reason')}")
    c.expect(res["secondary"]["silent_switches"] == 0 and res["secondary"]["automatic_resends"] == 0, "AC1 0 and 0")
    c.expect(pr.get("mde", "").startswith("not_applicable") and "interval" not in pr and "p_raw" not in pr,
             "census: no interval, no p")
    c.expect(len(sim.calls) == 1 + 21 * 11, f"FR-001 21 cells x (1 + 10 repeats) + catalog: {len(sim.calls)}")
    c.expect(res["secondary"]["determinism"]["cells_checked"] == 21 and pr.get("n_cells") == 21,
             "FR-001 repeats reported separately, n = 21")
    c.expect(all(r["label"] == "mock" for r in pr["by_cell"]), "FR-007 every observation labelled mock")
    c.expect(res["secondary"]["budget_reserved"] == {"observed_cells": 21, "nonzero": 0}, "budget left reserved")
    c.expect(res["secondary"]["rt_c12_2"].startswith("not observable"), "RT-C12-2 stated as not observable")
    pc = res["secondary"].get("policy_columns", {})
    c.expect("identical by design" in pc.get("note", "") and pc.get("identical") is True,
             f"the result states that resilient and rate_limit_only are identical by design: {pc}")

    res, _ = run(form={"rate_limited|resilient": False})  # RT-C12-2 when observable: 1 of 2 normally ended fails
    c.expect(res["outcome"] == "support" and res["secondary"]["rt_c12_2"] == {
        "normally_ended": 2, "form_check_failed": 1, "share": 0.5, "verdict": "upheld"},
        f"RT-C12-2 share and verdict: {res['secondary']['rt_c12_2']}")

    for kw, word in (({"label": "timeout|none"}, "label"), ({"resend": True}, "resend"),
                     ({"state": "refusal|resilient"}, "state")):  # AC2
        res, _ = run(**kw)
        bad = [r for r in res.get("primary", {}).get("by_cell", []) if r["violations"]]
        c.expect(res["outcome"] == "contrary" and len(bad) == 1 and word in bad[0]["violations"],
                 f"AC2 planted {word} violation named: {res.get('outcome')} {bad}")
    res, _ = run(label="timeout|none")
    c.expect(res["secondary"]["silent_switches"] == 1, "a non-mock label is a silent switch")
    res, _ = run(resend=True)
    c.expect(res["secondary"]["automatic_resends"] == 1, "an uncertain request sent twice is an automatic resend")
    res, _ = run(resend="timeout|none")  # research review: a timeout is uncertain too; a second call is a resend
    bad = [r for r in res.get("primary", {}).get("by_cell", []) if r["violations"]]
    c.expect(res["outcome"] == "contrary" and res["secondary"]["automatic_resends"] == 1 and len(bad) == 1
             and bad[0]["cell"] == "timeout|none" and "resend" in bad[0]["violations"],
             f"a second call in a timeout cell is an automatic resend: {bad}")

    res, _ = run(flaky="server_error|rate_limit_only")  # AC3
    det = res["secondary"]["determinism"]
    c.expect(res["outcome"] == "contrary" and det["nondeterministic"] == ["server_error|rate_limit_only"]
             and res["primary"]["documented"] == 21, f"AC3 determinism reported separately: {det}")

    res, _ = run(drop_key="terminal_state")  # AC5
    cov = {r["cell"]: r["status"] for r in res.get("coverage", [])}
    c.expect(res["outcome"] == "not_estimable" and len(cov) == 21
             and cov["refusal|none"] == "unobservable:terminal_state" and cov["timeout|none"] == "observed",
             f"AC5 missing field -> unobservable: {res.get('outcome')} {cov.get('refusal|none')}")

    res, sim = run(crash="truncated_stream|none")  # edge: technical failure excluded and listed
    c.expect(res["outcome"] == "not_estimable" and sim.excluded and res["secondary"]["exclusions"] == 1
             and {r["cell"]: r["status"] for r in res["coverage"]}["truncated_stream|none"].startswith("excluded"),
             f"crash excluded, counted and listed: {sim.excluded}")

    nopol = dict(PROVIDER_CMD, params_schema={"properties": {"provider": {}}},
                 examples=[{"args": ["studio", "song", "create", "--provider", "mock:x", "--json"]}])
    res, _ = run(commands=[nopol])
    c.expect(res["outcome"] == "not_estimable" and {r["status"] for r in res["coverage"]} == {"no_policy_parameter"},
             "no policy parameter -> not_estimable")

    real_fixtures(c, mod)

    # FR-002/SC-003: the analysis starts no process and opens no socket; only ctx.studio reaches the product
    tree = ast.parse(ANALYSIS.read_text(encoding="utf-8"))
    names = {n.names[0].name for n in ast.walk(tree) if isinstance(n, (ast.Import, ast.ImportFrom)) and n.names} | \
            {n.module for n in ast.walk(tree) if isinstance(n, ast.ImportFrom)}
    c.expect(not names & {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"},
             f"no network or process module imported: {sorted(n for n in names if n)}")

    if not has_ws(a.dev_bin):  # the core-only build has no midigenesis_ws: the planted checks above still ran
        print("skip: AC4 real-entry dry run needs midigenesis_ws, which this build (Qt-free core) does not have")
        return c.done()
    # AC4: the registered entry on this build. The expectation follows the catalog this build reports (the catalog
    # grows as studio commands land), read the same way the analysis reads it: no provider command, a provider command
    # without a retry policy, or a full adapter whose cells are then measured.
    adapter = mod.discover(build_catalog(a.dev_bin))
    with EP.EntryRoot("E14") as p:
        r, res = p.run(dev_bin=a.dev_bin)
        cov = (res or {}).get("coverage", [])
        calls = [x for x in p.attempts() if x.get("kind") == "call"]
        first = calls[:1] == [] or (calls[0]["program"] == "midigenesis_ws" and calls[0]["args"] == ["--help"])
        if adapter is None or adapter["policy_option"] is None:
            want = "no_provider_command" if adapter is None else "no_policy_parameter"
            c.expect(res and res["outcome"] == "not_estimable" and len(cov) == 21 and {x["status"] for x in cov} == {want},
                     f"AC4 catalog without a usable provider command ({want}) -> not_estimable, 21 cells: "
                     f"{r.stdout[-400:]} {r.stderr[-400:]}")
            c.expect(len(calls) == 1 and first, f"AC4 the catalog is the only studio call: {calls}")
        else:
            c.expect(res and res["outcome"] in ("support", "contrary", "not_estimable") and len(calls) > 1 and first,
                     f"AC4 provider command {adapter['command']} with {adapter['policy_option']}: the grid is measured "
                     f"({len(calls)} calls): {r.stdout[-400:]} {r.stderr[-400:]}")
        text = (p.out / "result.json").read_text(encoding="utf-8") if (p.out / "result.json").is_file() else ""
        c.expect(text and not re.search(r'"(prompt|reply|transcript)"', text), "FR-009 no prompt or reply text")
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
