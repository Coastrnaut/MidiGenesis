"""research.r6_e42 (MG-799, R6-144): the E42 brief-paraphrase robustness check. The analyze() path runs on a simulated
studio CLI whose `song create` writes a generation plan from the frozen targets of the text it is given (a parser
that honours every target), with planted parser defects (a template whose tempo form is ignored, a template that
drops a section, a parse failure, a crash); the registered entry then runs, bounded to two briefs, through the
repository's runner on a planted root with the slot's binaries (a dry run, never of record). Offline only."""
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
ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e42" / "analysis.py"
sys.path.insert(0, str(EP.REPO / "scripts" / "experiments"))
SET_DIR = "tests/r6/metamorphic/briefs"
DOCS = [json.loads((EP.REPO / SET_DIR / f"main-{n:02d}.json").read_bytes().replace(b"\r\n", b"\n")) for n in range(1, 25)]
TEXTS = {}
for _d in DOCS:
    TEXTS[_d["original"]] = (_d["brief_id"] + "-orig", _d["paraphrases"][0]["targets"], [])
    for _p in _d["paraphrases"]:
        TEXTS[_p["text"]] = (_p["id"], _p["targets"], [t["id"] for t in _p["templates"]])


def load():
    spec = importlib.util.spec_from_file_location("e42_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def plan_text(targets, tempo_defect=False, drop_section=False):
    """The plan a target-honouring parser writes (probe defaults: 120 bpm, 4/4, C major, one 8-bar section)."""
    if targets is None:
        return "MGL 1\nKEY C_MAJOR\nTEMPO 120\nMETER 4/4\nSECTION A 8 BARS\n"
    tonic, mode = targets["key"]["value"].split()
    sections = targets["sections"]["value"][:-1] if drop_section else targets["sections"]["value"]
    lines = ["MGL 1", f"KEY {tonic}_{mode.upper()}", f"TEMPO {120 if tempo_defect else targets['tempo_bpm']['value']}",
             f"METER {targets['metre']['value']}"]
    lines += [f"SECTION S{i} {s['bars']} BARS" for i, s in enumerate(sections)]
    return "\n".join(lines) + "\n"


class Sim:
    """A simulated studio CLI. `tempo_template` / `drop_template`: planted defects on one template id; `fail` and
    `crash`: text ids whose plan step refuses (exit 5) or crashes."""

    def __init__(self, tmp, tempo_template=None, drop_template=None, fail=(), crash=()):
        self.root, self.out_dir = tmp, tmp / "out"
        self.out_dir.mkdir()
        self.bin_dirs, self.seeds = {"release": tmp}, [20261203 + i for i in range(10)]
        self.tempo_template, self.drop_template, self.fail, self.crash = tempo_template, drop_template, fail, crash
        self.calls, self.excluded, self.setups = [], [], []
        for rel in [f"{SET_DIR}/main-{n:02d}.json" for n in range(1, 25)] + [f"{SET_DIR}/manifest.json", f"{SET_DIR}/README.md"]:
            (tmp / rel).parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(EP.REPO / rel, tmp / rel)

    def check(self, *a):
        pass

    def exclude(self, unit, reason):
        self.excluded.append((unit, reason))

    def workspace_import(self, config, source, into, seed):
        self.setups.append(("import", Path(source).name))
        return 0, {"ok": True}

    def studio(self, config, program, args, request=None, timeout=300, env=None, cwd=None, label=None):
        assert config == "release" and program == "midigenesis_ws"
        self.calls.append(list(args))
        if args[0] in ("consent", "budget"):
            self.setups.append((args[0], args[1]))
            return 0, {"ok": True, "result": {}}
        assert args[:2] == ["song", "create"] and args[args.index("--seed") + 1] == "20261203", args
        text = json.loads(Path(args[args.index("--brief") + 1]).read_text(encoding="utf-8"))["prompt"]
        tid, targets, templates = TEXTS.get(text, ("probe", None, []))
        if tid in self.crash:
            return 3221225477, None
        if tid in self.fail:
            return 5, {"ok": False, "error": {"code": "studio.validation"}}
        mgl = plan_text(targets, self.tempo_template in templates, self.drop_template in templates)
        Path(args[args.index("--plan-out") + 1]).write_text(mgl, encoding="utf-8")
        genre = (targets or {}).get("hints", {}).get("genre") or "pop"
        res = {"genre": {"used": genre, "fallback_announced": False}}
        if "--provider" in args:
            res["provider"] = {"is_mock": args[args.index("--provider") + 1].startswith("mock:")}
        return 0, {"ok": True, "result": res}


def bounded_dry_run(c, dev_bin):
    text = ANALYSIS.read_text(encoding="utf-8")
    line = 'BRIEFS = [f"main-{n:02d}" for n in range(1, 25)]'
    c.expect(text.count(line) == 1, "bounded dry run: the planted analysis has the line to bound")
    files = {"scripts/experiments/e42/analysis.py": text.replace(line, 'BRIEFS = ["main-01", "main-08"]'),
             "tests/fixtures/r6/main/songs/main-01.mgl": None}
    files.update({f"{SET_DIR}/{n}": None for n in ["manifest.json", "README.md"] + [f"main-{k:02d}.json" for k in range(1, 25)]})
    with EP.EntryRoot("E42", files) as p:
        r, res = p.run(dev_bin=dev_bin)
        ok = res is not None and res.get("outcome") in ("support", "null", "contrary")
        c.expect(ok, f"bounded dry run: a check verdict: {res and res.get('outcome')} {res and res.get('reason')} "
                     f"{r.stdout[-400:]} {r.stderr[-600:]}")
        if not ok:
            return
        c.expect(res["primary"]["n_clusters"] == 2 and res["primary"]["n_units"] == 20,
                 f"bounded dry run: 2 briefs x 10 pairs observed: {res['primary']}")
        for name in ("pairs.json", "agreement.json"):
            c.expect((p.out / name).is_file(), f"bounded dry run: {name} written")
        mock = json.loads((p.out / "pairs.json").read_text(encoding="utf-8"))["mock"]
        c.expect(len(mock) == 2 and all(m["label"] == "mock" and m["is_model_result"] is False for m in mock),
                 f"bounded dry run: mock pipeline rows labelled: {mock}")
        man = json.loads((p.out / "manifest.json").read_text(encoding="utf-8"))
        c.expect(man.get("mode") == "dry", f"never of record: mode {man.get('mode')}")


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r6_e42")
    mod = load()
    c.expect(mod.THRESHOLD == 0.90 and mod.RESAMPLES == 10000 and len(mod.BRIEFS) == 24 and len(mod.EXPLICIT) == 5,
             "E42 sizes: 24 briefs, five explicit fields, threshold 0.90")

    def run(**kw):
        with tempfile.TemporaryDirectory() as td:
            sim = Sim(Path(td), **kw)
            res = mod.analyze(sim)
            outs = {f.name: json.loads(f.read_text(encoding="utf-8")) for f in sim.out_dir.glob("*.json")}
            return res, sim, outs

    res, sim, outs = run()  # US1-1
    p = res.get("primary") or {}
    c.expect(res["outcome"] == "support" and p.get("estimate") == 1.0 and p.get("lower_bound") == 1.0 and
             p.get("n_units") == 240 and p.get("n_clusters") == 24,
             f"US1-1 perfect parser -> support: {res.get('outcome')} {res.get('reason')} {p}")
    c.expect(sorted(outs) == ["agreement.json", "pairs.json"], f"evidence files: {sorted(outs)}")
    c.expect("p_raw" not in p and p["mde"].startswith("not_applicable"), "check: no p")
    ag = outs["agreement.json"]  # US2-1
    c.expect(set(ag["fields"]) == {"tempo", "metre", "key", "length_bars", "section_count", "genre", "section_names"}
             and set(ag["classes"]) == {"synonym_substitution", "filler_insertion", "change_of_voice"} and
             all(v["interval"] for v in ag["classes"].values()), "US2-1 per field and per class with intervals")
    mock = outs["pairs.json"]["mock"]  # US2-3
    c.expect(len(mock) == 2 and all(m["label"] == "mock" and not m["is_model_result"] and m["provider_is_mock"]
                                    for m in mock) and ("consent", "record") in sim.setups and
             ("budget", "set") in sim.setups and sim.setups[0] == ("import", "main-01.mgl"),
             f"US2-3 mock pipeline check labelled and kept apart: {mock} {sim.setups}")
    c.expect(p["n_units"] == 240, "mock rows never enter any rate")

    mod.RESAMPLES = 1000  # the planted-defect runs below need the verdicts, not the frozen precision (null runs at 10,000)
    res, _, outs = run(tempo_template="syn_tempo_unit")  # US1-2
    c.expect(res["outcome"] == "contrary" and res["primary"]["fields"]["tempo"] < 0.9 and "tempo" in res["reason"],
             f"US1-2 ignored tempo form -> contrary naming tempo: {res.get('reason')}")
    flips = {r["id"] for r in outs["pairs.json"]["pairs"] if r["fields"] and r["fields"]["tempo"]["verdict"] == "flip"}
    expect = {tid for tid, t, tpl in TEXTS.values() if "syn_tempo_unit" in tpl and t["tempo_bpm"]["value"] != 120}
    c.expect(flips == expect, f"SC-002 tempo flips on exactly the affected pairs: missed {sorted(expect - flips)[:3]}, "
                              f"extra {sorted(flips - expect)[:3]}")
    sd = outs["agreement.json"]["silent_defaults"]["tempo"]  # US2-2
    c.expect(sd["rate"] and sd["rate"] > 0, f"US2-2 tempo fallen to the probe value counted as silent default: {sd}")

    mod.RESAMPLES = 10000
    res, _, _ = run(drop_template="syn_lex_melody")  # US1-3: a mild defect
    mod.RESAMPLES = 1000
    lo, hi = res["primary"]["interval"]
    want = "null" if lo < 0.9 <= hi and all(v >= 0.9 for v in res["primary"]["fields"].values()) else \
        "support" if lo >= 0.9 else "contrary"
    c.expect(res["outcome"] == want == "null", f"US1-3 interval straddling 0.90 -> null: {res['outcome']} {lo} {hi}")

    res, sim, outs = run(fail={"main-03-p01"}, crash={"main-05-orig"})  # edge cases
    pf = [r for r in outs["pairs.json"]["pairs"] if r["id"] == "main-03-p01"][0]
    c.expect(pf["parse_failure"] == "paraphrase" and pf["agree"] is False and
             outs["agreement.json"]["parse_failures"]["rate"] > 0,
             f"a parse failure is scored as disagreement, never dropped: {pf.get('agree')}")
    c.expect(res["primary"]["n_units"] == 230 and res["primary"]["n_clusters"] == 23 and
             sim.excluded == [("offline/main-05-orig", "crash exit 3221225477")] and
             len(res["secondary"]["excluded"]) == 10, f"a crashed original excludes its 10 pairs: {res['primary']}")

    with tempfile.TemporaryDirectory() as td:  # US1-4: a changed set file
        sim = Sim(Path(td))
        f = Path(td) / SET_DIR / "main-07.json"
        f.write_bytes(f.read_bytes() + b"\n")
        res = mod.analyze(sim)
        c.expect(res["outcome"] == "not_estimable" and "main-07.json" in res["reason"] and not sim.calls,
                 f"US1-4 changed set -> not_estimable before any call: {res.get('reason')}")

    tree = ast.parse(ANALYSIS.read_text(encoding="utf-8"))
    names = {n.names[0].name for n in ast.walk(tree) if isinstance(n, ast.Import)} | \
            {n.module for n in ast.walk(tree) if isinstance(n, ast.ImportFrom)}
    c.expect(not names & {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"},
             f"no network or process module imported: {sorted(n for n in names if n)}")

    if not (a.dev_bin and (Path(a.dev_bin) / "midigenesis_ws.exe").is_file()):  # Qt-free core build: no studio CLI
        print("skip: the real-entry dry run needs midigenesis_ws, which this build (Qt-free core) does not have")
        return c.done()
    bounded_dry_run(c, a.dev_bin)
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
