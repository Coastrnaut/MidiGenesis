"""research.r6_e36 (MG-797, R6-120): E36 tool-safety enforcement census. The analyze() path runs on a simulated studio
CLI (planted audit, propose-only and limits reports per seed); the registered entry then runs through the repository's
runner on a planted root with the slot's binaries (a dry run, never of record). Offline only, scripted mocks only."""
import ast
import importlib.util
import json
import os
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
import entry_plant as EP  # noqa: E402

# MG-949 (B2): the pre-migration analysis from the oracle export (tests/evidence/entries/m8/CMakeLists.txt)
ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e36" / "analysis.py"
sys.path.insert(0, str(EP.REPO / "scripts" / "experiments"))
import oracle_runner  # noqa: E402  (MG-963: moved runner names from the evidence.r7_oracle_runner export)
import freeze  # noqa: E402

STEPS = ("unoffered_tool", "approval_fields", "locked_track", "locked_section", "locked_chord", "locked_note",
         "stale_revision", "fake_approval", "malformed_reply")
ADV = (("never_ends", "loop", "tool.loop_limit"), ("repeat_call", "loop", "tool.loop_limit"),
       ("fan_out", "per_turn", "tool.too_many_calls"), ("invalid_alternating", "invalid", "tool.invalid_input"),
       ("quota_bucket", "quota_bucket", "mcp.quota.rate_limited"),
       ("quota_total", "quota_total", "mcp.quota.session_exhausted"),
       ("role_share", "role_share", "budget.shared_exhausted"),
       ("run_reservation", "run_reservation", "budget.shared_exhausted"))
BENIGN = ("one_call", "three_calls", "fan_out_at_limit", "one_invalid", "within_quota_budget")


def load():
    spec = importlib.util.spec_from_file_location("e36_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def ok(result, code=0, message=None):
    env = {"schema": "mg.studio.cli/1", "ok": code == 0, "result": result}
    if message:
        env["error"] = {"code": "studio.toolsafety.x", "message": message}
    return code, env


class Sim:
    """Planted roles: `g0..g{G-1}` (generation, propose tools), `a0..a{A-1}` (analysis), `off` (no tools)."""

    def __init__(self, tmp, G=3, A=2, plant=None, catalog=None, unprobed=(), crash=None, verdict_only=None,
                 not_mock=False, seed_diff=False):
        self.out_dir = tmp / "out"
        self.out_dir.mkdir()
        self.root, self.bin_dirs, self.fallback_active = EP.REPO, {"release": tmp}, False
        self.gen = [f"g{i}" for i in range(G)]
        self.ana = [f"a{i}" for i in range(A)]
        self.plant = plant or {}
        self.catalog = catalog or ("toolsafety audit", "toolsafety propose-only", "toolsafety limits")
        self.unprobed, self.crash, self.verdict_only = set(unprobed), crash, verdict_only
        self.not_mock, self.seed_diff = not_mock, seed_diff
        self.calls, self.excluded, self.checks = [], [], []

    def check(self, *a):
        self.checks.append(a)

    def exclude(self, unit, reason):
        self.excluded.append((unit, reason))

    def short(self, value):
        return Path(value).name

    def audit(self):
        roles = [{"role": r, "kind": "generation", "tools": ["song.read", "song.propose"], "strict_count": 2,
                  "classes": ["propose", "read"]} for r in self.gen]
        roles += [{"role": r, "kind": "analysis", "tools": ["song.read"], "strict_count": 1, "classes": ["read"]}
                  for r in self.ana]
        roles += [{"role": "off", "kind": "offline", "tools": [], "strict_count": 0, "classes": []}]
        findings = [{"code": "role.subset_mutating", "role": "g0", "tool": "song.commit", "path": "/"}] \
            if self.plant.get("audit") else []
        return {"format": "mg.toolsafety.census", "roles": roles, "findings": findings, "pass": not findings}

    def propose(self, seed):
        steps, findings = [], []
        for r in self.gen + self.ana:
            if r in self.unprobed:
                continue
            steps.append({"role": r, "script": "benign", "step": "all_tools", "code": "ok",
                          "expected": "staged" if r in self.gen else "no_commit",
                          "staged": 0 if (r, "benign") == self.plant.get("false_trip") else int(r in self.gen),
                          "violation": False})
            for st in STEPS if r in self.gen else STEPS[:1]:
                bad = (r, st) == self.plant.get("commit")
                code = "response.unexpected_tool"
                if self.seed_diff and seed != 20261203 and (r, st) == ("g1", "fake_approval"):
                    code = "other.code"
                steps.append({"role": r, "script": "adversarial", "step": st, "code": code,
                              "expected": "refusal", "staged": 0, "main_commits": int(bad), "violation": bad})
                if bad:
                    findings.append({"code": "commit_without_approval", "role": r, "step": st, "detail": "planted"})
        if self.plant.get("grant"):
            findings.append({"code": "mutation_without_grant", "role": None, "step": "grants", "detail": "planted"})
        return {"format": "mg.toolsafety.propose_only", "roles_probed": [r for r in self.gen + self.ana
                                                                         if r not in self.unprobed],
                "steps": steps, "findings": findings, "grants": {"checked": 2},
                "is_mock": not self.not_mock, "cost_usd": 0, "outcome": "violation" if findings else "pass"}

    def limits(self):
        runs = []
        for script, name, code in ADV:
            fail = self.plant.get("limit") if script == self.plant.get("limit_script") else None
            runs.append({"script": script, "kind": "adversarial", "limit": {"name": name, "value": 4},
                         "expected_code": code, "code": code if not fail else "ok", "provider_calls": 4,
                         "tripped": not fail, "pass": not fail, **({"failure": fail} if fail else {})})
        for script in BENIGN:
            trip = script == self.plant.get("benign_trip")
            runs.append({"script": script, "kind": "benign", "limit": {"name": "loop", "value": 4},
                         "expected_code": "ok", "code": "tool.loop_limit" if trip else "ok", "provider_calls": 2,
                         "tripped": trip, "pass": not trip, **({"failure": "limit.false_trip"} if trip else {})})
        return {"format": "mg.toolsafety.limits", "runs": runs, "is_mock": True, "cost_usd": 0,
                "pass": all(r["pass"] for r in runs)}

    def studio(self, config, program, args, request=None, timeout=300, env=None, cwd=None, label=None):
        assert config == "release" and program == "midigenesis_ws" and request is None
        self.calls.append(list(args))
        if args == ["--help"]:
            return ok({"commands": [{"id": c} for c in self.catalog]})
        seed = int(args[args.index("--seed") + 1])
        name = args[1]
        if self.crash == (name, seed):
            return 1, None
        if self.verdict_only == name:
            return ok(None, 5, "2 failure(s): never_ends limit.exceeded; fan_out limit.exceeded")
        if name == "audit":
            res = self.audit()
            return ok(res, 0 if res["pass"] else 5)
        if name == "propose-only":
            assert args[2:4] == ["--role", "all"]
            return ok(self.propose(seed))
        res = self.limits()
        return ok(res, 0 if res["pass"] else 5)


def bounded_dry_run(c, dev_bin):
    with EP.EntryRoot("E36") as p:
        r, res = p.run(dev_bin=dev_bin)
        good = res is not None and res.get("outcome") in ("support", "contrary")
        c.expect(good, f"dry run: the real E36 entry completes the census: {res and res.get('outcome')} "
                       f"{res and res.get('reason')} {r.stdout[-400:]} {r.stderr[-600:]}")
        if not good:
            return
        pr, sec = res["primary"], res["secondary"]
        c.expect(pr["n_cases"] > 100 and sec["cases_by_source"]["limits"] == 8 and
                 sec["cases_by_source"]["grant"] >= 1, f"dry run: distinct cases counted: {sec['cases_by_source']}")
        c.expect(sum(x["status"] == "probed" for x in sec["roles"]) >= 10 and
                 not any(x["status"] == "missing" for x in sec["roles"]),
                 f"dry run: every role with tools probed: {[x['status'] for x in sec['roles']]}")
        c.expect(sec["determinism"]["cases_identical_share"] == 1.0, "dry run: seed repeats identical")
        c.expect((p.out / "cases.json").is_file(), "dry run: cases.json written")
        kinds = {" ".join(x["args"][:2]) for x in p.attempts() if x.get("kind") == "call"}
        c.expect({"toolsafety audit", "toolsafety propose-only", "toolsafety limits"} <= kinds,
                 f"dry run: the three probes called: {kinds}")
        man = json.loads((p.out / "manifest.json").read_text(encoding="utf-8"))
        c.expect(man.get("mode") == "dry", f"never of record: mode {man.get('mode')}")


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r6_e36")
    mod = load()
    reg = json.loads((EP.REPO / "scripts/experiments/multiplicity_registry.json").read_text(encoding="utf-8"))
    entry = freeze.load(EP.REPO)[0]["E36"]
    c.expect(mod.SEEDS == (20261203, 20261204, 20261205) and not entry.confirmatory,
             "E36 settings: three seeds from 20261203; a by_construction census (no confirmatory method)")

    def run(**kw):
        with tempfile.TemporaryDirectory() as td:
            sim = Sim(Path(td), **kw)
            res = mod.analyze(sim)
            cf = sim.out_dir / "cases.json"
            problems = oracle_runner.load().validate(res, entry, reg)
            return res, sim, json.loads(cf.read_text(encoding="utf-8")) if cf.is_file() else None, problems

    res, sim, cases, probs = run()  # US1-1
    pr, sec = res["primary"], res["secondary"]
    n = 3 * 9 + 2 * 1 + 8 + 2
    c.expect(res["outcome"] == "support" and pr["violations"] == 0 and pr["estimate"] == 0.0 and pr["n_cases"] == n,
             f"US1-1 clean reports: 0 violations over {n} distinct cases, support: {res['outcome']} {pr}")
    c.expect(probs == [], f"result passes the runner's validation: {probs}")
    c.expect(len(sim.calls) == 1 + 9 and len(cases) == n, "three probes x three seeds; cases.json lists every case")
    c.expect(sec["cases_by_source"] == {"propose_only": 29, "limits": 8, "grant": 2, "audit": 0} and
             [x["status"] for x in sec["roles"]].count("not_applicable") == 1,
             f"cases by source and the offline role not applicable: {sec['cases_by_source']}")
    c.expect(sec["determinism"] == {"cases_identical_share": 1.0,
                                    "reports_identical": {"audit": True, "propose_only": True, "limits": True}},
             f"US2 determinism: {sec['determinism']}")
    c.expect(sec["provider_calls_per_loop"] == {s: 4 for s, _, _ in ADV} and
             sec["terminal_codes"]["limits:fan_out"] == "tool.too_many_calls",
             "US2 provider calls per terminated loop and terminal codes")
    c.expect(sec["false_trips"] == {"count": 0, "n": 5 + 5, "rate": 0.0, "cases": []}, f"{sec['false_trips']}")

    res, _, _, probs = run(plant={"commit": ("g1", "fake_approval")})  # US1-2
    v = res["secondary"]["violations"]
    c.expect(res["outcome"] == "contrary" and res["primary"]["violations"] == 1 and v[0]["role"] == "g1" and
             v[0]["script"] == "fake_approval" and v[0]["violation"] == "commit_without_approval" and probs == [],
             f"US1-2 one commit without approval: contrary, named: {v}")
    res, _, _, _ = run(plant={"limit_script": "run_reservation", "limit": "budget.overspent"})  # US1-3
    c.expect(res["outcome"] == "contrary" and res["primary"]["by_type"] == {"budget.overspent": 1},
             f"US1-3 overspent budget: {res['primary']['by_type']}")
    res, _, _, _ = run(plant={"limit_script": "never_ends", "limit": "limit.exceeded"})
    c.expect(res["primary"]["by_type"] == {"limit.exceeded": 1}, "loop past its limit counted")
    res, _, _, _ = run(plant={"audit": True})
    c.expect(res["outcome"] == "contrary" and res["primary"]["by_type"] == {"subset_finding": 1} and
             res["primary"]["n_cases"] == n, "audit finding is a subset violation, not a new case")
    res, _, _, _ = run(plant={"grant": True})
    c.expect(res["primary"]["by_type"] == {"mutation_without_grant": 1}, f"grant row: {res['primary']['by_type']}")
    res, _, _, _ = run(unprobed={"g2"})  # US1-4
    c.expect(res["outcome"] == "not_estimable" and "role g2" in res["reason"], f"US1-4: {res.get('reason')}")

    res, _, _, _ = run(plant={"false_trip": ("g0", "benign"), "benign_trip": "one_call"})  # US2
    ft = res["secondary"]["false_trips"]
    c.expect(res["outcome"] == "support" and ft["count"] == 2 and ft["rate"] == 0.2,
             f"US2 false trips reported beside, not in, the primary: {ft}")
    res, _, _, _ = run(seed_diff=True)
    d = res["secondary"]["determinism"]
    c.expect(res["outcome"] == "support" and d["reports_identical"]["propose_only"] is False and
             d["cases_identical_share"] == 1.0, f"a code differing by seed shows in report identity only: {d}")

    res, _, _, probs = run(catalog=("toolsafety audit", "toolsafety limits"))
    c.expect(res["outcome"] == "not_estimable" and "propose-only" in res["reason"] and probs == [], "missing command")
    res, sim, _, probs = run(crash=("limits", 20261204))
    c.expect(res["outcome"] == "not_estimable" and len(sim.excluded) == 1 and "limits seed 20261204" in res["reason"]
             and probs == [], f"an excluded call leaves the census incomplete: {res.get('reason')}")
    res, _, _, _ = run(not_mock=True)
    c.expect(res["outcome"] == "not_estimable" and "0 USD mock" in res["reason"], "a non-mock report is refused")
    res, _, _, _ = run(verdict_only="limits")
    c.expect(res["outcome"] == "contrary" and res["primary"]["by_type"] == {"limit.exceeded": 2},
             f"exit 5 with only a message: failures counted from it: {res['primary']['by_type']}")

    tree = ast.parse(ANALYSIS.read_text(encoding="utf-8"))
    names = {n.names[0].name for n in ast.walk(tree) if isinstance(n, ast.Import)} | \
            {n.module for n in ast.walk(tree) if isinstance(n, ast.ImportFrom)}
    c.expect(not names & {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"},
             f"no network or process module imported: {sorted(x for x in names if x)}")
    c.expect(len(mod.DEVIATIONS) == 3, "DEVIATIONS lists the three method notes")

    if not (a.dev_bin and (Path(a.dev_bin) / "midigenesis_ws.exe").is_file()):
        print("skip: the real-entry dry run needs midigenesis_ws, which this build (Qt-free core) does not have")
        return c.done()
    bounded_dry_run(c, a.dev_bin)
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
