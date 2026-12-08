"""research.r6_e41 (MG-798, R6-143): E41 metamorphic census. The analyze() path runs on a simulated studio CLI
(planted metric-census runs of every kind and a planted canary) with planted MG-715 verdict tables; the registered
entry then runs through the repository's runner on a planted root with the slot's binaries, bounded to a few cases
(a dry run, never of record). Offline only."""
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
ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e41" / "analysis.py"
sys.path.insert(0, str(EP.REPO / "scripts" / "experiments"))
import oracle_runner  # noqa: E402  (MG-963: moved runner names from the evidence.r7_oracle_runner export)
import freeze  # noqa: E402

RELATIONS = ("transpose", "time_shift:bars", "track_reorder")
METRICS = ("harmony.a", "harmony.b", "rhythm.c", "melody.d")
# MAC-TEST-039: a planted counterexample folder that is absolute on every platform (C:/x on Windows, /x elsewhere), as
# the studio reports absolute paths; "C:/x" is relative off Windows, where Context.short keeps the whole string.
PLANTED_DIR = Path(os.path.abspath(os.sep)) / "x"


def load():
    spec = importlib.util.spec_from_file_location("e41_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def ok(result, code=0):
    return code, {"schema": "mg.studio.cli/1", "ok": code == 0, "result": result}


def run_row(metric, relation, kind="invariant", passed=1000, violations=0, unknown=0, inapplicable=None, identity=3):
    ce = {"case_seed": "77", "notes": 2, "original_notes": 33} if violations else None
    return {"metric": metric, "relation": relation, "kind": kind, "cases": 1000, "applied": 1000 - unknown,
            "passed": passed, "violations": violations, "unknown": unknown, "not_checkable": 0,
            "inapplicable": inapplicable or {}, "identity": identity, "counterexample": ce,
            "counterexample_files": [(PLANTED_DIR / f"{metric}__{relation.replace(':', '_')}.mgl").as_posix()]
                                    if violations else []}


class Sim:
    def __init__(self, tmp, violate=None, canary_flagged=True, skipped=(), unchecked=None, catalog=True, crash=None,
                 suites=None):
        self.out_dir = tmp / "out"
        self.out_dir.mkdir()
        self.root = tmp / "root"
        self.bin_dirs, self.fallback_active = {"release": tmp}, False
        for s, rows in (suites or {"engines": [{"component": "e1", "relation": "transpose_equivariant",
                                                "verdict": "holds", "cases": 2, "applied": 2}],
                                   "analyzers": [], "export": []}).items():
            p = self.root / f"tests/r6/metamorphic/{s}/verdicts.json"
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_text(json.dumps({"schema": "x", "verdicts": rows}), encoding="utf-8")
        self.violate, self.canary_flagged, self.skipped = violate, canary_flagged, list(skipped)
        self.unchecked, self.catalog, self.crash = unchecked, catalog, crash
        self.calls, self.excluded, self.checks = [], [], []

    def check(self, *a):
        self.checks.append(a)

    def exclude(self, unit, reason):
        self.excluded.append((unit, reason))

    def short(self, value):
        return Path(value).name

    def studio(self, config, program, args, request=None, timeout=300, env=None, cwd=None, label=None):
        assert config == "release" and program == "midigenesis_ws" and request is None
        self.calls.append(list(args))
        if args == ["--help"]:
            return ok({"commands": [{"id": "validity metamorphic"}] if self.catalog else []})
        assert args[:2] == ["validity", "metamorphic"] and args[args.index("--seed") + 1] == "20261203"
        if "--component" in args:
            if self.crash == "canary":
                return 1, None
            n = int(self.canary_flagged)
            return ok({"outcome": "violations" if n else "pass", "runs": [],
                       "totals": {"violation_pairs": n, "pairs": 1}})
        assert args[args.index("--cases") + 1] == "1000" and Path(args[args.index("--out") + 1]).is_dir()
        runs = []
        for m in METRICS:
            for r in RELATIONS:
                if (m, r) == self.violate:
                    runs.append(run_row(m, r, passed=999, violations=1))
                elif (m, r) == self.unchecked:
                    runs.append(run_row(m, r, passed=0, unknown=1000))
                else:
                    runs.append(run_row(m, r, inapplicable={"tempo_scale.not_invertible": 5} if r == "transpose"
                                        else None))
        runs.append(run_row("melody.d", "velocity_scale", kind="undeclared"))
        runs.append(run_row("rhythm.c", "tempo_scale", kind="known-change"))
        bad = sum(x["violations"] > 0 for x in runs)
        return ok({"outcome": "violations" if bad else "incomplete" if self.unchecked or self.skipped else "pass",
                   "cases": 1000, "seed": "20261203", "runs": runs, "skipped": self.skipped,
                   "manifest": {"relation_declarations_sha256": "ab" * 32, "metric_registry_size": 124}})


def bounded_dry_run(c, dev_bin):
    text = ANALYSIS.read_text(encoding="utf-8")
    c.expect(text.count("CASES = 1000") == 1, "bounded dry run: the planted analysis has the CASES line")
    files = {rel: None for rel in load().SUITES.values()}
    files["scripts/experiments/e41/analysis.py"] = text.replace("CASES = 1000", "CASES = 3")
    with EP.EntryRoot("E41", files) as p:
        r, res = p.run(dev_bin=dev_bin)
        good = res is not None and res.get("outcome") in ("support", "contrary")
        c.expect(good, f"dry run: the real E41 entry completes: {res and res.get('outcome')} {res and res.get('reason')} "
                       f"{r.stdout[-400:]} {r.stderr[-600:]}")
        if not good:
            return
        pr, sec = res["primary"], res["secondary"]
        c.expect(pr["declared"] > 500 and sec["canary"]["flagged"] and len(sec["by_relation"]) >= 8,
                 f"dry run: declared pairs, canary flagged, relations: {pr['declared']} {sorted(sec['by_relation'])}")
        c.expect(all(v.get("sha256") for v in sec["components"].values()) and
                 len(sec["declarations_sha256"] or "") == 64, "dry run: component tables and declarations pinned")
        c.expect((p.out / "pairs.json").is_file(), "dry run: pairs.json written")
        man = json.loads((p.out / "manifest.json").read_text(encoding="utf-8"))
        c.expect(man.get("mode") == "dry", f"never of record: mode {man.get('mode')}")


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r6_e41")
    mod = load()
    reg = json.loads((EP.REPO / "scripts/experiments/multiplicity_registry.json").read_text(encoding="utf-8"))
    entry = freeze.load(EP.REPO)[0]["E41"]
    c.expect(mod.CASES == 1000 and mod.SEED == 20261203 and not entry.confirmatory,
             "E41 settings: 1,000 generated cases per pair, seed 20261203; a check (no confirmatory method)")

    def run(**kw):
        with tempfile.TemporaryDirectory() as td:
            sim = Sim(Path(td), **kw)
            res = mod.analyze(sim)
            pf = sim.out_dir / "pairs.json"
            return res, sim, json.loads(pf.read_text(encoding="utf-8")) if pf.is_file() else None, \
                oracle_runner.load().validate(res, entry, reg)

    res, sim, pairs, probs = run()  # US1-1
    pr, sec = res["primary"], res["secondary"]
    c.expect(res["outcome"] == "support" and pr["estimate"] == 1.0 and pr["declared"] == 12 and pr["held"] == 12 and
             pr["detectable_rate_nominal"] == 0.003 and pr["detectable_rate_max"] == 0.003 and probs == [],
             f"US1-1 every declared pair holds, canary flagged: support, share 1, rate 0.003: {res['outcome']} {pr}")
    c.expect(len(pairs) == 14 and sec["outside_primary"] == {"undeclared": 1, "known-change": 1},
             "pairs.json lists every pair; undeclared and known-change stay outside the primary")
    c.expect(sec["inapplicable"] == {"tempo_scale.not_invertible": 20} and sec["identity_cases"]["transpose"] == 12 and
             sec["by_family"]["harmony"]["held"] == 6 and sec["by_relation"]["transpose"]["held"] == 4,
             f"US2 inapplicable reasons, identity cases, per family and relation: {sec['inapplicable']}")
    c.expect(sec["components"]["engines"]["verdicts"] == {"holds": 1} and len(sec["components"]["engines"]["sha256"])
             == 64 and sec["declarations_sha256"] == "ab" * 32, "component tables and declarations pinned")

    res, _, _, probs = run(violate=("rhythm.c", "time_shift:bars"))  # US1-2
    v = res["secondary"]["violations"]
    c.expect(res["outcome"] == "contrary" and v == [{"metric": "rhythm.c", "relation": "time_shift:bars",
                                                     "case_seed": "77", "notes": 2, "original_notes": 33,
                                                     "files": ["rhythm.c__time_shift_bars.mgl"]}] and probs == [],
             f"US1-2 one violation named with seed, size and file: contrary: {v}")
    res, _, _, _ = run(canary_flagged=False)  # US1-3
    c.expect(res["outcome"] == "not_estimable" and "negative control" in res["reason"], f"US1-3: {res.get('reason')}")
    res, _, _, _ = run(skipped=["melody.x"])  # US1-4
    c.expect(res["outcome"] == "not_estimable" and "skipped 1 metric" in res["reason"], f"US1-4: {res.get('reason')}")
    res, _, _, _ = run(unchecked=("melody.d", "transpose"))
    c.expect(res["outcome"] == "support" and res["primary"]["unchecked"] == 1 and res["primary"]["held"] == 11 and
             res["secondary"]["product_outcome"] == "incomplete",
             "an unchecked pair (all unknown) is neither a pass nor a violation and does not void the census")
    res, _, _, _ = run(suites={"engines": [{"component": "e2", "relation": "transpose_equivariant", "verdict": "fails",
                                            "cases": 2, "applied": 2}], "analyzers": [], "export": []})  # US2
    c.expect(res["outcome"] == "contrary" and res["primary"]["component_fails"] == 1 and
             res["secondary"]["component_fails"][0]["component"] == "e2", "a recorded engine fail is a violation")
    res, _, _, probs = run(catalog=False)
    c.expect(res["outcome"] == "not_estimable" and probs == [], "missing command")
    res, sim, _, probs = run(crash="canary")
    c.expect(res["outcome"] == "not_estimable" and len(sim.excluded) == 1 and probs == [], "an excluded canary call")

    tree = ast.parse(ANALYSIS.read_text(encoding="utf-8"))
    names = {n.names[0].name for n in ast.walk(tree) if isinstance(n, ast.Import)} | \
            {n.module for n in ast.walk(tree) if isinstance(n, ast.ImportFrom)}
    c.expect(not names & {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"},
             f"no network or process module imported: {sorted(x for x in names if x)}")
    c.expect(len(mod.DEVIATIONS) == 4, "DEVIATIONS lists the four method notes")

    if not (a.dev_bin and EP.exe(a.dev_bin, "midigenesis_ws").is_file()):
        print("skip: the real-entry dry run needs midigenesis_ws, which this build (Qt-free core) does not have")
        return c.done()
    bounded_dry_run(c, a.dev_bin)
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
