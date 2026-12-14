"""research.r6_e31 (MG-788, R6-104): the E31 album coherence analysis.

First analyze() runs on a simulated studio CLI (workspace import, `auto album`, `auto log`, `album create`, `album
add-track`, `album arc`, `album relations`, `album duplicates`, an optional `album links`, `export`) for the spec's
scenarios: A above B (support), A equal to B (null), A below B (contrary), a build without `studio auto album`, a build
without the cross-track link command (the plan's blocker: not_estimable with every measurable secondary), albums with a
related-by-construction pair (out of the primary, in the sensitivity analysis) and a crash (excluded and listed). Then
the registered entry runs through the repository's runner on a planted root bounded to one album brief and one seed
with the slot's binaries (a dry run, never of record; skipped without midigenesis_ws). Offline only."""
import ast
import importlib.util
import json
import os
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
import entry_plant as EP  # noqa: E402

# MG-937 (B2, the platform plan M2): the pre-migration analysis from the oracle export (tests/evidence/entries/CMakeLists.txt)
ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e31" / "analysis.py"
sys.path.insert(0, str(EP.REPO / "scripts" / "experiments"))
RATES = {"A_better": {"A": 0.30, "B": 0.10, "C": 0.05}, "tie": {"A": 0.10, "B": 0.10, "C": 0.05},
         "A_worse": {"A": 0.00, "B": 0.20, "C": 0.05}}


def load():
    spec = importlib.util.spec_from_file_location("e31_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


class Sim:
    """A simulated studio host. mode: A_better, tie, A_worse, no_auto (no `auto album`), no_links (no `album links`).
    crash: an album|seed|arm key whose main command crashes."""

    def __init__(self, tmp, seeds, mode="A_better", crash=None):
        self.out_dir = tmp / "out"
        self.out_dir.mkdir()
        self.root, self.bin_dirs, self.seeds, self.fallback_active = EP.REPO, {"release": tmp}, seeds, False
        self.mode, self.crash = mode, crash
        self.ws, self.excluded, self.calls, self.songs = {}, [], [], []

    def check(self, *a):
        pass

    def exclude(self, unit, reason):
        self.excluded.append((unit, reason))

    def keep_song(self, path, arm, unit, seed, model="", command="", sources=()):
        assert Path(path).suffix == ".mid" and Path(path).is_file()
        self.songs.append((arm, unit, str(seed)))

    def workspace_import(self, config, source, into, seed):
        name = Path(into).name  # ws-album-NN-seed-ARM
        _, _, n, seed_s, arm = name.split("-")
        self.ws[str(into)] = {"album": f"album-{n}", "seed": int(seed_s), "arm": arm, "tracks": 0}
        return 0, {"ok": True}

    def rate(self, w):
        n = int(w["album"].split("-")[1])
        return RATES[self.mode if self.mode in RATES else "A_better"][w["arm"]] + 0.01 * (n % 5) * (w["arm"] == "A" and self.mode != "tie")

    def studio(self, config, program, args, request=None, timeout=300, env=None, cwd=None, label=None):
        assert config == "release" and program == "midigenesis_ws"
        self.calls.append(list(args))
        w = self.ws[args[args.index("--project") + 1]]
        key = f"{w['album']}|{w['seed']}|{w['arm']}"
        if args[0] == "export":
            out = Path(args[args.index("--out") + 1])
            assert out.is_dir()
            (out / "song.mid").write_bytes(b"MThd")
            return 0, {"ok": True, "result": {"outcome": "exported"}}
        if args[:2] == ["auto", "album"]:
            if self.mode == "no_auto":
                return 2, {"ok": False, "error": {"code": "studio.usage.unknown_command"}}
            if self.crash == key:
                return 3221225477, None
            brief = json.loads(Path(args[args.index("--album-brief") + 1]).read_text(encoding="utf-8"))
            assert brief["schema"] == "mg.auto.album_brief/1" and len(brief["plans"]) == 6
            items = {"duplicate:t1:t2": True, "relation.key:t1:t2": True, "relation.tempo:t1:t2": False}
            return 0, {"ok": True, "result": {"outcome": "satisfied", "evaluations": 66, "log_run": 1,
                                              "checks": [{"round": 0, "items": items}],
                                              "track_branches": [f"auto-album/run-1/t{k}" for k in range(1, 7)]}}
        if args[:2] == ["auto", "log"]:
            return 0, {"ok": True, "result": {"records": [{"step": {"kind": "album_check",
                                                                    "evaluation": {"sequence_percentile": 10.0}}}]}}
        if args[:2] == ["album", "create"]:
            album = json.loads(Path(args[args.index("--file") + 1]).read_text(encoding="utf-8"))
            assert album["bible"]["keys"] and (album["bible"]["tempo_band"]["max"] == 300) == (w["arm"] == "C")
            return 0, {"ok": True, "result": {"outcome": "created"}}
        if args[:2] == ["album", "add-track"]:
            if self.crash == key:
                return 3221225477, None
            w["tracks"] += 1
            return 0, {"ok": True, "result": {"outcome": "added"}}
        if args[:2] == ["album", "arc"]:
            assert args[args.index("--order-profile") + 1] == "classic-v1"
            return 0, {"ok": True, "result": {"arc": {"percentile": 40.0}}}
        if args[:2] == ["album", "relations"]:
            p = {"key": {"outcome": "pass"}, "tempo": {"outcome": "fail" if w["arm"] == "C" else "pass"}}
            return 0, {"ok": True, "result": {"pairs": [p] * 5}}
        if args[:2] == ["album", "duplicates"]:
            return 0, {"ok": True, "result": {"report": {"pairs": [{"verdict": "clear"}]}}}
        assert args[:2] == ["album", "links"], args
        if self.mode == "no_links":
            return 2, {"ok": False, "error": {"code": "studio.usage.unknown_command"}}
        r = self.rate(w)
        return 0, {"ok": True, "result": {"rate_over_chance": r, "contour_over_chance": r / 2}}


def simulate(mod, mode, **kw):
    with tempfile.TemporaryDirectory() as td:
        tmp = Path(td)
        sim = Sim(tmp, [11, 12, 13, 14, 15], mode=mode, **kw)
        res = mod.analyze(sim)
        files = {f.name: json.loads(f.read_text(encoding="utf-8")) for f in sim.out_dir.glob("*.json")}
        return res, sim, files


def simulation(c):
    mod = load()
    c.expect(mod.ALBUMS == 24 and mod.TRACKS == 6 and mod.SEEDS_USED == 3,
             "registered design: 24 album briefs x 6 tracks x 3 seeds")
    briefs = mod.album_briefs(EP.REPO)
    c.expect(briefs[0]["songs"] == [f"main-0{n}" for n in range(1, 7)] and briefs[23]["songs"][1] == "main-01",
             "album i holds songs i..i+5, wrapping at 24")
    rel = [b["id"] for b in briefs if b["related"]]
    c.expect(len(rel) == 9 and "album-02" in rel and "album-04" not in rel,
             f"albums with main-02+03 or main-13+15 are related_by_construction: {rel}")
    c.expect(briefs[0]["album"]["tracks"][0]["key"] == "C major" and briefs[0]["album"]["tracks"][0]["tempo"] == 124,
             "track key and tempo from the song's KEY and TEMPO lines")

    res, sim, files = simulate(mod, "A_better")  # US1 AS1
    p = res.get("primary") or {}
    c.expect(res["outcome"] == "support" and p.get("estimate", 0) > 0 and p.get("p_raw", 1) < 0.05,
             f"US1-1 A above B: support: {res['outcome']} {p.get('estimate')} {p.get('p_raw')}")
    c.expect(p.get("n_units") == 15 and sorted(p.get("excluded_related") or []) == sorted(rel),
             f"US2-2 related albums out of the primary (15 of 24): {p.get('n_units')}")
    c.expect((res["secondary"].get("sensitivity_with_related") or {}).get("n_units") == 24,
             "US2-2 sensitivity analysis with the related albums (24)")
    c.expect({x["id"] for x in res["secondaries"]} == {"B-C", "A-C", "A-B.contour"} and
             all("p_raw" in x for x in res["secondaries"]) and "holm" not in json.dumps(res).lower(),
             "US2-1 B-C, A-C, A-B.contour each with one raw p under an id; no adjusted value")
    c.expect(res["secondary"]["order_percentile"]["B_classic_v1"] == 40.0 and
             res["secondary"]["order_percentile"]["A_chosen"] == 10.0, "order percentiles of B (classic-v1) and A")
    c.expect(res["secondary"]["conformance"]["C"]["relations_pass"] == 0.5 and
             res["secondary"]["conformance"]["B"]["relations_pass"] == 1.0, "conformance per arm")
    c.expect(res["secondary"]["b_c_by_construction"] is True, "B vs C labelled by_construction on these fixtures")
    c.expect("limitation" in res and "not an independent detector" in res["limitation"], "FR-007 limitation stated")
    c.expect(set(files) == {"albums.json", "conformance.json", "orders.json", "raw.json"}, f"run files written: {sorted(files)}")
    raw_units = {r["unit"] for r in files["raw.json"]["rows"]}
    c.expect(len(raw_units) == 15 and not raw_units & set(rel),
             f"chore C20: raw.json holds the 15 unrelated albums, no related pair: {sorted(raw_units & set(rel))}")
    c.expect(len(sim.songs) == 24 * 3 * 3 * 6, f"FR-008 every realised song kept: {len(sim.songs)}")
    res, _, _ = simulate(mod, "tie")  # US1 AS2
    c.expect(res["outcome"] == "null" and "mde" in res["primary"], f"US1-2 equal: null with MDE: {res['outcome']}")
    res, _, _ = simulate(mod, "A_worse")  # US1 AS3
    c.expect(res["outcome"] == "contrary", f"US1-3 A below B: contrary: {res['outcome']}")
    res, _, _ = simulate(mod, "no_auto")  # US1 AS4
    c.expect(res["outcome"] == "not_estimable" and "auto album" in res["reason"] and res["coverage"],
             f"US1-4 no studio auto album: not_estimable: {res.get('reason')}")
    res, _, _ = simulate(mod, "no_links")  # plan blocker
    c.expect(res["outcome"] == "not_estimable" and "cross-track link command" in res["reason"] and
             res["secondary"]["order_percentile"]["B_classic_v1"] == 40.0 and "primary" not in res,
             f"blocker: no link command -> not_estimable, secondaries still measured: {res.get('reason')}")
    res, sim, _ = simulate(mod, "A_better", crash="album-05|12|B")  # US2 AS4
    c.expect(any(u.startswith("album-05|12|B|add") for u, _ in sim.excluded) and
             any(x["status"] == "excluded" for x in res["coverage"]), f"US2-4 crash excluded and listed: {sim.excluded}")
    EP.raw_table_checks(c, "E31", lambda: (lambda r: (r[0], r[2].get("raw.json")))(
        simulate(mod, "A_better", crash="album-05|12|B")), failed=["album-05"])
    tree = ast.parse(ANALYSIS.read_text(encoding="utf-8"))
    names = {n.names[0].name for n in ast.walk(tree) if isinstance(n, ast.Import)} | \
            {n.module for n in ast.walk(tree) if isinstance(n, ast.ImportFrom)}
    c.expect(not names & {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"},
             f"SC-003 no network or process module in the analysis: {sorted(names)}")


BOUNDS = [("ALBUMS, TRACKS, SEEDS_USED = 24, 6, 3", "ALBUMS, TRACKS, SEEDS_USED = 1, 6, 1")]


def dry(c, a):
    if not (a.dev_bin and EP.exe(a.dev_bin, "midigenesis_ws").is_file()):  # Qt-free core build: no studio CLI
        print("skip: the real-entry dry run needs midigenesis_ws, which this build (Qt-free core) does not have")
        return
    text = ANALYSIS.read_text(encoding="utf-8")
    for old, new in BOUNDS:
        c.expect(text.count(old) == 1, f"bounded dry run: the analysis has the line to bound: {old}")
        text = text.replace(old, new)
    files = {"scripts/experiments/e31/analysis.py": text}
    for n in range(1, 25):
        files[f"tests/fixtures/r6/main/songs/main-{n:02d}.mgl"] = None
    for rel in ("scripts/experiments/stats.py", "scripts/experiments/validated_methods.json"):
        files[rel] = None
    with EP.EntryRoot("E31", files, recorded=True) as p:  # the recorded hash (freeze never re-judges it)
        r, res = p.run("--seeds", "20261203", dev_bin=a.dev_bin)
        c.expect(res is not None and res.get("outcome") in ("support", "null", "contrary", "not_estimable"),
                 f"bounded dry run: an outcome word: {res and res.get('outcome')} {res and res.get('reason')} "
                 f"{r.stdout[-400:]} {r.stderr[-800:]}")
        if res is None:
            return
        c.expect(res.get("outcome") != "not_estimable" or "cross-track link command" in (res.get("reason") or ""),
                 f"one album brief: only the link-command blocker may make it not_estimable: {res.get('reason')}")
        c.expect(all(x["status"] == "ok" for x in res.get("coverage") or [{"status": "none"}]),
                 f"every arm ran on the real studio commands: {res.get('coverage')}")
        for f in ("albums.json", "conformance.json", "orders.json"):
            c.expect((p.out / f).is_file(), f"bounded dry run wrote {f}")
        man = json.loads((p.out / "manifest.json").read_text(encoding="utf-8"))
        c.expect(man.get("mode") == "dry", f"never of record: mode {man.get('mode')}")
        c.expect((man.get("songs") or {}).get("count") == 3 * 6, f"FR-008 18 songs kept: {man.get('songs')}")


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r6_e31")
    simulation(c)
    dry(c, a)
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
