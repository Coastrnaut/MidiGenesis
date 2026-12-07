"""research.r6_e07 (MG-774, R6-028): the E07 MIDI export roundtrip census. The analyze() path runs on a simulated
studio CLI that writes package folders (SMF + export drop report) and re-imported SMF files with planted differences,
and on a synthetic recorded corpus read through the R6-220 loader; the registered entry then runs, bounded to two
units, through the repository's runner on a planted root with the slot's binaries (a dry run, never of record).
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

# MG-939 (B2): the pre-migration analysis from the oracle export (tests/evidence/entries/m3/CMakeLists.txt)
ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e07" / "analysis.py"
sys.path.insert(0, str(EP.REPO / "scripts" / "experiments"))

BASE = [(60, 0, 96, 80), (62, 96, 96, 80), (64, 192, 96, 80)]  # (pitch, onset, duration, velocity)


def load():
    spec = importlib.util.spec_from_file_location("e07_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def vlq(n):
    out = [n & 0x7F]
    while n > 127:
        n >>= 7
        out.insert(0, (n & 0x7F) | 0x80)
    return bytes(out)


def chunk(events):
    """events: (absolute tick, bytes) -> an MTrk chunk."""
    body, last = b"", 0
    for tick, data in sorted(events, key=lambda e: e[0]) + [(max([e[0] for e in events] + [0]), b"\xff\x2f\x00")]:
        body += vlq(tick - last) + data
        last = tick
    return b"MTrk" + len(body).to_bytes(4, "big") + body


def song(notes=BASE, tempo=500000, metre=(4, 2), name="LEAD"):
    """A two-track SMF: a conductor track (tempo, metre) and one named note track."""
    cond = [(0, b"\xff\x51\x03" + tempo.to_bytes(3, "big")), (0, b"\xff\x58\x04" + bytes([metre[0], metre[1], 24, 8]))]
    tr = [(0, b"\xff\x03" + bytes([len(name)]) + name.encode())]
    for p, on, d, v in notes:
        tr += [(on, bytes([0x90, p, v])), (on + d, bytes([0x80, p, 0]))]
    return b"MThd\x00\x00\x00\x06\x00\x01\x00\x02\x00\x60" + chunk(cond) + chunk(tr)


SMF_ITEM = {"kind": "notes", "target": "song/full_composition.mid", "track": 1, "trackName": "LEAD",
            "disposition": "dropped", "detail": "planted"}
XML_ITEM = {"kind": "velocities", "target": "score.musicxml", "track": 1, "trackName": "LEAD",
            "disposition": "dropped", "detail": "planted"}


class Sim:
    """A simulated studio CLI. `plant` maps a unit stem to (A spec, B spec, drop items) where a spec is song() kwargs."""

    def __init__(self, tmp, plant=None, crash=None, catalog=("export", "snapshot"), corpus_files=None):
        self.root, self.out_dir = tmp, tmp / "out"
        self.out_dir.mkdir()
        self.bin_dirs = {"release": tmp}
        self.seeds = [20261203]
        self.plant, self.crash, self.catalog = plant or {}, crash, catalog
        self.calls, self.excluded, self.checks, self.last = [], [], [], None
        for rel in ("tests/fixtures/mgl/genres/pop.mgl", "tests/fixtures/r6/main/songs/main-01.mgl"):
            (tmp / rel).parent.mkdir(parents=True, exist_ok=True)
            (tmp / rel).write_text("MGL 1\n", encoding="utf-8")
        files = corpus_files or {"scripts/experiments/corpus_sources.json": json.dumps(
            {"schema": "midigenesis.r6.corpus_sources.v1", "sources": [
                {"id": "absent", "kind": "mg286_run", "path": "ev/MG-286/absent", "provider": "claude"}]})}
        for rel, text in files.items():
            (tmp / rel).parent.mkdir(parents=True, exist_ok=True)
            (tmp / rel).write_bytes(text.encode("utf-8"))  # LF kept: the loader hashes the bytes

    def check(self, *a):
        self.checks.append(a)

    def exclude(self, unit, reason):
        self.excluded.append((unit, reason))

    def studio(self, config, program, args, request=None, timeout=300, env=None, cwd=None, label=None):
        assert config == "release" and program == "midigenesis_ws", (config, program)
        self.calls.append(list(args))
        if args == ["--help"]:
            return 0, {"ok": True, "result": {"commands": [{"id": c, "summary": "s"} for c in self.catalog]}}
        if args[0] == "export":
            assert args[args.index("--format") + 1] == "package"
            self.last = Path(args[args.index("--input") + 1]).stem
            if ("export", self.last) == self.crash:
                return 3221225477, None
            a, _, items = self.plant.get(self.last, ({}, {}, []))
            out = Path(args[args.index("--out") + 1]) / "song"
            out.mkdir(parents=True)
            (out / "full_composition.mid").write_bytes(song(**a))
            (out / "export_report.json").write_text(json.dumps({"items": items}), encoding="utf-8")
            return 0, {"ok": True, "result": {}}
        assert args[0] == "snapshot" and args[args.index("--input") + 1].endswith("full_composition.mid"), args
        if ("snapshot", self.last) == self.crash:
            return 3221225477, None
        _, b, _ = self.plant.get(self.last, ({}, {}, []))
        Path(args[args.index("--out") + 1]).write_bytes(song(**b))
        return 0, {"ok": True, "result": {}}


PLAN_X8 = "MGL 1\nTEMPO 90\nSECTION A 2 BARS { TYPE verse }\n"
PLAN_C = "MGL 1\nTEMPO 120\nSECTION B 2 BARS { TYPE chorus }\n"


def recorded_corpus():
    """Two accepted plans (the X8 identity local-llm-tools P012 seed 2026 and a Claude plan), one failed cell, one
    plan whose sha256 differs from its cell."""
    def sha(t):
        return hashlib.sha256(t.encode()).hexdigest()

    def jl(rows):
        return "".join(json.dumps(r, sort_keys=True) + "\n" for r in rows)
    base = {"requests": 1, "repairs": 0, "midi_sha256": "ab" * 32, "stop_reasons": ["end_turn"]}
    loc, cla = "ev/MG-286/fx-local", "ev/MG-286/fx-claude"
    return {
        f"{loc}/mgl/local-llm-tools_P012_2026.mgl": PLAN_X8,
        f"{loc}/cells.jsonl": jl([dict(base, arm="local-llm-tools", prompt="P012", seed=2026, status="ok",
                                       model="local-fixture-model", mgl_sha256=sha(PLAN_X8)),
                                  dict(base, arm="local-llm-tools", prompt="P003", seed=2026, status="failed",
                                       model="local-fixture-model", mgl_sha256=None)]),
        f"{cla}/mgl/claude-direct-mgl_P001_2026.mgl": PLAN_C,
        f"{cla}/mgl/claude-tools_P004_2026.mgl": PLAN_C,
        f"{cla}/cells.jsonl": jl([dict(base, arm="claude-direct-mgl", prompt="P001", seed=2026, status="ok",
                                       model="claude-fixture-model", mgl_sha256=sha(PLAN_C)),
                                  dict(base, arm="claude-tools", prompt="P004", seed=2026, status="ok",
                                       model="claude-fixture-model", mgl_sha256="00" * 32)]),
        "scripts/experiments/corpus_sources.json": json.dumps({"schema": "midigenesis.r6.corpus_sources.v1", "sources": [
            {"id": "fx-claude", "kind": "mg286_run", "path": cla, "provider": "claude", "date": "2026-12-01"},
            {"id": "fx-local", "kind": "mg286_run", "path": loc, "provider": "local", "date": "2026-12-02"}]}),
    }


# The bounded dry run: one engine fixture and one song (the frozen analysis keeps the full census).
BOUNDS = [('ENGINE_DIRS = ("tests/fixtures/mgl/corpus/songs", "tests/fixtures/mgl/corpus/exercises", '
           '"tests/fixtures/mgl/genres")', 'ENGINE_DIRS = ("tests/fixtures/mgl/genres",)'),
          ('SONG_IDS = [f"main-{n:02d}" for n in range(1, 25)]', 'SONG_IDS = ["main-01"]')]


def bounded_dry_run(c, dev_bin):
    text = ANALYSIS.read_text(encoding="utf-8")
    for old, new in BOUNDS:
        c.expect(text.count(old) == 1, f"bounded dry run: the planted analysis has the line to bound: {old}")
        text = text.replace(old, new)
    files = {"scripts/experiments/e07/analysis.py": text, "scripts/experiments/smf.py": None,
             "scripts/experiments/corpus.py": None, "scripts/experiments/corpus_sources.json": None,
             "tests/fixtures/mgl/genres/pop.mgl": None, "tests/fixtures/r6/main/songs/main-01.mgl": None}
    with EP.EntryRoot("E07", files) as p:
        r, res = p.run(dev_bin=dev_bin)
        ok = res is not None and res.get("outcome") in ("support", "contrary")
        c.expect(ok, f"bounded dry run: both units observed, a census verdict: {res and res.get('outcome')} "
                     f"{res and res.get('reason')} {r.stdout[-400:]} {r.stderr[-600:]}")
        if not ok:
            return
        c.expect(res["primary"]["n_units"] == 2 and res["primary"]["notes"] > 0, "bounded dry run: 2 units with notes")
        sec = res["secondary"]
        c.expect(sec["paths"]["decompile"]["status"] == "not_estimable", "bounded dry run: decompile not_estimable")
        c.expect(sec["recorded"]["status"] == "not_estimable" and sec["recorded"]["missing_sources"],
                 "bounded dry run: recorded sources absent -> recorded part not_estimable with the sources")
        for name in ("units.json", "roundtrip-paths.json"):
            c.expect((p.out / name).is_file(), f"bounded dry run: {name} written")
        dev = (p.out / "deviations.md").read_text(encoding="utf-8") if (p.out / "deviations.md").is_file() else ""
        c.expect("RP-169 U1" in dev, "bounded dry run: deviations.md names RP-169 U1")
        progs = {x.get("program") for x in p.attempts() if x.get("kind") == "call"}
        c.expect(progs == {"midigenesis_ws"}, f"only the release studio host is called: {progs}")
        man = json.loads((p.out / "manifest.json").read_text(encoding="utf-8"))
        c.expect(man.get("mode") == "dry", f"never of record: mode {man.get('mode')}")


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r6_e07")
    mod = load()
    c.expect(len(mod.SONG_IDS) == 24 and mod.SEED == 20261203, "E07 sizes: 24 songs, seed 20261203")
    c.expect(sum(len(list((EP.REPO / d).glob("*.mgl"))) for d in mod.ENGINE_DIRS) == 26, "26 engine fixtures")
    c.expect(any("RP-169 U1" in d for d in mod.DEVIATIONS), "DEVIATIONS names RP-169 U1")
    mod.SONG_IDS = ["main-01"]

    def run(**kw):
        with tempfile.TemporaryDirectory() as td:
            sim = Sim(Path(td), **kw)
            res = mod.analyze(sim)
            outs = {f.name: json.loads(f.read_text(encoding="utf-8")) for f in sim.out_dir.glob("*.json")}
            return res, sim, outs

    res, sim, outs = run()  # US1-1
    c.expect(res["outcome"] == "support" and res["primary"]["estimate"] == 1.0 and res["primary"]["n_units"] == 2 and
             res["primary"]["notes"] == 6, f"US1-1 support, 2 units, 6 notes exact: {res.get('outcome')} {res.get('reason')}")
    c.expect(res["secondary"]["drop_report"]["unreported"] == 0 and
             res["secondary"]["tempo_metre"] == {"units": 2, "tempo_identical": 2, "metre_identical": 2},
             "US1-1 no unreported difference, tempo and metre identical")
    c.expect("p_raw" not in res["primary"] and "interval" not in res["primary"] and
             res["primary"]["mde"].startswith("not_applicable"), "check: no p, no interval")
    c.expect(sorted(outs) == ["roundtrip-paths.json", "units.json"] and len(outs["units.json"]) == 2,
             "units.json (both units) and roundtrip-paths.json written")
    c.expect(res["secondary"]["rt_c19_2"]["status"] == "not_estimable", "RT-C19-2 not_estimable with its reason")

    lost = ({}, {"notes": BASE[:2]}, [SMF_ITEM])  # US1-2
    res, _, _ = run(plant={"pop": lost})
    c.expect(res["outcome"] == "support" and res["secondary"]["drop_report"]["reported"] == 1 and
             abs(res["primary"]["estimate"] - 5 / 6) < 1e-6,
             f"US1-2 lost note covered by an SMF drop item -> reported, support, 5/6: {res.get('reason')}")
    bad = ({}, {"notes": BASE[:2], "tempo": 400000, "metre": (3, 2)}, [XML_ITEM])  # US1-3
    res, _, _ = run(plant={"main-01": bad})
    un = res["secondary"]["drop_report"]["unreported_list"]
    c.expect(res["outcome"] == "contrary" and sorted((d["kind"], d["track"]) for d in un) ==
             [("metre", None), ("notes", "LEAD"), ("tempo", None)] and all(d["unit"] == "main-01" for d in un),
             f"US1-3 note, tempo and metre differences with only a MusicXML item -> 3 unreported, contrary: {un}")
    c.expect(res["secondary"]["tempo_metre"]["tempo_identical"] == 1, "US1-3 tempo identity 1 of 2")
    res, _, _ = run(catalog=("snapshot", "metrics"))  # US1-4
    c.expect(res["outcome"] == "not_estimable" and "export" in res["reason"] and res["coverage"],
             "US1-4 no export command -> not_estimable with coverage")
    res, sim, _ = run(crash=("snapshot", "pop"))
    nobs = [x for x in res.get("coverage", []) if x["status"] != "observed"]
    c.expect(res["outcome"] == "not_estimable" and len(sim.excluded) == 1 and len(nobs) == 1,
             f"crash excluded, listed, incomplete census: {nobs}")
    dur = ({}, {"notes": [(60, 0, 48, 80)] + BASE[1:]}, [SMF_ITEM])  # RT-C08-2: duration only
    res, _, _ = run(plant={"pop": dur})
    rt = res["secondary"]["rt_c08_2"]
    c.expect(rt["upheld"] and rt["counterexamples"] == [{"unit": "pop", "seed": 20261203, "exact_diff": 2,
                                                         "onset_pitch_unmatched": 0}],
             f"RT-C08-2 upheld on a duration-only difference (method 1: 2, method 2: 0): {rt}")
    c.expect(res["secondary"]["paths"]["decompile"]["status"] == "not_estimable" and res["outcome"] == "support",
             "US2-2 no decompile command -> decompile path not_estimable, outcome unaffected")

    res, sim, outs = run()  # US2-3
    rec = res["secondary"]["recorded"]
    c.expect(rec["status"] == "not_estimable" and rec["missing_sources"] == ["ev/MG-286/absent"] and
             not any("local-llm" in " ".join(x) for x in sim.calls),
             "US2-3 recorded sources absent -> not_estimable with the sources; no cell synthesised")
    res, sim, outs = run(corpus_files=recorded_corpus(), plant={"claude-direct-mgl_P001_2026": lost})  # US2-1
    rec, paths = res["secondary"]["recorded"], outs["roundtrip-paths.json"]
    items = paths["recorded_items"]
    c.expect(rec["status"] == "observed" and rec["accepted"] == 2 and rec["failed_by_arm"] == {"local-llm-tools": 1}
             and [x["reason"] for x in rec["excluded"]] == ["mgl_sha256_mismatch"],
             f"US2-1 two accepted, failed cell counted not scored, mismatched plan excluded: {rec}")
    c.expect([x["unit"] for x in items] == ["local-llm-tools_P012_2026", "claude-direct-mgl_P001_2026"] and
             items[0]["x8"] and items[0]["label"] == "recorded local-fixture-model 2026-12-02",
             f"US2-1 X8 plan listed first with its recorded label: {[x['unit'] for x in items]}")
    ex = res["secondary"]["paths"]["export"]
    c.expect(ex["recorded:local"]["with_lost_or_added_note"] == 0 and ex["recorded:claude"]["with_lost_or_added_note"]
             == 1 and ex["recorded:claude"]["items"] == 1 and "recorded" not in " ".join(k for k in ex if ":" not in k),
             f"US2-1 per-path counts, Claude and local never pooled: {ex}")
    c.expect(res["outcome"] == "support" and res["primary"]["n_units"] == 2,
             "recorded plans never decide the census outcome")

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
