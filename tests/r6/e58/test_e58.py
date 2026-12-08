"""research.r6_e58 (MG-813, R6-222): the E58 recorded-plan re-analysis. The analyze() path runs on a simulated studio
CLI over a synthetic three-prompt recorded corpus shaped like the MG-286 cell schema (one failed cell, one plan whose
sha256 differs from its cell) read through the R6-220 loader; the registered entry then runs, bounded to one engine
seed, through the repository's runner on a planted root with the slot's binaries (a dry run, never of record).
Offline only."""
import ast
import hashlib
import importlib.util
import json
import os
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
import entry_plant as EP  # noqa: E402

ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e58" / "analysis.py"  # MG-944: oracle export
sys.path.insert(0, str(EP.REPO / "scripts" / "experiments"))
GRAMMAR = "docs/mgl/grammar/mgl-1.grammar.json"
CLA, LOC = "ev/MG-286/fx-claude", "ev/MG-286/fx-local"
PLANS = {  # (source, arm, prompt, seed, status, text)
    "A": (CLA, "claude-direct-mgl", "P001", 2026, "ok", "MGL 1\nTEMPO 90\nSECTION A 4 BARS\nCADENCE A AUTHENTIC\n"),
    "B": (CLA, "claude-tools", "P001", 7, "ok", "MGL 1\nTEMPO 92\nSECTION A 4 BARS\n"),
    "C": (CLA, "claude-direct-mgl", "P002", 2026, "ok", "MGL 1\nTEMPO 120\nSECTION B 2 BARS\nENERGY B 0.4 TO 0.9\n"),
    "F": (CLA, "claude-tools", "P002", 7, "failed", None),
    "D": (LOC, "local-llm-tools", "P003", 2026, "ok", "MGL 1\nTEMPO 70\nSECTION C 8 BARS\n"),
    "M": (LOC, "local-llm", "P003", 99, "ok", "MGL 1\nTEMPO 71\nSECTION C 8 BARS\n"),
}


def sha(b):
    return hashlib.sha256(b).hexdigest()


def sim_smf(text, seed):
    return b"MThd" + sha(f"{text}|{seed}".encode()).encode()


def corpus_files(plans=PLANS, smf=sim_smf):
    files, cells = {}, {CLA: [], LOC: []}
    for key, (src, arm, prompt, seed, status, text) in plans.items():
        base = {"arm": arm, "prompt": prompt, "seed": seed, "status": status, "requests": 1 + (key == "B"),
                "repairs": int(key == "B"), "stop_reasons": ["end_turn"],
                "model": "claude-fixture-model" if src == CLA else "local-fixture-model"}
        if text is None:
            cells[src].append(dict(base, mgl_sha256=None, midi_sha256=None))
            continue
        files[f"{src}/mgl/{arm}_{prompt}_{seed}.mgl"] = text
        mgl = "00" * 32 if key == "M" else sha(text.encode())
        cells[src].append(dict(base, mgl_sha256=mgl, midi_sha256=sha(smf(text, seed))))
    for src, rows in cells.items():
        files[f"{src}/cells.jsonl"] = "".join(json.dumps(r, sort_keys=True) + "\n" for r in rows)
    sources = [{"id": "fx-claude", "kind": "mg286_run", "path": CLA, "provider": "claude", "date": "2026-12-01"},
               {"id": "fx-local", "kind": "mg286_run", "path": LOC, "provider": "local", "date": "2026-12-02"}]
    files["scripts/experiments/corpus_sources.json"] = json.dumps({"schema": "midigenesis.r6.corpus_sources.v1",
                                                                   "sources": [s for s in sources if cells[s["path"]]]})
    return files


def load():
    spec = importlib.util.spec_from_file_location("e58_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


class Sim:
    """A simulated studio CLI. `drift` names plan texts whose cell-seed realisation differs from the recording."""

    def __init__(self, tmp, files, drift=(), crash=None):
        self.root, self.out_dir = tmp, tmp / "out"
        self.out_dir.mkdir()
        self.bin_dirs, self.seeds = {"release": tmp}, [20261203 + i for i in range(10)]
        self.drift, self.crash, self.calls, self.excluded = set(drift), crash, [], []
        files = dict(files, **{GRAMMAR: (EP.REPO / GRAMMAR).read_text(encoding="utf-8")})
        for rel, text in files.items():
            (tmp / rel).parent.mkdir(parents=True, exist_ok=True)
            (tmp / rel).write_bytes(text.encode("utf-8"))  # LF kept: the loader hashes the bytes

    def check(self, *a):
        pass

    def exclude(self, unit, reason):
        self.excluded.append((unit, reason))

    def studio(self, config, program, args, request=None, timeout=300, env=None, cwd=None, label=None):
        assert config == "release" and program == "midigenesis_ws"
        self.calls.append(list(args))
        if args[0] == "snapshot":
            plan = Path(args[args.index("--input") + 1])
            seed, text = int(args[args.index("--seed") + 1]), plan.read_text(encoding="utf-8")
            if (plan.stem, seed) == self.crash:
                return 3221225477, None
            data = sim_smf(text, seed) + (b"drift" if plan.stem in self.drift and seed < 20261203 else b"")
            Path(args[args.index("--out") + 1]).write_bytes(data)
            return 0, {"ok": True, "result": {}}
        if args[0] == "metrics":
            plan, seed = Path(args[args.index("--mgl") + 1]), int(args[args.index("--seeds") + 1])
            prompt = plan.stem.split("_")[1]
            return 0, {"ok": True, "result": {"values": {"m.prompt": {"P001": 1.0, "P002": 3.0, "P003": 5.0}[prompt],
                                                         "m.seed": float(seed % 2), "m.null": None}}}
        if args[0] == "adherence":
            return 0, {"ok": True, "result": {"score_vs_plan": {"key": {"pass": True}, "tempo": {"pass": False},
                                                                "chords": {"pass": None}}}}
        raise AssertionError(args)


def bounded_dry_run(c, dev_bin):
    text = ANALYSIS.read_text(encoding="utf-8")
    c.expect(text.count("N_SEEDS = 5") == 1, "bounded dry run: the planted analysis has the line to bound")
    pop = (EP.REPO / "tests/fixtures/mgl/genres/pop.mgl").read_bytes().replace(b"\r\n", b"\n").decode("utf-8")
    plans = {k: (v[0], v[1], v[2], v[3], v[4], pop if v[5] else None) for k, v in PLANS.items() if k in "AF"}
    files = {"scripts/experiments/e58/analysis.py": text.replace("N_SEEDS = 5", "N_SEEDS = 1"),
             "scripts/experiments/corpus.py": None, GRAMMAR: None}
    files.update({k: v.encode("utf-8") for k, v in corpus_files(plans, lambda t, s: b"recorded elsewhere").items()})
    with EP.EntryRoot("E58", files) as p:
        r, res = p.run(dev_bin=dev_bin)
        ok = res is not None and res.get("outcome") in ("support", "contrary")
        c.expect(ok, f"bounded dry run: a census verdict: {res and res.get('outcome')} {res and res.get('reason')} "
                     f"{r.stdout[-400:]} {r.stderr[-600:]}")
        if not ok:
            return
        c.expect(res["primary"]["n_units"] == 1 and res["primary"]["mismatches"] == 1,
                 f"bounded dry run: one accepted plan, recorded hash planted different: {res['primary']}")
        for name in ("drift-causes.json", "constructs.json", "funnel.json", "variance.json"):
            c.expect((p.out / name).is_file(), f"bounded dry run: {name} written")
        fun = json.loads((p.out / "funnel.json").read_text(encoding="utf-8"))
        c.expect(fun["claude-direct-mgl"]["accepted"] == 1 and fun["claude-tools"]["status"] == {"failed": 1},
                 f"bounded dry run: funnel from the cells: {fun}")
        man = json.loads((p.out / "manifest.json").read_text(encoding="utf-8"))
        c.expect(man.get("mode") == "dry", f"never of record: mode {man.get('mode')}")


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r6_e58")
    mod = load()
    c.expect(mod.N_SEEDS == 5 and set(mod.CAUSES) == {"a", "b"} and set(mod.NOT_TESTABLE) == {"c", "d"},
             "E58 sizes: five engine seeds, causes a/b tested, c/d not testable")

    def run(files=None, **kw):
        with tempfile.TemporaryDirectory() as td:
            sim = Sim(Path(td), corpus_files() if files is None else files, **kw)
            res = mod.analyze(sim)
            outs = {f.name: json.loads(f.read_text(encoding="utf-8")) for f in sim.out_dir.glob("*.json")}
            return res, sim, outs

    res, sim, outs = run()  # US1-1
    c.expect(res["outcome"] == "support" and res["primary"]["estimate"] == 0 and res["primary"]["mismatches"] == 0 and
             res["primary"]["n_units"] == 4, f"US1-1 every plan identical -> support: {res.get('outcome')} "
                                             f"{res.get('reason')} {res.get('primary')}")
    c.expect(sorted(outs) == ["constructs.json", "drift-causes.json", "funnel.json", "variance.json"],
             f"evidence files written: {sorted(outs)}")
    c.expect("p_raw" not in res["primary"] and "interval" not in res["primary"] and
             res["primary"]["mde"].startswith("not_applicable"), "census: no p, no interval")
    ex = res["secondary"]["excluded"]
    c.expect([x["id"] for x in ex] == ["cell:MG-286:local-llm:P003:99"] and len(sim.excluded) == 1,
             f"sha256-mismatched plan excluded and listed: {ex}")
    fun = outs["funnel.json"]  # US2-2
    c.expect(fun["claude-tools"]["cells"] == 2 and fun["claude-tools"]["status"] == {"failed": 1, "ok": 1} and
             fun["claude-tools"]["requests"] == 3 and fun["claude-tools"]["repairs"] == 1 and
             fun["claude-tools"]["accepted"] == 1 and fun["local-llm"]["accepted"] == 0,
             f"US2-2 funnel over every cell, failed counted: {fun['claude-tools']}")
    con = outs["constructs.json"]  # US2-1
    c.expect(con["claude-direct-mgl"]["plans"] == 2 and con["claude-direct-mgl"]["keywords"]["CADENCE"] == 1 and
             con["claude-direct-mgl"]["keywords"]["SECTION"] == 2 and "VOICING" in con["claude-direct-mgl"]["never_used"]
             and len(con["claude-direct-mgl"]["keywords"]) == len(json.loads((EP.REPO / GRAMMAR).read_text(
                 encoding="utf-8"))["keywords"]), "US2-1 every grammar keyword counted per arm; unused listed")
    var = outs["variance.json"]  # US2-3
    cp, cs = var["claude"]["m.prompt"], var["claude"]["m.seed"]
    c.expect(cp["prompt_share"] == 1.0 and cp["seed_share"] == 0.0 and cs["seed_share"] == 1.0 and
             cs["prompt_share"] == 0.0 and cp["llm_sample"].startswith("not_estimable"),
             f"US2-3 variance split per provider: prompt metric {cp}, seed metric {cs}")
    c.expect(var["local"]["m.prompt"]["status"] == "not_estimable" and "adherence.pass_share" in var["claude"],
             "US2-3 one local plan: not_estimable; adherence share scored; providers never pooled")
    c.expect(var["claude"]["m.null"]["status"] == "not_estimable", "a metric null for every seed is left out")
    vs = mod.variance_split([("P1", "a", [1.0, 3.0]), ("P2", "b", [5.0, None]), ("P2", "c", [6.0, 8.0])])
    c.expect(vs["plans"] == 2 and vs["prompts"] == 2 and
             abs(vs["prompt_share"] + vs["plan_residual_share"] + vs["seed_share"] - 1.0) < 1e-6,
             f"a metric null for one seed leaves that plan out; shares sum to 1: {vs}")

    res, _, outs = run(drift={"claude-direct-mgl_P001_2026"})  # US1-2
    d = outs["drift-causes.json"]["drift"]
    c.expect(res["outcome"] == "support" and len(d) == 1 and d[0]["causes"] == ["a"] and not d[0]["unexplained"] and
             res["primary"]["by_cause"] == {"a": 1, "b": 0} and d[0]["label"] == "recorded claude-fixture-model 2026-12-01",
             f"US1-2 CADENCE plan drift -> cause (a), support: {d}")
    res, _, _ = run(drift={"claude-direct-mgl_P002_2026"})
    c.expect(res["secondary"]["drift"][0]["causes"] == ["b"] and res["outcome"] == "support", "ENERGY drift -> cause (b)")
    res, _, _ = run(drift={"claude-tools_P001_7"})  # US1-3
    c.expect(res["outcome"] == "contrary" and res["primary"]["estimate"] == 1 and
             "cell:MG-286:claude-tools:P001:7" in res["reason"], f"US1-3 unexplained drift -> contrary: {res.get('reason')}")
    res, sim, _ = run(files={"scripts/experiments/corpus_sources.json": corpus_files()[
        "scripts/experiments/corpus_sources.json"]})  # US1-4
    c.expect(res["outcome"] == "not_estimable" and len(res["coverage"]) == 2 and not sim.calls,
             "US1-4 recorded sources absent -> not_estimable with the sources, no studio call")
    res, sim, _ = run(crash=("local-llm-tools_P003_2026", 2026))
    c.expect(res["outcome"] == "not_estimable" and any("P003:2026" in u for u, _ in sim.excluded),
             "crash excluded, listed, incomplete census")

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
