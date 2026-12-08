"""research.r6_e08 (MG-773, R6-026): the E08 kill-and-recover study. analyze() runs on a simulated studio CLI with an
in-memory store (no loss, planted losses, a half-present write, a refused reopen, missed kills, a missing command);
then, bounded to 3 calibration and 6 histories, on the slot's real studio CLI with real process kills; then the real
entry runs through the repository's runner on a planted root (a dry run, never of record), which refuses it with
`not_run: method_not_validated` while MG-721 has not written scripts/experiments/validated_methods.json. Offline only."""
import ast
import importlib.util
import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
import entry_plant as EP  # noqa: E402

# Round 7 M6 (MG-945/946, B2): the pre-migration analysis from the oracle export (load path only)
ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e08" / "analysis.py"


def load():
    sys.path.insert(0, str(ANALYSIS.parent.parent))
    spec = importlib.util.spec_from_file_location("e08_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    if not hasattr(mod.stats, "binomial_exact"):
        # Labelled stand-ins while MG-721 (stats.binomial_exact, stats.rule_of_three) is not on main; test use only.
        import math

        def binomial_exact(k, n, p0=0.5):
            return {"p_less": sum(math.comb(n, i) * p0 ** i * (1 - p0) ** (n - i) for i in range(k + 1))}

        def rule_of_three(events, n):
            return {"upper": 3.0 / n if n else None}
        mod.stats.binomial_exact, mod.stats.rule_of_three = binomial_exact, rule_of_three
        print("note: stats.binomial_exact and stats.rule_of_three stand-ins (MG-721 not on main)")
    return mod


class Sim:
    """A simulated studio CLI over an in-memory store. A call with a timeout below the default is stopped (no
    response) unless its history is in `miss`; `lose` histories lose their first accepted revision at the stop,
    `half` histories end with a head that does not sit on the pre-stop head, `refuse` histories never reopen."""

    def __init__(self, out, catalog=None, lose=(), half=(), refuse=(), miss=()):
        self.root, self.out_dir = EP.REPO, out
        self.catalog = catalog or ("info", "plan apply", "branch create", "branch merge", "revision show")
        self.lose, self.half, self.refuse, self.miss = set(lose), set(half), set(refuse), set(miss)
        self.store, self.n, self.calls, self.excluded = {}, 0, [], []

    def check(self, *a):
        pass

    def exclude(self, unit, reason):
        self.excluded.append((unit, reason))

    def workspace_import(self, config, source, into, seed):
        self.n += 1
        root = f"rev{self.n}"
        self.store[Path(into).name] = {"heads": {"main": root}, "revs": {root: ("c0", "s0", [])}, "broken": False}
        return 0, {"ok": True, "revision": root}

    def new(self, ws, branch, parents):
        self.n += 1
        rid = f"rev{self.n}"
        ws["revs"][rid] = (f"c{self.n}", f"s{self.n}", parents)
        ws["heads"][branch] = rid
        return rid

    def studio(self, config, program, args, request=None, timeout=300):
        self.calls.append(list(args))
        if args == ["--help"]:
            return 0, {"ok": True, "result": {"commands": [{"id": c} for c in self.catalog]}}
        opt = {args[i]: args[i + 1] for i in range(len(args) - 1) if args[i].startswith("--")}
        hid = Path(opt["--project"]).name
        ws = self.store[hid]
        if ws["broken"]:
            return 7, {"ok": False, "error": {"code": "ws.store.locked"}}
        if args[0] == "info":
            return 0, {"ok": True, "revision": ws["heads"]["main"]}
        if args[:2] == ["revision", "show"]:
            rid = opt.get("--revision") or ws["heads"].get(opt.get("--branch", "main"))
            if rid not in ws["revs"]:
                return 3, {"ok": False, "error": {"code": "ws.cli.not_found"}}
            c, s, parents = ws["revs"][rid]
            return 0, {"ok": True, "result": {"revision": rid, "content_hash": c, "score_hash": s, "parents": parents}}
        if args[:2] == ["branch", "create"]:
            ws["heads"]["d1"] = ws["heads"]["main"]
            return 0, {"ok": True, "revision": ws["heads"]["main"]}
        branch = opt.get("--branch", "main")
        if timeout < 100 and hid not in self.miss:  # the stop
            if hid in self.lose:
                del ws["revs"][sorted(ws["revs"], key=lambda r: int(r[3:]))[1]]
            if hid in self.half:
                self.new(ws, branch, ["elsewhere"])
            if hid in self.refuse:
                ws["broken"] = True
            return None, None
        return 0, {"ok": True, "revision": self.new(ws, branch, [ws["heads"][branch]])}


def _absent(self):
    raise AttributeError("workspace_import")


class NoSetupSim(Sim):
    """A runner Context without workspace_import (an older runner)."""
    workspace_import = property(_absent)


class RealCtx:
    """The slot's real studio CLI (dev binaries) with real process kills, for a bounded development run."""

    def __init__(self, out, bin_dir):
        self.root, self.out_dir, self.bins = EP.REPO, out, bin_dir
        self.excluded = []

    def check(self, *a):
        pass

    def exclude(self, unit, reason):
        self.excluded.append((unit, reason))

    def workspace_import(self, config, source, into, seed):
        r = subprocess.run([str(EP.exe(self.bins, "midigenesis_ws")), "import", str(source), "--into", str(into),
                            "--format", "mgl", "--seed", str(seed), "--json"], capture_output=True, timeout=300)
        return r.returncode, None

    def studio(self, config, program, args, request=None, timeout=300):
        try:
            r = subprocess.run([str(EP.exe(self.bins, "midigenesis_ws")), "studio", *args, "--json"], capture_output=True,
                               timeout=timeout)
        except subprocess.TimeoutExpired:
            return None, None
        try:
            return r.returncode, json.loads(r.stdout.decode("utf-8")) if r.stdout.strip() else None
        except ValueError:
            return r.returncode, None


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r6_e08")
    mod = load()
    mod.RETRY_WAIT = 0.0
    c.expect(mod.N_HISTORIES == 1000 and mod.N_CALIBRATION == 20 and mod.P0 == 0.01 and mod.SEED == 20261203,
             "E08 sizes: 1000 histories, 20 calibration histories, p0 0.01, seeds 20261203 + h")
    s1, s2 = mod.script(20261203, 0), mod.script(20261203, 0)
    ops = [mod.script(20261203 + h, h)[1] for h in range(200)]
    c.expect(s1 == s2 and all(all(o in mod.OPS for o, _ in st) for st in ops) and
             all(not any(o == "merge" for o, _ in st[:i + 1]) or any(o == "branch_commit" for o, _ in st[:i])
                 for st in ops for i in range(len(st))), "history script: reproducible; a merge only after a draft commit")

    def run(setup=True, **kw):
        with tempfile.TemporaryDirectory() as td:
            out = Path(td)
            sim = (Sim if setup else NoSetupSim)(out, **kw)
            res = mod.analyze(sim)
            hj = out / "histories.json"
            return res, sim, (json.loads(hj.read_text(encoding="utf-8")) if hj.is_file() else None)

    res, sim, hj = run()
    pr = res.get("primary", {})
    c.expect(res["outcome"] == "support" and pr["n"] == 1000 and pr["loss_count"] == 0 and
             abs(pr["p_raw"] - 0.99 ** 1000) < 1e-12 and abs(pr["rule_of_three"] - 0.003) < 1e-12,
             f"US1-1 no loss -> support, p = 0.99^1000, rule of three 3/n: {res.get('outcome')} {pr.get('p_raw')}")
    c.expect(0 < pr["mde"] < 0.01 and "holm" not in json.dumps(res).lower(), f"MDE below 0.01; raw p only: {pr['mde']}")
    sec = res["secondary"]
    c.expect(sec["partial_write"]["real_stops"] == 1000 and sec["partial_write"]["rate"] == 1.0 and
             len(hj["histories"]) == 1000, "US2: 1000 real stops, all consistent, histories.json written")
    c.expect(sum(sec["stops_by_op"].values()) == 1000 and all(sec["stops_by_op"].values()),
             f"stops spread over commit, branch commit and merge: {sec['stops_by_op']}")
    c.expect(sec["not_scripted"] == ["autosave (GUI timer)", "promote (needs an assistant candidate)"],
             "autosave and promote named as not scripted")

    res, _, hj = run(lose=("h0007", "h0500"))
    c.expect(res["outcome"] == "contrary" and res["primary"]["k"] == 2 and
             [x["history"] for x in res["primary"]["lost"]] == ["h0007", "h0500"],
             f"US1-2 planted losses -> contrary, listed: {res.get('outcome')} {res['primary'].get('lost')}")
    res, sim, _ = run(catalog=("info", "plan apply"))
    c.expect(res["outcome"] == "not_estimable" and len(sim.calls) == 1, "US1-3 missing commands -> not_estimable")
    res, sim, _ = run(setup=False)
    c.expect(res["outcome"] == "not_estimable" and "workspace_import" in res["reason"],
             "a runner without workspace_import -> not_estimable")
    res, _, _ = run(half=("h0003",), refuse=("h0004",), miss=("h0005", "h0006"))
    pw = res["secondary"]["partial_write"]
    c.expect(pw["undetected_histories"] == ["h0003"] and pw["detected"] == 1 and pw["real_stops"] == 998,
             f"US2-1/2 half-present write undetected and listed; refused reopen detected: {pw}")
    c.expect(res["outcome"] == "contrary" and [x["history"] for x in res["primary"]["lost"]][:1] == ["h0004"] and
             res["secondary"]["missed_kills"] == {"k": 2, "n": 1000},
             "a refused reopen loses its accepted revisions (conservative); missed kills counted, not excluded")

    tree = ast.parse(ANALYSIS.read_text(encoding="utf-8"))
    imports = {n.names[0].name for n in ast.walk(tree) if isinstance(n, (ast.Import, ast.ImportFrom)) and n.names}
    c.expect(not imports & {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"},
             f"no network or process module imported: {sorted(imports)}")

    exe = EP.exe(a.dev_bin or "", "midigenesis_ws")
    if not (a.dev_bin and exe.is_file()):
        print("skip: the real-binary runs need midigenesis_ws, which this build (Qt-free core) does not have")
        return c.done()
    # T008: bounded development run with real process kills (never of record)
    mod.N_HISTORIES, mod.N_CALIBRATION = 6, 3
    with tempfile.TemporaryDirectory() as td:
        ctx = RealCtx(Path(td), Path(a.dev_bin))
        res = mod.analyze(ctx)
        c.expect(res["outcome"] in ("support", "contrary", "null") and res["primary"]["n"] == 6 and not ctx.excluded,
                 f"bounded real run: 6 histories observed: {res.get('outcome')} {res.get('reason')} {ctx.excluded}")
        c.expect(res["primary"]["loss_count"] == 0,
                 f"bounded real run: no accepted revision lost: {res['primary'].get('lost')}")
        print(f"bounded real run (dev, never of record): outcome {res['outcome']}, calibration "
              f"{ {k: round(v, 3) for k, v in res['secondary']['calibration']['median_s'].items()} }, partial writes "
              f"{ {k: v for k, v in res['secondary']['partial_write'].items() if k != 'wilson'} }, missed "
              f"{res['secondary']['missed_kills']}, recovery {res['secondary']['recovery_time_s']}")
    mod.N_HISTORIES, mod.N_CALIBRATION = 1000, 20
    with EP.EntryRoot("E08") as p:
        r, res = p.run(dev_bin=a.dev_bin)
        # The planted root carries no validated_methods.json, so the dry run is refused at the method gate; every
        # method it names must be validated in the repository's file (MG-721), so the run of record passes the gate.
        c.expect(res is not None and res.get("outcome") == "not_run" and "method_not_validated" in res.get("reason", ""),
                 f"planted dry run -> not_run: method_not_validated: {res and res.get('reason')} {r.stdout[-300:]}")
        named = [x.strip() for x in (res or {}).get("reason", "").partition(":")[2].split(",") if x.strip()]
        vm = EP.REPO / "scripts" / "experiments" / "validated_methods.json"
        listed = json.loads(vm.read_text(encoding="utf-8")).get("methods", {}) if vm.is_file() else {}
        unvalidated = [x for x in named if (listed.get(x) or {}).get("status") != "validated"]
        c.expect(named and (not vm.is_file() or not unvalidated),
                 f"every entry method is validated in validated_methods.json (or MG-721 not merged): {named} -> {unvalidated}")
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
