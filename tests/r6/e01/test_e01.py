"""research.r6_e01 (MG-772, R6-022): the E01 determinism census. The analyze() path runs on a simulated studio CLI
(two units, planted mismatches, a planted crash and a planted perturbation effect); the registered entry then runs,
bounded to two units and one seed, through the repository's runner on a planted root with the slot's binaries in every
arm (a dry run, never of record). Offline only."""
import ast
import importlib.util
import json
import os
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
import entry_plant as EP  # noqa: E402

# MG-939 (B2): the pre-migration analysis from the oracle export (tests/evidence/entries/m3/CMakeLists.txt)
ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e01" / "analysis.py"
sys.path.insert(0, str(EP.REPO / "scripts" / "experiments"))


def load():
    spec = importlib.util.spec_from_file_location("e01_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def smf_bytes(name: str, velocity: int) -> bytes:
    """A one-track SMF: a track name and two notes; the second note's velocity is the planted variable."""
    nm = name.encode()
    ev = b"\x00\xff\x03" + bytes([len(nm)]) + nm + b"\x00\x90\x3c\x64\x60\x80\x3c\x00" + \
        b"\x00\x90\x3e" + bytes([velocity]) + b"\x60\x80\x3e\x00\x00\xff\x2f\x00"
    return b"MThd\x00\x00\x00\x06\x00\x01\x00\x01\x01\xe0" + b"MTrk" + len(ev).to_bytes(4, "big") + ev


class Sim:
    """A simulated studio CLI for the four arms. `differ` maps (arm, unit, seed) to a changed velocity; arm is
    release, release-repeat, core-release, fp-fast-probe or perturbation:<name>."""

    def __init__(self, tmp, differ=None, crash=None, catalog=("snapshot", "metrics", "reproduce"), configs=None,
                 metric_differ=None):
        self.root, self.out_dir = tmp, tmp / "out"
        self.out_dir.mkdir()
        self.bin_dirs = {c: tmp for c in (configs or ("release", "core-release", "fp-fast-probe"))}
        self.seeds = [20261203, 20261204, 20261205]
        self.differ, self.crash, self.catalog = differ or {}, crash, catalog
        self.metric_differ = metric_differ
        self.calls, self.excluded, self.seen = [], [], {}
        for rel in ("tests/fixtures/mgl/genres/pop.mgl", "tests/fixtures/r6/main/songs/main-01.mgl"):
            (tmp / rel).parent.mkdir(parents=True, exist_ok=True)
            (tmp / rel).write_text("MGL 1\n", encoding="utf-8")

    def check(self, *a):
        pass

    def exclude(self, unit, reason):
        self.excluded.append((unit, reason))

    def studio(self, config, program, args, request=None, timeout=300, env=None, cwd=None, label=None):
        assert (program == "midigenesis_studio_core") == (config == "core-release"), (config, program)
        self.calls.append((config, list(args), label))
        if args == ["--help"]:
            return 0, {"ok": True, "result": {"commands": [{"id": c} for c in self.catalog]}}
        if args[0] == "reproduce":
            return 0, {"ok": True, "result": {"build": {"compiler": "MSVC 19.51", "fpMode": config}}}
        unit = Path(args[args.index("--input" if "--input" in args else "--mgl") + 1]).stem
        seed = int(args[args.index("--seeds" if "--seeds" in args else "--seed") + 1])
        if args[0] == "metrics":
            v = 2.0 if (config, unit, seed) == self.metric_differ else 1.0
            return 0, {"ok": True, "result": {"values": {"m": v, "u": None}}}
        if label:
            arm = f"perturbation:{label}"
        else:
            k = (config, unit, seed)
            self.seen[k] = self.seen.get(k, 0) + 1
            arm = "release-repeat" if config == "release" and self.seen[k] == 2 else config
        if (arm, unit, seed) == self.crash:
            return 3221225477, None
        if label == "cwd":
            assert cwd and Path(cwd).is_dir()
        if label == "space_path":
            assert " " in args[args.index("--input") + 1]
        vel = self.differ.get((arm, unit, seed), 80)
        out = Path(args[args.index("--out") + 1])
        out.write_bytes(smf_bytes("LEAD", vel))
        return 0, {"ok": True, "result": {"output": {"written": True}}}


# The bounded dry run: one engine fixture, one song, one seed (the frozen analysis keeps the full census).
BOUNDS = [('ENGINE_DIRS = ("tests/fixtures/mgl/corpus/songs", "tests/fixtures/mgl/corpus/exercises", '
           '"tests/fixtures/mgl/genres")', 'ENGINE_DIRS = ("tests/fixtures/mgl/genres",)'),
          ('SONG_IDS = [f"main-{n:02d}" for n in range(1, 25)]', 'SONG_IDS = ["main-01"]'),
          ("N_SEEDS = 3", "N_SEEDS = 1")]


def bounded_dry_run(c, dev_bin):
    text = ANALYSIS.read_text(encoding="utf-8")
    for old, new in BOUNDS:
        c.expect(text.count(old) == 1, f"bounded dry run: the planted analysis has the line to bound: {old}")
        text = text.replace(old, new)
    files = {"scripts/experiments/e01/analysis.py": text, "scripts/experiments/smf.py": None,
             "tests/fixtures/mgl/genres/pop.mgl": None, "tests/fixtures/r6/main/songs/main-01.mgl": None}
    with EP.EntryRoot("E01", files) as p:
        r, res = p.run(dev_bin=dev_bin)
        c.expect(res is not None and res.get("outcome") == "support",
                 f"bounded dry run: support (one build in every arm): {res and res.get('outcome')} "
                 f"{res and res.get('reason')} {r.stdout[-400:]} {r.stderr[-600:]}")
        if not res or "primary" not in res:
            return
        c.expect(res["primary"]["estimate"] == 1.0 and res["primary"]["n_units"] == 2, "bounded dry run: 2 units identical")
        rt = res["secondary"]["rt_c20_1"]
        c.expect(rt["realisations"] == 10 and rt["upheld"] is False,
                 f"bounded dry run: 5 perturbations x 2 units, none changes a byte: {rt}")
        for cfg in ("release", "core-release", "fp-fast-probe"):
            t = p.out / f"hashes-{cfg}.tsv"
            rows = [x for x in t.read_text(encoding="utf-8").splitlines() if x and not x.startswith("#")] \
                if t.is_file() else []
            c.expect(len(rows) == 3 and rows[0] == "unit\tkind\tseed\tsha256", f"hash table {cfg}: header + 2 rows")
        progs = {x.get("program") for x in p.attempts() if x.get("kind") == "call"}
        c.expect(progs == {"midigenesis_ws", "midigenesis_studio_core"}, f"both studio hosts called: {progs}")
        man = json.loads((p.out / "manifest.json").read_text(encoding="utf-8"))
        c.expect(man.get("mode") == "dry", f"never of record: mode {man.get('mode')}")


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r6_e01")
    mod = load()
    c.expect(len(mod.SONG_IDS) == 24 and mod.N_SEEDS == 3 and len(mod.PERTURBATIONS) == 5, "E01 sizes")
    c.expect(sum(len(list((EP.REPO / d).glob("*.mgl"))) for d in mod.ENGINE_DIRS) == 26, "26 engine fixtures")
    mod.SONG_IDS = ["main-01"]

    def run(**kw):
        with tempfile.TemporaryDirectory() as td:
            sim = Sim(Path(td), **kw)
            res = mod.analyze(sim)
            tables = {f.name: f.read_text(encoding="utf-8") for f in sim.out_dir.glob("hashes-*.tsv")}
            return res, sim, tables

    res, sim, tables = run()
    c.expect(res["outcome"] == "support" and res["primary"]["estimate"] == 1.0 and res["primary"]["n_units"] == 6,
             f"US1-1 support, 2 units x 3 seeds identical: {res.get('outcome')} {res.get('reason')}")
    c.expect(sorted(tables) == ["hashes-core-release.tsv", "hashes-fp-fast-probe.tsv", "hashes-release.tsv"] and
             all("compiler MSVC 19.51" in t and len(t.splitlines()) == 9 for t in tables.values()),
             "a labelled hash table per configuration (3 header lines + 6 rows)")
    c.expect("p_raw" not in res["primary"] and "interval" not in res["primary"] and
             res["primary"]["mde"].startswith("not_applicable"), "check: no p, no interval")
    sec = res["secondary"]
    c.expect(sec["rt_c20_1"] == {"upheld": False, "perturbations": sorted(mod.PERTURBATIONS), "realisations": 30,
                                 "counterexamples": []}, f"US2-1 RT-C20-1 not upheld over 30: {sec['rt_c20_1']}")
    c.expect(sec["metric_identity"]["rate"] == 1.0 and sec["fp_fast_identity"]["rate"] == 1.0, "identities 1.0")

    res, _, _ = run(differ={("core-release", "main-01", 20261204): 90})  # US1-2
    m = [x for x in res["secondary"]["mismatches"] if x["arms"] == ["release", "core-release"]]
    c.expect(res["outcome"] == "contrary" and len(m) == 1 and m[0]["engine"] == "LEAD" and
             m[0]["first_difference"]["event_index"] == 3 and m[0]["first_difference"]["tick"] == 96,
             f"US1-2 core-release mismatch -> contrary with engine and first event: {m}")
    c.expect(abs(res["primary"]["estimate"] - 5 / 6) < 1e-6, "primary identity 5/6")
    res, _, _ = run(differ={("release-repeat", "pop", 20261203): 81})
    c.expect(res["outcome"] == "contrary" and res["secondary"]["repeat_identity"]["identical"] == 5,
             "US1-2 repeat mismatch -> contrary")
    res, _, _ = run(differ={("fp-fast-probe", "pop", 20261205): 70})  # US1-3
    c.expect(res["outcome"] == "support" and res["secondary"]["fp_fast_identity"]["identical"] == 5 and
             res["secondary"]["mismatches_by_engine"] == {"fp-fast-probe|LEAD": 1},
             "US1-3 /fp:fast mismatch listed, outcome from the two identity rates")
    res, _, _ = run(configs=("release", "core-release"))
    c.expect(res["outcome"] == "support" and res["secondary"]["fp_fast_identity"]["status"] == "not_estimable",
             "no fp-fast-probe tree: ablation not_estimable, outcome still decided")
    res, sim, _ = run(catalog=("metrics", "reproduce"))  # US1-4
    c.expect(res["outcome"] == "not_estimable" and "snapshot" in res["reason"] and res["coverage"],
             "US1-4 no snapshot -> not_estimable")
    res, _, _ = run(configs=("release",))
    c.expect(res["outcome"] == "not_estimable" and "core-release" in res["reason"], "no core-release tree -> not_estimable")
    res, sim, _ = run(crash=("core-release", "main-01", 20261203))
    bad = [x for x in res.get("coverage", []) if x["status"] != "observed"]
    c.expect(res["outcome"] == "not_estimable" and len(sim.excluded) == 1 and len(bad) == 1,
             f"crash excluded, listed, incomplete census: {bad}")
    res, _, _ = run(differ={("perturbation:locale", "main-01", 20261203): 99})  # US2-2
    rt = res["secondary"]["rt_c20_1"]
    c.expect(rt["upheld"] and rt["counterexamples"] == [{"unit": "main-01", "seed": 20261203, "perturbation": "locale"}]
             and res["outcome"] == "support", f"US2-2 RT-C20-1 upheld by one counterexample: {rt}")
    res, _, _ = run(metric_differ=("core-release", "pop", 20261203))
    c.expect(res["secondary"]["metric_identity"]["identical"] == 5, "metric-value difference counted")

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
