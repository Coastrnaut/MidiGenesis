"""research.r6_e03 (MG-784, R6-054): the E03 parameter-adherence analysis. The plan edits and measures run on the real
R6-004 songs and on synthetic MIDI; the whole analyze() path runs against a simulated studio CLI whose `export` writes
synthetic MIDI with planted responses; the registered entry then runs, bounded to two songs and one seed, through the
repository's runner on a planted root with the slot's binaries (a dry run, never of record). Offline only."""
import ast
import importlib.util
import json
import os
import shutil
import sys
import tempfile
import zlib
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
import entry_plant as EP  # noqa: E402

sys.path.insert(0, str(EP.REPO / "scripts" / "experiments"))  # stats.py, smf.py, as the runner provides them
import freeze  # noqa: E402
import oracle_runner  # noqa: E402  (MG-963: moved runner names from the evidence.r7_oracle_runner export)

# MG-938 (B2): the pre-migration analysis from the oracle export (tests/evidence/entries/m3/CMakeLists.txt)
ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e03" / "analysis.py"
SONG_DIR = "tests/fixtures/r6/main/songs"


def load():
    spec = importlib.util.spec_from_file_location("e03_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def midi(tracks, ppq=480):
    """A format-1 SMF: tracks = [(name, [(tick, channel, pitch, velocity), ...])], every note 1/4 beat long."""
    def var(v):
        out = [v & 0x7F]
        while v > 127:
            v >>= 7
            out.insert(0, (v & 0x7F) | 0x80)
        return bytes(out)
    body = b""
    for name, notes in tracks:
        ev = [(0, b"\xff\x03" + var(len(name)) + name.encode())]
        for tick, ch, pitch, vel in notes:
            ev += [(tick, bytes([0x90 | ch, pitch, vel])), (tick + ppq // 4, bytes([0x80 | ch, pitch, 0]))]
        ev.sort(key=lambda e: e[0])
        data, last = b"", 0
        for tick, raw in ev:
            data, last = data + var(tick - last) + raw, tick
        data += b"\x00\xff\x2f\x00"
        body += b"MTrk" + len(data).to_bytes(4, "big") + data
    return b"MThd\x00\x00\x00\x06\x00\x01" + len(tracks).to_bytes(2, "big") + ppq.to_bytes(2, "big") + body


def noise(*key):
    return (zlib.crc32("|".join(map(str, key)).encode()) % 1000) / 1000


class Sim:
    """A simulated studio CLI: catalog and `export`, whose MIDI follows the set level (f in 0..1) unless planted."""

    def __init__(self, tmp, export=True, flat=None, reverse=None, dead=None, crash=None, refuse=None, k=0.0,
                 fallback=False):
        self.root, self.out_dir = tmp, tmp / "out"
        self.out_dir.mkdir()
        self.bin_dirs = {"release": tmp}
        self.export, self.flat, self.reverse, self.dead = export, flat, reverse, dead
        self.crash, self.refuse, self.k, self.fallback_active = crash, refuse, k, fallback
        self.calls, self.excluded = [], []
        (tmp / SONG_DIR).mkdir(parents=True)
        for f in (EP.REPO / SONG_DIR).glob("main-*.mgl"):
            shutil.copyfile(f, tmp / SONG_DIR / f.name)

    def check(self, *a):
        pass

    def exclude(self, unit, reason):
        self.excluded.append((unit, reason))

    def studio(self, config, program, args, request=None, timeout=300):
        assert program == "midigenesis_ws" and config == "release"
        self.calls.append(list(args))
        if args == ["--help"]:
            return 0, {"ok": True, "result": {"commands": [{"id": "export"}] if self.export else [{"id": "info"}]}}
        assert args[0] == "export" and args[args.index("--format") + 1] == "mid"
        plan, out = Path(args[args.index("--input") + 1]), Path(args[args.index("--out") + 1])
        seed = int(args[args.index("--seed") + 1])
        arm, unit = plan.parent.parent.name, plan.parent.name
        cell = f"{arm}|{unit}|{seed}"
        if cell == self.crash:
            return 3221225477, None
        if cell == self.refuse:
            return 5, {"ok": False, "error": {"code": "studio.validation", "message": "refused"}}
        (out / "song.mid").write_bytes(self.song(arm, unit, seed, plan.read_text(encoding="utf-8")))
        return 0, {"ok": True, "result": {"outcome": "exported"}}

    def song(self, arm, unit, seed, plan):
        song = unit.split("-")[0] + "-" + unit.split("-")[1]
        if arm == "cross":
            t, e = (float(x[1:]) for x in unit.split("-")[2:])
            v = round(60 + 10 * t + 10 * e + self.k * t * e)
            return midi([("KEYS", [(i * 480, 0, 60, v) for i in range(8)])])
        level = float(unit.split("-", 2)[2])
        f = (level - 0.25) / 1.25 if arm == "velocity" else level
        if arm == self.flat:
            f = noise(song, level, seed)
        if arm == self.reverse:
            f = 1 - f
        if self.dead and arm == self.dead[0] and level in self.dead[1]:
            f = 0.0
        if arm == "density":
            return midi([("KEYS", [(i * 120, 0, 60, 80) for i in range(10 + round(100 * f))])])
        if arm == "energy":
            return midi([("KEYS", [(i * 480, 0, 60, round(40 + 80 * f)) for i in range(8)])])
        if arm == "velocity":
            assert "PARAM velocity" in plan
            return midi([("DRUMS", [(i * 480, 9, 36, round(40 + 80 * f)) for i in range(8)])])
        if arm == "swing":
            assert "E03_SWING" in plan
            return midi([("E03_SWING", [(i * 480 + 240 + round(80 * f), 0, 64, 80) for i in range(8)])])
        return midi([("KEYS", [(i * 480 * 4 // (10 + round(20 * f)), 0, 60 + round(10 * f), round(60 + 40 * f))
                               for i in range(10 + round(20 * f))])])


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r6_e03")
    mod = load()
    sizes = {p: len(v) for p, v in mod.PARAMS.items()}
    c.expect(len(mod.SONGS) == 24 and len(mod.SEEDS) == 3 and sizes == dict.fromkeys(
        ("density", "energy", "swing", "velocity", "tension"), 11) and len(mod.CROSS) == 3,
        f"FR-002 grid: 5 x 24 x 11 x 3 and 3 x 3 x 24 x 3: {sizes}")
    c.expect(mod.SEEDS == json.loads((EP.REPO / "tests/fixtures/r6/manifest.json").read_text())["run_seeds"][:3],
             "the 3 seeds are the first run seeds of the fixture manifest")
    c.expect(any(v % 1 and v * 10 % 1 for v in mod.PARAMS["velocity"]) and 0.5 in mod.PARAMS["energy"],
             "fractional levels on the grid")

    text = (EP.REPO / SONG_DIR / "main-01.mgl").read_text(encoding="utf-8")
    plan, probe = mod.edit_plan(text, "energy", 0.3)
    secs = [ln for ln in plan.splitlines() if ln.startswith("SECTION")]
    c.expect(all("ENERGY 0.3 }" in s and " TO " not in s for s in secs) and not probe, "energy: every section, ramps replaced")
    plan, _ = mod.edit_plan(text, "tension", 0.7)
    c.expect(all("TENSION 0.7" in s for s in plan.splitlines() if s.startswith("SECTION")), "TENSION on every section")
    plan, _ = mod.edit_plan(text, "density", 0.4)
    tr = [ln for ln in plan.splitlines() if ln.startswith("TRACK")]
    c.expect(all(("DENSITY 0.4" in t) == ("ENGINE " in t) for t in tr), "density on every ENGINE track only")
    plan, probe = mod.edit_plan(text, "velocity", 0.375)
    c.expect("PARAM velocity = 0.375" in plan and "E03_DRUMS" not in plan and not probe, "velocity on the drum track")
    nodrum = next(f for f in sorted((EP.REPO / SONG_DIR).glob("main-*.mgl")) if "ENGINE drums_" not in f.read_text())
    plan, probe = mod.edit_plan(nodrum.read_text(encoding="utf-8"), "velocity", 1.5)
    c.expect(probe and "E03_DRUMS { ENGINE drums_rock; ROLE DRUMS; PARAM velocity = 1.5 }" in plan,
             f"a song without drums gets the probe drum track ({nodrum.stem})")
    plan, probe = mod.edit_plan(text, "swing", 0.5)
    c.expect(probe and plan.rstrip().endswith("PARAM swing = 0.5 }"), "swing: probe track appended")
    plan, _ = mod.edit_plan(text, "tension", 1.0, energy=0.5)
    c.expect(all("TENSION 1" in s and "ENERGY 0.5" in s for s in plan.splitlines() if s.startswith("SECTION")),
             "interaction arm sets both")
    c.expect(mod.measure("swing", midi([("X", [(0, 0, 60, 80)]), ("E03_SWING", [(320, 0, 60, 80), (480, 0, 60, 80)])]))
             == 320 / 480, "swing: off-beat beat fraction of the probe track")
    c.expect(mod.measure("velocity", midi([("D", [(0, 9, 36, 100), (0, 0, 60, 20)])])) == 100, "velocity: drum channel")
    idx = mod.tension_index([{"1": (10, 60, 60)}, {"1": (12, 62, 70)}, {"1": (14, 64, 80)}])
    c.expect(idx == [1.0, 2.0, 3.0], f"tension index rises with D, R and V: {idx}")

    entries, _ = freeze.load(EP.REPO)
    reg = freeze.read_registry(EP.REPO)

    def run(**kw):
        with tempfile.TemporaryDirectory() as td:
            sim = Sim(Path(td), **kw)
            res = mod.analyze(sim)
            ps = sim.out_dir / "per-song.json"
            return res, sim, (json.loads(ps.read_text(encoding="utf-8")) if ps.is_file() else None), \
                oracle_runner.load().validate(res, entries["E03"], reg)

    res, sim, ps, bad = run(k=8.0)  # US1-1
    pr = res.get("primary", {})
    c.expect(res["outcome"] == "support" and pr.get("p_raw") == 2.0 ** -24 and pr.get("estimate") == 1.0,
             f"US1-1 all monotone -> support, p 2^-24: {res.get('outcome')} {res.get('reason')} {pr.get('p_raw')}")
    c.expect(not bad, f"the result passes the runner's check (one primary p, ids, no adjusted value): {bad}")
    c.expect(isinstance(pr.get("mde"), float) and 0.6 < pr["mde"] < 0.85 and pr["n"] == 24,
             f"MDE at n 24 near the entry's 0.74: {pr.get('mde')}")
    c.expect(len(sim.calls) == 1 + 24 * (5 * 11 * 3 + 9 * 3), f"catalog + 3960 + 648 realisations: {len(sim.calls)}")
    c.expect(ps and len(ps["units"]) == 120 and ps["seeds"] == mod.SEEDS, "per-song.json: 5 x 24 units")
    ids = [s["id"] for s in res["secondaries"]]
    c.expect(len(ids) == 10 and "E03.permutation.swing" in ids and "E03.wilcoxon.tension" in ids, f"secondary ids: {ids}")
    inter = res["secondary"]["interaction"]
    c.expect(inter["estimate"] == 2.0 and inter["songs"] == 24, f"US2-1 planted interaction 8/4 = 2: {inter}")
    c.expect(set(res["secondary"]["rt_c16_2"].values()) == {"not upheld"}, "no dead zone: RT-C16-2 not upheld")
    probes = res["primary"]["by_param"]
    c.expect(probes["swing"]["probe_songs"] == 24 and 0 < probes["velocity"]["probe_songs"] < 24,
             "probe tracks counted (swing always, velocity for songs without drums)")

    mod.SONGS = mod.SONGS[:5]  # the planted cases on 5 songs (smallest exact one-sided p 2^-5, below 0.05)
    res, _, _, bad = run(flat="energy")  # US1-2
    c.expect(res["outcome"] == "null" and "energy" in res["reason"] and res["primary"]["p_raw"] > 0.05 and not bad,
             f"US1-2 flat parameter -> null naming it: {res.get('reason')} {bad}")
    res, _, _, _ = run(reverse="swing")  # US1-3
    c.expect(res["outcome"] == "contrary" and "swing" in res["reason"], f"US1-3 reversed -> contrary: {res.get('reason')}")
    res, _, _, _ = run(dead=("density", (0.0, 0.1, 0.2, 0.3, 0.4)))  # US1-4, US2-2
    c.expect(res["outcome"] == "null" and "dead zones" in res["reason"] and
             res["secondary"]["rt_c16_2"]["density"] == "upheld",
             f"US1-4 dead zones block support; share 0.4 > 0.25 upholds RT-C16-2: {res.get('reason')}")
    res, sim, _, _ = run(crash="velocity|main-05-0.5|20261204")  # US1-5
    bad = res.get("coverage", [])
    c.expect(res["outcome"] == "not_estimable" and len(bad) == 1 and sim.excluded and
             bad[0]["status"].startswith("excluded"), f"crash excluded, counted and listed: {bad}")
    res, _, _, _ = run(refuse="cross|main-02-t1-e0|20261203")
    c.expect(res["outcome"] == "not_estimable" and res["coverage"][0]["status"] == "refused:exit 5",
             "a refused realisation is an unobserved cell")
    res, sim, _, _ = run(export=False)
    c.expect(res["outcome"] == "not_estimable" and len(sim.calls) == 1, "no export -> not_estimable after the catalog")
    res, _, _, bad = run(fallback=True)
    c.expect(res["outcome"] == "support" and "sign test" in res["primary"]["test"] and not bad and
             any(s["id"] == "E03.sign.energy" for s in res["secondaries"]), "FR-006 runner fallback -> sign test")

    tree = ast.parse(ANALYSIS.read_text(encoding="utf-8"))
    names = {n.names[0].name for n in ast.walk(tree) if isinstance(n, (ast.Import, ast.ImportFrom)) and n.names} | \
            {n.module for n in ast.walk(tree) if isinstance(n, ast.ImportFrom)}
    c.expect(not names & {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"},
             f"no network or process module imported: {sorted(n for n in names if n)}")
    c.expect("r6-holdout" not in ANALYSIS.read_text(encoding="utf-8"), "FR-009 the analysis never names the holdout")

    if not (a.dev_bin and (Path(a.dev_bin) / "midigenesis_ws.exe").is_file()):  # Qt-free core build: no studio CLI
        print("skip: the real-entry dry run needs midigenesis_ws, which this build (Qt-free core) does not have")
        return c.done()
    bounded_dry_run(c, a.dev_bin)
    return c.done()


# The bounded dry run of the registered entry on a planted root with this build's `studio export`: two songs (main-01
# with drums, main-10 without) and one seed, by editing two lines of the planted copy of the analysis (the frozen
# analysis and its run of record keep 24 songs and 3 seeds). Never of record.
BOUNDS = [('SONGS = [f"main-{n:02d}" for n in range(1, 25)]', 'SONGS = ["main-01", "main-10"]'),
          ("SEEDS = [20261203, 20261204, 20261205]", "SEEDS = [20261203]")]


def bounded_dry_run(c, dev_bin):
    text = ANALYSIS.read_text(encoding="utf-8")
    for old, new in BOUNDS:
        c.expect(text.count(old) == 1, f"bounded dry run: the planted analysis has the line to bound: {old}")
        text = text.replace(old, new)
    files = {"scripts/experiments/e03/analysis.py": text, "scripts/experiments/validated_methods.json": None}
    # E03 was frozen before the MG-709 support-predicate lint (its predicate names holm_p and an intersection-union
    # p); recorded entries are never re-judged, so the planted root records E03 as the repository does.
    frozen = json.loads((EP.REPO / "scripts/experiments/frozen.json").read_text(encoding="utf-8"))
    files["scripts/experiments/frozen.json"] = json.dumps(
        {"schema": frozen["schema"], "runner_version": frozen["runner_version"],
         "entries": {"E03": frozen["entries"]["E03"]},
         "claim_table_rules": {"path": frozen["claim_table_rules"]["path"], "sha256": None}}, indent=2)
    for s in ("main-01", "main-10"):
        files[f"{SONG_DIR}/{s}.mgl"] = None
    with EP.EntryRoot("E03", files) as p:
        r, res = p.run(dev_bin=dev_bin)
        c.expect(res is not None and res.get("outcome") in ("support", "null", "contrary"),
                 f"bounded dry run: every cell observed, an outcome: {res and res.get('outcome')} "
                 f"{res and res.get('reason')} {r.stdout[-400:]} {r.stderr[-400:]}")
        ps = p.out / "per-song.json"
        units = json.loads(ps.read_text(encoding="utf-8"))["units"] if ps.is_file() else []
        rho = {(u["param"], u["song"]): u["rho"] for u in units}
        c.expect(len(units) == 10, f"bounded dry run: 5 parameters x 2 songs: {len(units)}")
        c.expect(all(rho.get((q, s), 0) > 0.9 for q in ("swing", "velocity", "density") for s in ("main-01", "main-10")),
                 f"bounded dry run: swing, velocity and density follow the set value on this build: {rho}")
        calls = [x["args"][0] for x in p.attempts() if x.get("kind") == "call"]
        c.expect(calls.count("export") == 2 * (5 * 11 + 9), f"bounded dry run: 128 realisations: {len(calls)}")
        print(f"dry run (never of record): outcome {res and res.get('outcome')}; rho {rho}")


if __name__ == "__main__":
    sys.exit(main())
