"""research.r6_e49 (MG-805, R6-174): the E49 MGL grammar-fuzz census. The analyze() path runs on a simulated studio CLI
(mg.studio.cli/1 replies of `mgl fuzz` and `mgl roundtrip` with planted findings, short replies and failed calls); the
registered entry then runs through the repository's runner on a planted root with the slot's binaries, bounded to a
few cases per arm and two seed songs (a dry run, never of record; the registered run is started outside ctest).
Offline only."""
import ast
import importlib.util
import json
import os
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
import entry_plant as EP  # noqa: E402

# MG-940/941 (B2): the pre-migration analysis from the oracle export (tests/evidence/entries/m4/CMakeLists.txt)
ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e49" / "analysis.py"
sys.path.insert(0, str(EP.REPO / "scripts" / "experiments"))
SONGS = "tests/fixtures/r6/main/songs"


def load():
    spec = importlib.util.spec_from_file_location("e49_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def ok(result):
    return 0, {"schema": "mg.studio.cli/1", "ok": True, "result": result}


class Sim:
    """A simulated `midigenesis_ws studio`: grammar calls run at most 100 cases (90 valid, 10 invalid), uniform at most
    250, bytes exactly the request. `plants` maps (mode, call number) -> findings or a failure word; `rt` maps a
    document name -> a roundtrip reply (or an exit code)."""

    def __init__(self, tmp, plants=None, rt=None, catalog=("mgl fuzz", "mgl roundtrip"), per_call=None):
        self.out_dir = tmp / "out"
        self.out_dir.mkdir()
        self.root, self.bin_dirs = EP.REPO, {"release": tmp}
        self.plants, self.rt, self.catalog = plants or {}, rt or {}, catalog
        self.per_call = dict({"grammar": 100, "uniform": 250}, **(per_call or {}))
        self.calls, self.excluded, self.n = [], [], {}

    def check(self, *a):
        pass

    def short(self, value):
        return Path(value).name

    def exclude(self, unit, reason):
        self.excluded.append((unit, reason))

    def studio(self, config, program, args, request=None, timeout=300, env=None, cwd=None, label=None):
        assert config == "release" and program == "midigenesis_ws" and request is None, (config, program)
        self.calls.append(list(args))
        if args == ["--help"]:
            return ok({"commands": [{"id": c} for c in self.catalog]})
        if args[:2] == ["mgl", "roundtrip"]:
            name = Path(args[args.index("--mgl") + 1]).name
            r = self.rt.get(name, "holds")
            if isinstance(r, int):
                return r, {"ok": False, "error": {"code": "studio.parse.mgl"}} if r == 4 else None
            props = [{"id": f"P{i}", "outcome": "failed" if r == f"P{i}" else "held", "reason": ""} for i in range(1, 6)]
            return ok({"properties": props, "outcome": "holds" if r == "holds" else "fails"})
        assert args[:2] == ["mgl", "fuzz"], args
        opt = {args[i]: args[i + 1] for i in range(2, len(args) - 1, 2)}
        mode, want, seed = opt["--mode"], int(opt["--cases"]), int(opt["--seed"])
        assert 1 <= want <= 5000 and seed >= 20261203, (want, seed)
        assert ("--mgl" in opt) == (mode == "bytes"), opt
        self.n[mode] = self.n.get(mode, 0) + 1
        plant = self.plants.get((mode, self.n[mode]))
        if plant == "timeout":
            return None, None
        if plant == "crash":
            return 1, None
        if plant == "zero":
            return ok({"mode": mode, "seed": seed, "cases_requested": want, "cases": 0, "findings": 0, "finding_list": [],
                       "outcome": "clean"})
        found = plant or []
        res = {"mode": mode, "seed": seed, "cases_requested": want, "findings": len(found), "finding_list": found,
               "outcome": "findings" if found else "clean"}
        if mode == "bytes":
            res.update(cases=want, parsed=want // 2, compiled=want // 4, refused=want // 4)
        else:
            run = min(want, self.per_call[mode])
            inv = min(10, run)
            res.update(cases=run, valid=run - inv, invalid=inv, production_coverage=0.9, alternative_coverage=0.8)
        return ok(res)


def finding(kind, stage="parse", index=3):
    return {"kind": kind, "stage": stage, "index": index}


def bounded_dry_run(c, dev_bin):
    text = ANALYSIS.read_text(encoding="utf-8")
    c.expect(text.count("TARGET = 20000") == 1, "bounded dry run: the planted analysis has the TARGET line")
    text = text.replace("TARGET = 20000", "TARGET = 40")
    songs = sorted((EP.REPO / SONGS).glob("*.mgl"))[:2]
    files = {f"{SONGS}/{p.name}": None for p in songs}
    with EP.EntryRoot("E49", dict(files, **{"scripts/experiments/e49/analysis.py": text})) as p:
        r, res = p.run(dev_bin=dev_bin)
        good = res is not None and res.get("outcome") in ("support", "contrary")
        c.expect(good, f"bounded dry run: a census outcome: {res and res.get('outcome')} {res and res.get('reason')}"
                       f" {r.stdout[-400:]} {r.stderr[-600:]}")
        if not good:
            return
        sec = res["secondary"]
        c.expect(sec["arms"]["bytes"]["cases"] == 40 and sec["arms"]["grammar"]["cases"] >= 40 and
                 sec["roundtrip"]["documents"] == 2, f"bounded dry run: arms and round-trip ran: {sec['arms']}")
        for name in ("calls.json", "counterexamples.json"):
            c.expect((p.out / name).is_file(), f"bounded dry run: {name} written")
        dev = (p.out / "deviations.md").read_text(encoding="utf-8") if (p.out / "deviations.md").is_file() else ""
        c.expect("5000" in dev and "10 s" in dev, "bounded dry run: deviations.md lists the method notes")
        man = json.loads((p.out / "manifest.json").read_text(encoding="utf-8"))
        c.expect(man.get("mode") == "dry", f"never of record: mode {man.get('mode')}")


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r6_e49")
    mod = load()
    c.expect(mod.TARGET == 20000 and mod.SEED0 == 20261203 and mod.MAX_CASES_PER_CALL == 5000,
             "E49 frozen counts: 20,000 cases per arm, seeds from 20261203, at most 5000 per call")
    ndocs = len(mod.seed_documents(EP.REPO))
    c.expect(ndocs >= 25, f"seed documents: the 24 R6-004 songs plus the stored Round 5 MGL ({ndocs})")

    def run(**kw):
        with tempfile.TemporaryDirectory() as td:
            sim = Sim(Path(td), **kw)
            res = mod.analyze(sim)
            files = {f.name: f.read_text(encoding="utf-8") for f in sim.out_dir.iterdir()}
            return res, sim, files

    res, sim, files = run()  # US1-1
    pr, sec = res["primary"], res["secondary"]
    n = sec["arms"]["grammar"]["cases"] + sec["arms"]["bytes"]["cases"]
    c.expect(res["outcome"] == "support" and pr["estimate"] == 1.0 and pr["failures"] == 0 and pr["n_units"] == n and
             n >= 40000 and abs(pr["rule_of_three_upper"] - 3 / n) < 1e-12,
             f"US1-1 clean census: support, rate 1, bound 3/n: {res.get('outcome')} {pr}")
    c.expect(sec["arms"]["grammar"]["calls"] == 200 and sec["arms"]["uniform"]["calls"] == 80 and
             sec["arms"]["bytes"]["cases"] == 20000 and sec["arms"]["grammar"]["invalid"] == 2000,
             f"successive seeds until 20,000 counted cases; bytes split over the documents: {sec['arms']}")
    bytes_calls = [x for x in sim.calls if x[:4] == ["mgl", "fuzz", "--mode", "bytes"]]
    c.expect(len(bytes_calls) == ndocs, f"one bytes call per seed document ({len(bytes_calls)})")
    c.expect(sec["roundtrip"]["documents"] == ndocs and all(v == 1.0 for v in sec["roundtrip"]["rates"].values()),
             "US2-1 every document holds P1..P5")
    c.expect(sorted(files) == ["calls.json", "counterexamples.json"] and json.loads(files["counterexamples.json"]) == [],
             f"calls.json and an empty counterexamples.json: {sorted(files)}")
    c.expect("p_raw" not in pr and "interval" not in pr and pr["mde"].startswith("not_applicable"), "no p, no interval")
    c.expect(set(sec["unmeasured"]) == set(mod.UNMEASURED) and all(sec["unmeasured"].values()),
             "US3 unmeasured secondaries named with reasons")
    c.expect(sec["expected_code_match"]["rate"] == 1.0 and sec["expected_code_match"]["invalid"] >= 2000,
             f"US3 pooled expected-code match rate: {sec['expected_code_match']}")

    for kind, cls in (("exception", "crashes"), ("timeout", "timeouts"), ("unbounded", "unbounded_diagnostics"),
                      ("disagreement", "rejected_grammar_sentences"), ("roundtrip", "non_idempotent_formats"),
                      ("weird", None)):  # US1-2, US1-3
        res, _, files = run(plants={("grammar", 7): [finding(kind, index=11)]})
        ce = json.loads(files["counterexamples.json"])
        c.expect(res["outcome"] == "contrary" and len(ce) == 1 and ce[0]["seed"] == 20261209 and ce[0]["index"] == 11 and
                 ce[0]["arm"] == "grammar" and ce[0]["kind"] == kind,
                 f"US1 planted {kind} -> contrary, listed with arm, seed, index: {res.get('outcome')} {ce}")
        if cls:
            c.expect(res["secondary"]["predicate"][cls] == 1, f"{kind} counted under {cls}")
        failing = kind in ("exception", "timeout", "unbounded", "weird")
        c.expect((res["primary"]["failures"] == 1) == failing and
                 (res["primary"]["rule_of_three_upper"] is None) == failing,
                 f"{kind}: primary failure {'counted' if failing else 'not counted'}: {res['primary']}")
    res, _, _ = run(plants={("uniform", 3): [finding("unsanitized", "format")]})
    c.expect(res["outcome"] == "contrary" and res["primary"]["failures"] == 0,
             "an ablation-arm failure makes the census contrary but stays out of the arm 1-3 primary")
    res, _, _ = run(plants={("grammar", 2): [finding("expectation", "label"), finding("expectation", "label", 4)]})
    m = res["secondary"]["expected_code_match"]
    c.expect(res["outcome"] == "support" and m["misses"] == 2 and m["rate"] < 1.0,
             f"US3 expectation misses are a secondary only: {res.get('outcome')} {m}")

    for plant, why in (("timeout", "timeout"), ("crash", "exit 1")):  # US1-4
        res, sim, _ = run(plants={("bytes", 2): plant})
        c.expect(res["outcome"] == "not_estimable" and "incomplete" in res["reason"] and len(sim.excluded) == 1 and
                 why in sim.excluded[0][1] and res["coverage"], f"US1-4 excluded call ({plant}) -> incomplete")
    res, _, _ = run(per_call={"grammar": 0}, plants={("grammar", 1): "zero"})
    c.expect(res["outcome"] == "not_estimable" and "grammar" in res["reason"], f"an arm short of its count: {res}")
    res, _, _ = run(catalog=("mgl fuzz",))
    c.expect(res["outcome"] == "not_estimable" and "mgl roundtrip" in res["reason"], "missing command named")

    first = Path(mod.seed_documents(EP.REPO)[0]).name
    res, _, files = run(rt={first: "P2"})  # US2-2
    ce = json.loads(files["counterexamples.json"])
    c.expect(res["outcome"] == "contrary" and res["secondary"]["predicate"]["non_idempotent_formats"] == 1 and
             ce[0]["document"].endswith(first) and ce[0]["property"] == "P2", f"US2-2 failed P2 named: {ce}")
    res, _, _ = run(rt={first: 4})
    c.expect(res["outcome"] == "support" and res["secondary"]["roundtrip"]["not_loadable"] == [first],
             f"a document that does not load is listed, not a failure: {res['secondary']['roundtrip']}")

    tree = ast.parse(ANALYSIS.read_text(encoding="utf-8"))
    names = {n.names[0].name for n in ast.walk(tree) if isinstance(n, ast.Import)} | \
            {n.module for n in ast.walk(tree) if isinstance(n, ast.ImportFrom)}
    c.expect(not names & {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"},
             f"no network or process module imported: {sorted(n for n in names if n)}")
    c.expect(any("5000" in d for d in mod.DEVIATIONS) and any("10 s" in d for d in mod.DEVIATIONS),
             "DEVIATIONS lists the call cap and the time budget")

    if not (a.dev_bin and (Path(a.dev_bin) / "midigenesis_ws.exe").is_file()):  # Qt-free core build: no studio CLI
        print("skip: the real-entry dry run needs midigenesis_ws, which this build (Qt-free core) does not have")
        return c.done()
    bounded_dry_run(c, a.dev_bin)
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
