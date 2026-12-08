"""research.r6_e51 (MG-808, R6-179 pre-build): the E51 theory-checker analysis. analyze() runs on a simulated studio CLI
over the committed development split (version 1 fixtures) with planted outcomes; the registered entry then runs through
the repository's runner on a planted root with the slot's binaries, bounded to two passages per rule and one song
(a dry run, never of record). Offline only; the test split and out/r6-holdout are never read."""
import ast
import importlib.util
import json
import os
import shutil
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
import entry_plant as EP  # noqa: E402

# MG-940/941 (B2): the pre-migration analysis from the oracle export (tests/evidence/entries/m4/CMakeLists.txt)
ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e51" / "analysis.py"
DEV = "tests/r6/theory/fixtures/dev"
SONG_DIR = "tests/fixtures/r6/main/songs"


def load():
    spec = importlib.util.spec_from_file_location("e51_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


class Sim:
    """A simulated studio CLI answering with the construction labels, with planted faults:
    miss (rule never reported), extra (passage id -> one invented vl.range finding), commands (catalog present)."""

    def __init__(self, tmp, miss=None, extra=None, commands=True):
        self.root, self.out_dir = EP.REPO, tmp / "out"
        self.out_dir.mkdir()
        self.miss, self.extra, self.commands = miss, extra or {}, commands
        self.calls, self.excluded = [], []
        self.labels = {}
        for p in (EP.REPO / DEV).glob("*.label.json"):
            lab = json.loads(p.read_text(encoding="utf-8"))
            self.labels[lab["files"]["notes"]] = lab
            if lab["files"].get("mgl"):
                self.labels[lab["files"]["mgl"]] = lab

    def check(self, *a):
        pass

    def exclude(self, unit, reason):
        self.excluded.append((unit, reason))

    def studio(self, config, program, args, request=None, timeout=300):
        assert program == "midigenesis_ws" and config == "release"
        self.calls.append(list(args))
        if args == ["--help"]:
            ids = ["theory check", "theory export-notes"] if self.commands else ["info"]
            return 0, {"ok": True, "result": {"commands": [{"id": i} for i in ids]}}
        if args[:2] == ["theory", "export-notes"]:  # a song: realised as a fixed dev note list
            out = Path(args[args.index("--out") + 1])
            shutil.copyfile(EP.REPO / DEV / "we-6b.notes.json", out)
            return 0, {"ok": True, "result": {"notes_sha256": "x"}}
        src = Path(args[args.index("--notes" if "--notes" in args else "--input") + 1])
        rules = args[args.index("--rules") + 1].split(",")
        lab = self.labels.get(src.name)
        found = [f for f in (lab["expected"] if lab else []) if f["rule_id"] in rules and f["rule_id"] != self.miss]
        if lab and lab["passage_id"] in self.extra and "vl.range" in rules:
            found.append(dict(self.extra[lab["passage_id"]]))
        if "--input" in args:
            return 0, {"ok": True, "result": {"families": {"cadence": {"chord_map": {"findings": found},
                                                                       "realised_notes": {"findings": []}}}}}
        return 0, {"ok": True, "result": {"families": {"voice": {"findings": found}}}}


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r6_e51")
    mod = load()
    c.expect(mod.SPLIT == "test" and len(mod.RULES) == 9 and mod.PASS == 0.90 and mod.RESAMPLES == 10000 and
             mod.BOOT_SEED == 20261203 and len(mod.SONGS) == 24 and len(mod.SONG_SEEDS) == 3 and mod.LIMIT is None,
             "E51 frozen settings: test split, nine rules, 0.90 bar, 10,000 resamples, seed 20261203, 24 songs x 3 seeds")
    mod.SPLIT, mod.RESAMPLES, mod.SONGS, mod.SONG_SEEDS = "dev", 200, ["main-01", "main-02"], [20261203]

    def run(**kw):
        with tempfile.TemporaryDirectory() as td:
            sim = Sim(Path(td), **kw)
            res = mod.analyze(sim)
            dj = sim.out_dir / "disagreements.json"
            return res, sim, (json.loads(dj.read_text(encoding="utf-8")) if dj.is_file() else None)

    res, sim, dis = run()  # US1-1: a perfect product
    pr = res.get("primary", {}).get("per_rule", {})
    perfect = all(pr[r]["product"]["precision"] == 1 and pr[r]["product"]["recall"] == 1 for r in mod.RULES)
    c.expect(perfect, "US1-1 perfect product: precision = recall = 1 for all nine rules")
    lo, hi = mod.stats.wilson(pr["vl.range"]["product"]["tp"], pr["vl.range"]["product"]["tp"])
    c.expect(pr["vl.range"]["product"]["recall_ci"] == [lo, hi], "US1-1 Wilson bounds from the observed counts")
    c.expect(res["outcome"] in ("support", "null") and not res.get("reason", "").startswith("rule"),
             f"US1-1 outcome support or null (dev counts may leave a rule undetermined): {res['outcome']} "
             f"{res.get('reason')}")
    ctl = res.get("primary", {}).get("controls", {})
    c.expect(all(v != "holds" for side in ctl.values() for v in side.values()) and ctl.get("strict"),
             "US1-3 both controls outside the passing range")
    c.expect(isinstance(dis, dict) and "counts" in dis and "songs" in dis, "disagreements.json written")
    cad = [x for x in sim.calls if "--input" in x and x[:2] == ["theory", "check"]]
    c.expect(cad and all(x[x.index("--rules") + 1] == "cad.type" for x in cad) and
             not any("cad.type" in x[x.index("--rules") + 1] for x in sim.calls if "--notes" in x),
             "cad.type from the MGL file (--input), voice rules from --notes")
    sec = res["secondary"]
    c.expect({"HC", "PAC"} <= set(sec["cadence_subtypes"]) and sec["cadence_subtypes"]["HC"]["recall"] == 1,
             f"cad.type per subtype: {sorted(sec['cadence_subtypes'])}")
    c.expect(all(v["agree"] == v["candidates"] > 0 for v in sec["three_way_agreement"].values()),
             "three-way agreement per rule: all agree on a perfect product")
    c.expect(res["primary"].get("mde", "").startswith("not_applicable") and "p_raw" not in res["primary"],
             "check: no test, no p")

    res, _, _ = run(miss="vl.voice_crossing")  # US1-2
    c.expect(res["outcome"] == "contrary" and "vl.voice_crossing" in res.get("reason", ""),
             f"US1-2 a missed rule fails and is named: {res['outcome']} {res.get('reason')}")
    saved = mod.PASS
    mod.PASS = 0.0  # every scorer passes: the permissive control lands inside the passing range
    res, _, _ = run()
    mod.PASS = saved
    c.expect(res["outcome"] == "not_estimable" and "control" in res.get("reason", ""),
             f"US1-3 a control inside the passing range voids the scoring: {res.get('reason')}")
    res, sim, _ = run(commands=False)
    c.expect(res["outcome"] == "not_estimable" and len(sim.calls) == 1, "missing theory commands -> not_estimable")

    # US2-1: an invented product finding the detector does not find is a product error.
    pid = "rg.above-chorale-k00maj-0001"
    with tempfile.TemporaryDirectory(prefix="mg-e51-") as labs_tmp:  # chore C11: removed on exit
        labs = {lab["passage_id"] for lab in Sim(Path(labs_tmp)).labels.values()}
    pid = pid if pid in labs else sorted(p for p in labs if p.startswith("rg."))[0]
    fake = {"rule_id": "vl.range", "subtype": "above", "voices": ["S"], "tick": 99999, "evidence": {}, "tracks": [0]}
    res, _, dis = run(extra={pid: fake})
    hit = [d for d in dis["labelled"] if d["unit"] == pid and d["product"] and not d["reference"]]
    c.expect(hit and all(d["category"] == "product_error" for d in hit), f"US2-1 planted product false positive: {hit}")
    c.expect(dis["counts"].get("labelled/product_error", 0) >= 1, "US2-1 counted in disagreements.json")
    real_ref = mod.reference
    try:  # a reference that misses every vl.range finding: reference errors
        class Blind:
            def check(self, doc, version=1):
                r = real_ref().check(doc, version=version)
                r["findings"] = [f for f in r["findings"] if f["rule_id"] != "vl.range"]
                return r
        mod.reference = Blind
        res, _, dis = run()
    finally:
        mod.reference = real_ref
    c.expect(dis["counts"].get("labelled/reference_error", 0) >= 1 and
             res["secondary"]["reference"]["vl.range"]["recall"] == 0, "US2 a planted reference miss is a reference error")
    c.expect(mod.category(True, True, False) == "definition_difference" and
             mod.category(False, False, True) == "definition_difference", "product and reference agree: definition difference")
    k = mod.kappa([(True, True), (True, False), (False, False), (False, False)])
    c.expect(abs(k - 0.5) < 1e-12, f"kappa on a hand-computed 2x2 table (0.5): {k}")
    c.expect(mod.kappa([(True, True), (False, False)]) == 1.0, "kappa of perfect agreement is 1")

    tree = ast.parse(ANALYSIS.read_text(encoding="utf-8"))
    names = {n.names[0].name for n in ast.walk(tree) if isinstance(n, (ast.Import, ast.ImportFrom)) and n.names} | \
            {n.module for n in ast.walk(tree) if isinstance(n, ast.ImportFrom)}
    c.expect(not names & {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl", "multiprocessing"},
             f"no network or process module imported: {sorted(n for n in names if n)}")

    if not (a.dev_bin and (Path(a.dev_bin) / "midigenesis_ws.exe").is_file()):
        print("skip: the real-entry dry run needs midigenesis_ws, which this build (Qt-free core) does not have")
        return c.done()
    # T008: the bounded dry run of the registered entry (dev split, two passages per rule, one song, one seed).
    text = ANALYSIS.read_text(encoding="utf-8")
    bounds = [('SPLIT = "test"', 'SPLIT = "dev"'), ("LIMIT = None", "LIMIT = 2"),
              ('SONGS = [f"main-{n:02d}" for n in range(1, 25)]', 'SONGS = ["main-01"]'),
              ("SONG_SEEDS = [20261203, 20261204, 20261205]", "SONG_SEEDS = [20261203]"),
              ("RESAMPLES, BOOT_SEED = 10000, 20261203", "RESAMPLES, BOOT_SEED = 200, 20261203")]
    for old, new in bounds:
        c.expect(text.count(old) == 1, f"bounded dry run: the planted analysis has the line to bound: {old}")
        text = text.replace(old, new)
    files = {"scripts/experiments/e51/analysis.py": text, f"{SONG_DIR}/main-01.mgl": None,
             "tests/r6/theory/fixtures/manifest.json": None}
    for p in (EP.REPO / DEV).iterdir():
        files[f"{DEV}/{p.name}"] = None
    with EP.EntryRoot("E51", files) as p:
        r, res = p.run(dev_bin=a.dev_bin)
        c.expect(res is not None and res.get("outcome") in ("support", "null", "contrary", "not_estimable"),
                 f"bounded dry run: a valid result: {res and res.get('outcome')} {r.stdout[-400:]} {r.stderr[-400:]}")
        print(f"dry run (not of record): outcome {res and res.get('outcome')}: {res and res.get('reason')}")
        calls = [x["args"][:2] for x in p.attempts() if x.get("kind") == "call"]
        c.expect(calls.count(["theory", "check"]) >= 9 and calls.count(["theory", "export-notes"]) == 1,
                 f"bounded dry run: passages checked and one song exported: {len(calls)} calls")
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
