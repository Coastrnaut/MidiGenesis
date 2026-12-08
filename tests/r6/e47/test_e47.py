"""research.r6_e47 (MG-803, R6-163 pre-build): the E47 critique counterfactual analysis. analyze() runs on a simulated
studio CLI (planted outcomes: perfect, chance-level and blind critics, a blind class, a diagnosis tool pointing away,
a changed mapping, a missing command); the registered entry then runs through the repository's runner on a planted
root with the slot's binaries, bounded to two songs (a dry run, never of record). Offline only; out/r6-holdout is never
read."""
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
ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e47" / "analysis.py"
SONG_DIR = "tests/fixtures/r6/main/songs"
PIN = json.loads((EP.REPO / "tests" / "r6" / "e47" / "frozen-mapping.json").read_text(encoding="utf-8"))


def load():
    spec = importlib.util.spec_from_file_location("e47_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


class Sim:
    """A simulated `studio critique counterfactual`. mention(song_index, cls, size, arm) -> bool decides each arm's
    mention; baseline 0.25 on every pair; persisted never; points_away from `away` for the diagnose arm."""

    def __init__(self, tmp, mod, mention, away=False, mapping=None, commands=True, fallback=False):
        self.root, self.out_dir, self.seeds = EP.REPO, tmp, [20261203]
        self.mod, self.mention, self.away, self.commands = mod, mention, away, commands
        self.mapping = mapping or PIN["sha256"]
        self.fallback_active = fallback
        self.calls, self.excluded, self.notes = [], [], []

    def check(self, *a):
        pass

    def exclude(self, unit, reason):
        self.excluded.append((unit, reason))

    def log(self, note):
        self.notes.append(note)

    def studio(self, config, program, args, request=None, timeout=300):
        assert program == "midigenesis_ws" and config == "release"
        self.calls.append(list(args))
        if args == ["--help"]:
            ids = ["critique counterfactual"] if self.commands else ["info"]
            return 0, {"ok": True, "result": {"commands": [{"id": i} for i in ids]}}
        assert args[:2] == ["critique", "counterfactual"] and "--seed" in args
        song = args[args.index("--song-id") + 1]
        si = self.mod.SONGS.index(song)
        pairs = []
        for cls in self.mod.CLASSES:
            for size in self.mod.SIZES:
                arms = {}
                for arm in self.mod.ARMS:
                    if arm == "guard" and cls in ("density_spike", "flattened_velocity"):
                        arms[arm] = {"status": "not_applicable", "label": "offline", "cost_usd": 0}
                        continue
                    arms[arm] = {"status": "scored", "mentioned": bool(self.mention(si, cls, size, arm)),
                                 "persisted": False, "baseline": 0.25, "findings_counted": 1,
                                 "points_away": bool(self.away and arm == "diagnose"),
                                 "label": "mock" if arm == "mock" else "offline", "cost_usd": 0}
                pairs.append({"class": cls, "size": size, "status": "scored", "reason": None, "arms": arms})
        return 0, {"ok": True, "result": {"schema": "mg.critique.counterfactual/1", "outcome": "scored", "song": song,
                                          "mapping_sha256": self.mapping, "pairs": pairs, "cost_usd": 0}}


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r6_e47")
    mod = load()
    c.expect(len(mod.SONGS) == 24 and len(mod.CLASSES) == 6 and mod.SIZES == [2, 8] and mod.PRIMARY == "critic@0.15"
             and mod.RESAMPLES == 10000 and mod.BOOT_SEED == 20261203 and mod.RT_C05_1_BAR == 0.25,
             "E47 frozen settings: 24 songs x 6 classes x 2 sizes, primary at 0.15, 10,000 resamples, seed 20261203")
    c.expect(mod.DEVIATIONS and "1,000 permutations" in mod.DEVIATIONS[0], "the exact-baseline deviation is declared")
    mod.RESAMPLES = 400

    def run(mention, **kw):
        with tempfile.TemporaryDirectory() as td:
            sim = Sim(Path(td), mod, mention, **kw)
            return mod.analyze(sim), sim

    res, sim = run(lambda s, cls, z, arm: True)  # US1-1 a perfect critic
    pr = res.get("primary", {})
    c.expect(res["outcome"] == "support" and pr["n"] == 24 and all(d["difference"] == 0.75
                                                                     for d in res["song_differences"]),
             f"US1-1 perfect critic: 24 differences of 0.75, support: {res['outcome']} p {pr.get('p_raw')}")
    c.expect(pr["test"] == "wilcoxon_signed_rank_exact" and pr["p_raw"] < 1e-6 and pr["estimate"] > 0,
             f"US1-1 exact Wilcoxon raw p and positive shift: {pr.get('p_raw')} {pr.get('estimate')}")
    c.expect(len(sim.calls) == 25 and all(x[x.index("--seed") + 1] == "20261203" for x in sim.calls[1:]),
             "one counterfactual call per song at the first manifest seed")
    c.expect(res["mapping_sha256"] == PIN["sha256"] and res["cost_usd"] == 0.0, "mapping pin recorded, 0 USD")

    # US1-2 a chance-level critic: 3 of 12 pairs per song (= the 0.25 baseline), differences 0
    res, _ = run(lambda s, cls, z, arm: cls in ("register_collision", "off_key_notes") and z == 2 or
                 cls == "leap_insertion" and z == 8)
    c.expect(res["outcome"] == "null" and abs(res["primary"]["estimate"]) < 1e-12 and
             "margin" in res.get("reason", ""),
             f"US1-2 chance-level critic: null naming the margin: {res['outcome']} {res.get('reason')}")
    # chance on average but varying by song: the MDE is stated
    res, _ = run(lambda s, cls, z, arm: (s + mod.CLASSES.index(cls) + z) % 4 == 0)
    c.expect(res["primary"]["mde"] is not None and "SD" in res["primary"]["mde_unit"],
             f"MDE at the achieved n stated: {res['primary']['mde']} {res['primary']['mde_unit']}")

    res, _ = run(lambda s, cls, z, arm: False)  # US1-3 a blind critic
    c.expect(res["outcome"] == "contrary" and res["primary"]["interval"][1] < 0,
             f"US1-3 blind critic: contrary with the interval below 0: {res['outcome']} {res['primary']['interval']}")

    res, _ = run(lambda s, cls, z, arm: True, fallback=True)
    c.expect(res["primary"]["test"] == "sign_test" and res["primary"]["p_raw"] < 1e-6,
             "the pre-named fallback (sign test) when the runner refuses the Wilcoxon test")

    class Broken(Sim):  # C13: one crashed song (technical failure) and one without a scored pair at 0.15 (unknown)
        def studio(self, config, program, args, request=None, timeout=300):
            song = args[args.index("--song-id") + 1] if "--song-id" in args else None
            if song == mod.SONGS[3]:
                self.calls.append(list(args))
                return 3221225477, None
            code, env = Sim.studio(self, config, program, args, request, timeout)
            if song == mod.SONGS[5]:
                for p in env["result"]["pairs"]:
                    p["arms"][mod.PRIMARY]["status"] = "not_applicable"
            return code, env

    def broken():
        with tempfile.TemporaryDirectory() as td:
            res = mod.analyze(Broken(Path(td), mod, lambda s, cls, z, arm: (s + z) % 3 == 0))
            raw = Path(td) / "raw.json"
            return res, (json.loads(raw.read_text(encoding="utf-8")) if raw.is_file() else None)
    EP.raw_table_checks(c, "E47", broken, failed=[mod.SONGS[3]], unknown=[mod.SONGS[5]])

    res, sim = run(lambda s, cls, z, arm: True, commands=False)
    c.expect(res["outcome"] == "not_estimable" and len(sim.calls) == 1, "missing counterfactual command -> not_estimable")
    res, _ = run(lambda s, cls, z, arm: True, mapping="0" * 64)
    c.expect(res["outcome"] == "not_estimable" and "mapping" in res.get("reason", ""),
             f"a changed mapping -> not_estimable: {res.get('reason')}")

    # US2-1 one class never found; US2-2 diagnosis tool pointing away; mock dropping findings
    res, _ = run(lambda s, cls, z, arm: cls != "density_spike" and not (arm == "mock" and cls == "off_key_notes"),
                 away=True)
    pc = res["secondary"]["per_class"]
    c.expect(pc["density_spike"]["rate"] == 0 and abs(pc["density_spike"]["ci"][0]) < 1e-12 and pc["density_spike"]["ci"][1] > 0 and
             all(pc[k]["rate"] == 1 for k in pc if k != "density_spike"),
             "US2-1 a class never found: recall 0 with its Wilson interval, the others unaffected")
    sec = {s["id"]: s for s in res.get("secondaries", [])}
    c.expect(sorted(sec) == sorted(f"E47.secondary.class.{k}" for k in mod.CLASSES) and
             sec["E47.secondary.class.register_collision"]["p_raw"] < 0.05 and
             sec["E47.secondary.class.density_spike"]["p_raw"] == 1.0 and
             not any("adjust" in k for v in pc.values() for k in v),
             "per-class raw binomial p against the baseline under E47.secondary.* ids (BH runs in R6-090)")
    sys.path.insert(0, str(EP.REPO / "scripts" / "experiments"))
    import freeze  # noqa: E402
    entries, _ = freeze.load(EP.REPO)
    reg = json.loads((EP.REPO / "scripts" / "experiments" / "multiplicity_registry.json").read_text(encoding="utf-8"))
    probs = freeze.result_p_problems(json.loads(json.dumps(res)), entries["E47"], reg)
    c.expect(not probs, f"the result passes the runner's p-value rules (MG-709): {probs[:3]}")
    c.expect(res["secondary"]["rt_c05_1"]["upheld"] and res["secondary"]["rt_c05_1"]["points_away"]["rate"] == 1,
             "US2-2 RT-C05-1 upheld when the diagnosis tool points away on more than a quarter of the pairs")
    mc = res["secondary"]["mock_carry_through"]
    c.expect(mc["n"] == 288 and mc["k"] == 288 - 48, f"mock carry-through counts the dropped class: {mc}")
    c.expect(res["secondary"]["guard"]["n"] == 24 * 8 and res["arms"]["mock"]["label"] == "mock",
             "guard arm over its applicable classes; the mock arm labelled mock")

    tree = ast.parse(ANALYSIS.read_text(encoding="utf-8"))
    names = {n.names[0].name for n in ast.walk(tree) if isinstance(n, (ast.Import, ast.ImportFrom)) and n.names} | \
            {n.module for n in ast.walk(tree) if isinstance(n, ast.ImportFrom)}
    c.expect(not names & {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl", "multiprocessing"},
             f"no network or process module imported: {sorted(n for n in names if n)}")

    if not (a.dev_bin and (Path(a.dev_bin) / "midigenesis_ws.exe").is_file()):
        print("skip: the real-entry dry run needs midigenesis_ws, which this build (Qt-free core) does not have")
        return c.done()
    # T009: the bounded dry run of the registered entry (two songs).
    text = ANALYSIS.read_text(encoding="utf-8")
    bounds = [('SONGS = [f"main-{n:02d}" for n in range(1, 25)]', 'SONGS = ["main-01", "main-02"]'),
              ("RESAMPLES, BOOT_SEED = 10000, 20261203", "RESAMPLES, BOOT_SEED = 200, 20261203")]
    for old, new in bounds:
        c.expect(text.count(old) == 1, f"bounded dry run: the planted analysis has the line to bound: {old}")
        text = text.replace(old, new)
    files = {"scripts/experiments/e47/analysis.py": text, f"{SONG_DIR}/main-01.mgl": None,
             f"{SONG_DIR}/main-02.mgl": None, "tests/r6/e47/frozen-mapping.json": None,
             "tests/r6/critique/counterfactual/mapping.json": None, "scripts/experiments/validated_methods.json": None}
    # E47 is a contrast entry recorded before MG-708 (recorded entries are never re-judged): the planted root carries
    # the repository's recorded hash for E47, as scripts/experiments/frozen.json does, instead of freezing it anew.
    real = json.loads((EP.REPO / "scripts" / "experiments" / "frozen.json").read_text(encoding="utf-8"))
    files["scripts/experiments/frozen.json"] = json.dumps(
        {"schema": real["schema"], "runner_version": real["runner_version"], "entries": {"E47": real["entries"]["E47"]},
         "claim_table_rules": {"path": real["claim_table_rules"]["path"], "sha256": None}}, indent=1)
    with EP.EntryRoot("E47", files) as p:
        r, res = p.run(dev_bin=a.dev_bin)
        c.expect(res is not None and res.get("outcome") in ("support", "null", "contrary", "not_estimable"),
                 f"bounded dry run: a valid result: {res and res.get('outcome')} {r.stdout[-400:]} {r.stderr[-400:]}")
        print(f"dry run (not of record): outcome {res and res.get('outcome')}: "
              f"{res and (res.get('reason') or (res.get('primary') or {}).get('estimate'))}")
        calls = [x["args"][:2] for x in p.attempts() if x.get("kind") == "call"]
        c.expect(calls.count(["critique", "counterfactual"]) == 2, f"bounded dry run: two songs: {calls}")
        c.expect(res is not None and res.get("mapping_sha256") == PIN["sha256"] if res and
                 res.get("outcome") != "not_estimable" else True, "the product's mapping equals the pin")
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
