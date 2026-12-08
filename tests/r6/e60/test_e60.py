"""research.r6_e60 (MG-816, R6-225): the E60 stale-base refusal census. The frozen cases.json is checked against
make_cases(); analyze() runs on a simulated workspace CLI (planted defects: a stale disjoint edit that commits, a
refused control, a crash); the registered entry then runs, bounded to one workspace and one case per class, through the
repository's runner on a planted root with the slot's binaries (a dry run, never of record). Offline only."""
import ast
import importlib.util
import json
import os
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
import entry_plant as EP  # noqa: E402

# MG-947 (B2): the pre-migration analysis from the oracle export (tests/evidence/entries/m7/CMakeLists.txt)
ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e60" / "analysis.py"
sys.path.insert(0, str(EP.REPO / "scripts" / "experiments"))


def load():
    spec = importlib.util.spec_from_file_location("e60_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


class Sim:
    """A simulated workspace host: each workspace has a head counter and ten notes. `stale_commits` lets a stale edit
    of a note other than the last committed one commit (a planted defect); `refuse_control` refuses the n-th case edit
    made against the current head (intervening edits not counted); `crash` crashes the edit of that case tag."""

    def __init__(self, tmp, stale_commits=False, refuse_control=None, crash=None, import_fails=None, one_note=None):
        self.out_dir = tmp / "out"
        self.out_dir.mkdir()
        self.root, self.bin_dirs = EP.REPO, {"release": tmp}
        self.stale_commits, self.refuse_control, self.crash = stale_commits, refuse_control, crash
        self.import_fails, self.ws, self.calls, self.excluded, self.head_edits = import_fails, {}, [], [], 0
        self.one_note = one_note

    def check(self, *a):
        pass

    def exclude(self, unit, reason):
        self.excluded.append((unit, reason))

    def workspace_import(self, config, source, into, seed):
        assert config == "release" and seed == 20261203 and Path(source).is_file()
        if Path(source).stem == self.import_fails:
            return 5, {"ok": False, "error": {"code": "ws.import.invalid"}}
        Path(into).mkdir(parents=True)
        n = 1 if Path(source).stem == self.one_note else 10  # note 10 is locked
        self.ws[str(into)] = {"head": 1, "notes": {i: 64 for i in range(10 - n + 1, 11)} if n == 1 else
                              {i: 64 for i in range(1, 11)}, "last": None}
        return 0, {"ok": True}

    def studio(self, config, program, args, request=None, timeout=300, env=None, cwd=None, label=None):
        assert config == "release" and program == "midigenesis_ws"
        self.calls.append(list(args))
        w = self.ws[args[args.index("--project") + 1]]
        if args[0] == "info":
            return 0, {"ok": True, "result": {"head": {"revision": f"rev{w['head']}"}}}
        if args[0] == "snapshot":
            notes = [[i, 0, 60, 60, v, 0, i == 10, ""] for i, v in sorted(w["notes"].items())]
            Path(args[args.index("--out") + 1]).write_text(json.dumps(
                {"tracks": [{"locked": False, "notes": notes}, {"locked": True, "notes": [[99, 0, 1, 1, 1, 0, False, ""]]}]}),
                encoding="utf-8")
            return 0, {"ok": True, "result": {}}
        assert args[:2] == ["edit", "apply"], args
        ops = Path(args[args.index("--ops") + 1])
        op = json.loads(ops.read_text(encoding="utf-8"))[0]
        assert op["op"] == "modify" and op["note"] in w["notes"] and op["note"] != 10 and op["velocity"] != w["notes"][op["note"]]
        if self.crash and ops.stem == f"ops-{self.crash}":
            return 3221225477, None
        base = args[args.index("--base-revision") + 1]
        if base == f"rev{w['head']}":
            self.head_edits += not ops.stem.endswith("-intervening")
            if self.head_edits == self.refuse_control and not ops.stem.endswith("-intervening"):
                return 7, {"ok": False, "error": {"code": "ws.service.locked"}}
        elif not (self.stale_commits and op["note"] != w["last"]):
            return 7, {"ok": False, "error": {"code": "ws.service.stale"}}
        w["notes"][op["note"]], w["head"], w["last"] = op["velocity"], w["head"] + 1, op["note"]
        return 0, {"ok": True, "result": {"revision": f"rev{w['head']}"}}


BOUNDS = [('SONG_IDS = [f"main-{n:02d}" for n in (1, 4, 7, 10, 13, 16, 19, 22)]', 'SONG_IDS = ["main-01"]'),
          ("PER_CLASS = 5", "PER_CLASS = 1")]


def bounded_dry_run(c, dev_bin, mod):
    text = ANALYSIS.read_text(encoding="utf-8")
    for old, new in BOUNDS:
        c.expect(text.count(old) == 1, f"bounded dry run: the planted analysis has the line to bound: {old}")
        text = text.replace(old, new)
    cases = json.dumps(mod.make_cases(["main-01"], 1), indent=1, sort_keys=True) + "\n"
    files = {"scripts/experiments/e60/analysis.py": text, "scripts/experiments/e60/cases.json": cases.encode("utf-8"),
             "tests/fixtures/r6/main/songs/main-01.mgl": None}
    with EP.EntryRoot("E60", files) as p:
        r, res = p.run(dev_bin=dev_bin)
        ok = res is not None and res.get("outcome") == "support"
        c.expect(ok, f"bounded dry run: support (the product refuses both stale cases, commits the control): "
                     f"{res and res.get('outcome')} {res and res.get('reason')} {r.stdout[-400:]} {r.stderr[-600:]}")
        if not ok:
            return
        sec = res["secondary"]
        c.expect(res["primary"]["estimate"] == 1.0 and sec["stale_conflict_refusal"]["rate"] == 1.0 and
                 sec["control_commit"]["rate"] == 1.0 and sec["refusal_codes"]["stale_disjoint"] == {"ws.service.stale": 1},
                 f"bounded dry run: 1/1 refused with ws.service.stale, control committed: {sec}")
        kinds = {x.get("kind") for x in p.attempts()}
        c.expect("setup" in kinds, f"bounded dry run: the workspace import is an attempt of kind setup: {kinds}")
        c.expect((p.out / "cases-result.json").is_file() and (p.out / "cases.json").is_file(),
                 "bounded dry run: cases-result.json and the cases.json copy written")
        man = json.loads((p.out / "manifest.json").read_text(encoding="utf-8"))
        c.expect(man.get("mode") == "dry", f"never of record: mode {man.get('mode')}")


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r6_e60")
    mod = load()
    frozen = json.loads(mod.CASES.read_text(encoding="utf-8"))
    c.expect(frozen == mod.make_cases(), "cases.json is the frozen output of make_cases()")
    cs = frozen["cases"]
    c.expect(len(cs) == 120 and len({x["workspace"] for x in cs}) == 8 and
             all(sum(1 for x in cs if x["workspace"] == w and x["class"] == k) == 5
                 for w in mod.SONG_IDS for k in mod.CLASSES), "120 cases: 8 workspaces x 3 classes x 5")
    orders = {w: [x["class"] for x in cs if x["workspace"] == w] for w in mod.SONG_IDS}
    c.expect(len({tuple(o) for o in orders.values()}) > 1, "class order randomised per workspace")
    mod.SONG_IDS = ["main-01", "main-04"]
    mod.make_cases.__defaults__ = (["main-01", "main-04"], 2)

    def run(**kw):
        with tempfile.TemporaryDirectory() as td:
            sim = Sim(Path(td), **kw)
            orig = mod.CASES
            mod.CASES = Path(td) / "cases.json"
            mod.CASES.write_text(json.dumps(mod.make_cases()), encoding="utf-8")
            try:
                res = mod.analyze(sim)
            finally:
                mod.CASES = orig
            rows = json.loads((sim.out_dir / "cases-result.json").read_text(encoding="utf-8")) \
                if (sim.out_dir / "cases-result.json").is_file() else []
            return res, sim, rows

    res, sim, rows = run()  # US1-1
    sec = res["secondary"]
    c.expect(res["outcome"] == "support" and res["primary"]["estimate"] == 1.0 and res["primary"]["n_units"] == 4 and
             sec["stale_conflict_refusal"]["rate"] == 1.0 and sec["control_commit"]["rate"] == 1.0,
             f"US1-1 design holds: stale refused, control committed: {res.get('outcome')} {res.get('reason')}")
    c.expect(sec["refusal_codes"] == {"control": {}, "stale_disjoint": {"ws.service.stale": 4},
                                      "stale_conflict": {"ws.service.stale": 4}} and
             sec["per_workspace"]["main-04"] == {"control": 2, "stale_disjoint": 2, "stale_conflict": 2} and len(rows) == 12,
             f"refusal codes per class and counts per workspace: {sec['refusal_codes']}")
    c.expect("p_raw" not in res["primary"] and res["primary"]["mde"].startswith("not_applicable"), "no p, no interval")
    c.expect(not any("99" in json.dumps(x) for x in sim.calls if x[:2] == ["edit", "apply"]),
             "locked notes and locked tracks are never edited")
    res, _, _ = run(stale_commits=True)  # US1-2
    c.expect(res["outcome"] == "contrary" and res["primary"]["estimate"] == 0.0 and
             res["secondary"]["stale_conflict_refusal"]["rate"] == 1.0 and "defect" in res["reason"],
             f"US1-2 a stale disjoint edit commits -> contrary, defect named: {res.get('reason')}")
    res, _, _ = run(refuse_control=1)
    c.expect(res["outcome"] == "contrary" and res["secondary"]["control_commit"]["rate"] < 1.0,
             "a refused control -> contrary")
    case = next(x["case"] for x in mod.make_cases()["cases"] if x["class"] == "stale_disjoint")
    res, sim, _ = run(crash=case)  # US1-3
    c.expect(res["outcome"] == "not_estimable" and sim.excluded == [(case, "crash exit 3221225477")],
             f"crash excluded, listed, incomplete census: {sim.excluded}")
    res, _, rows = run(import_fails="main-04")
    c.expect(res["outcome"] == "not_estimable" and sum(r["status"] != "observed" for r in res["coverage"]) == 6,
             "a failed workspace import leaves its cases not observed")
    res, sim, _ = run(one_note="main-01")
    c.expect(res["outcome"] == "not_estimable" and
             sum(r["status"].startswith("not_observed: no head or fewer than two") for r in res["coverage"]) == 6 and
             not any(x[:2] == ["edit", "apply"] and "ws-main-01" in json.dumps(x) for x in sim.calls),
             "a workspace with fewer than two editable notes leaves its cases not observed, nothing edited")

    tree = ast.parse(ANALYSIS.read_text(encoding="utf-8"))
    names = {n.names[0].name for n in ast.walk(tree) if isinstance(n, ast.Import)} | \
            {n.module for n in ast.walk(tree) if isinstance(n, ast.ImportFrom)}
    c.expect(not names & {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"},
             f"no network or process module imported: {sorted(n for n in names if n)}")
    mod2 = load()
    if not (a.dev_bin and (Path(a.dev_bin) / "midigenesis_ws.exe").is_file()):  # Qt-free core build: no studio CLI
        print("skip: the real-entry dry run needs midigenesis_ws, which this build (Qt-free core) does not have")
        return c.done()
    bounded_dry_run(c, a.dev_bin, mod2)
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
