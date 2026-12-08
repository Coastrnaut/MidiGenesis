"""research.r6_e64 (MG-818, R6-228): the E64 null control and graded perturbations. The analyze() path runs on a
simulated studio CLI over two songs with planted outcomes; the registered entry then runs through the repository's runner
on a planted root with the slot's binaries (two songs, one perturbation cell each; a dry run, never of record).
Offline only."""
import ast
import importlib.util
import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
import entry_plant as EP  # noqa: E402

sys.path.insert(0, str(EP.REPO / "scripts" / "experiments"))
import smf  # noqa: E402

# MG-938 (B2): the pre-migration analysis from the oracle export (tests/evidence/entries/m3/CMakeLists.txt)
ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e64" / "analysis.py"
PPQ = 480
C_MAJOR = {0, 2, 4, 5, 7, 9, 11}


def load():
    spec = importlib.util.spec_from_file_location("e64_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def synthetic_smf() -> bytes:
    """Four tracks on the sixteenth grid: tempo, a C-major melody, a bass and drums (channel 9)."""
    melody = [60, 62, 64, 65, 67, 69, 71, 72]
    tracks = [{"name": "", "events": [(0, "tempo", 500000), (0, "metre", 4, 4)]}]
    for ch, pitches, step in ((0, melody, PPQ // 2), (1, [36, 43, 41, 38], PPQ), (9, [36, 38, 42], PPQ // 4)):
        ev = []
        for i in range(32):
            on, p = i * step, pitches[i % len(pitches)]
            ev += [(on, "on", ch, p, 90), (on + step // 2, "off", ch, p)]
        tracks.append({"name": "", "events": sorted(ev, key=lambda e: (e[0], e[1] == "on"))})
    return smf.write({"format": 1, "ppq": PPQ, "tracks": tracks})


def sim_metrics(path: Path):
    """Metric values a simulated `analyze` reports for a file."""
    if path.suffix in (".mgl", ".mgproj"):
        return {"harmony.chord_tone_ratio": 0.9, "sim.top_mean": 66.0, "sim.out_of_scale": 0.0, "sim.off_grid": 0.0,
                "sim.flat": 1.0, "sim.mean_pitch": 55.0}
    notes = smf.notes(smf.read(path.read_bytes()))
    pitched = [n for n in notes if n[5] != 9]
    by_track = {}
    for n in pitched:
        by_track.setdefault(n[0], []).append(n[2])
    return {"harmony.chord_tone_ratio": None,
            "sim.top_mean": round(max(sum(v) / len(v) for v in by_track.values()), 6),
            "sim.out_of_scale": round(sum(1 for n in pitched if n[2] % 12 not in C_MAJOR) / len(pitched), 6),
            "sim.off_grid": round(sum(1 for n in notes if n[1] % (PPQ // 4)) / len(notes), 6),
            "sim.flat": 1.0, "sim.mean_pitch": round(sum(n[2] for n in pitched) / len(pitched), 6)}


class Sim:
    """A simulated studio CLI: catalog, `export` (mgproj, mid) and `analyze --all`, with planted faults."""

    # Cards: sim.top_mean names the section plan, sim.mean_pitch the chord map (format loss when they move on the
    # plan -> SMF crossing); sim.flat names neither.
    CARDS = {"sim.top_mean": {"formula": "mean pitch of the top track per section"},
             "sim.mean_pitch": {"formula": "mean pitch", "unknown_when": "no chord map"},
             "sim.flat": {"formula": "1 when every note has the same velocity", "scope": "song"}}

    def __init__(self, tmp, catalog=True, null_move=None, null_unknown=None, writer_move=False, crash=None,
                 cards=None):
        self.root, self.out_dir = tmp, tmp / "out"
        self.out_dir.mkdir()
        self.cards = self.CARDS if cards is None else cards
        self.frozen_first = None
        self.catalog, self.null_move, self.null_unknown = catalog, null_move, null_unknown
        self.writer_move, self.crash = writer_move, crash
        self.calls, self.excluded, self.kept = [], [], []
        self.smf = synthetic_smf()

    def check(self, *a):
        pass

    def exclude(self, unit, reason):
        self.excluded.append((unit, reason))

    def keep_song(self, path, arm, unit, seed, **kw):
        self.kept.append((Path(path).name, arm, unit, seed))

    def studio(self, config, program, args, request=None, timeout=300):
        assert program == "midigenesis_ws" and config == "release"
        self.calls.append(list(args))
        if args == ["--help"]:
            ids = ["analyze", "export"] if self.catalog else ["info"]
            return 0, {"ok": True, "result": {"commands": [{"id": i} for i in ids]}}
        if args == ["metrics", "card", "--all"]:
            if self.cards == "absent":
                return 2, {"ok": False, "error": {"code": "studio.usage.unknown"}}
            return 0, {"ok": True, "result": {"cards": [{"id": k, "definition": d} for k, d in self.cards.items()]}}
        if args[0] == "analyze" and self.frozen_first is None:
            pj = self.out_dir / "perturbations.json"
            self.frozen_first = json.loads(pj.read_text(encoding="utf-8")) if pj.is_file() else {}
        src = Path(args[args.index("--input") + 1])
        song = src.parts[-3] if src.suffix in (".mid", ".mgproj") else src.stem
        if args[0] == "export":
            fmt, out = args[args.index("--format") + 1], Path(args[args.index("--out") + 1])
            name = "song.mgproj" if fmt == "mgproj" else "song.mid"
            (out / name).write_bytes(b"project" if fmt == "mgproj" else self.smf)
            return 0, {"ok": True, "result": {"files": [{"name": name}]}}
        if self.crash and self.crash in src.as_posix():
            return 3221225477, None
        vals = sim_metrics(src)
        if self.null_move and src.suffix == ".mgproj" and song == self.null_move[0]:
            vals[self.null_move[1]] = 0.5
        if self.null_unknown and src.parent.name == "smf2" and song == self.null_unknown[0]:
            vals[self.null_unknown[1]] = None
        if self.writer_move and src.name == "writer-identity.mid":
            vals["sim.flat"] = 0.0
        return 0, {"ok": True, "result": {"report": {"metrics": [
            {"id": k, "value": v, "unknown": v is None} for k, v in vals.items()]}}}


def has_commands(dev_bin) -> bool:
    exe = Path(dev_bin) / "midigenesis_ws.exe"
    if not exe.is_file():
        return False
    r = subprocess.run([str(exe), "studio", "--help", "--json"], capture_output=True, text=True, timeout=120)
    try:
        return {"analyze", "export"} <= {c.get("id") for c in json.loads(r.stdout)["result"]["commands"]}
    except (ValueError, KeyError, TypeError):
        return False


# The bounded dry run of the registered entry on a planted root: two songs (main-01, main-02) and one perturbation
# cell each (voice transposition by 3 semitones), bounded by editing lines of the planted copy of the analysis only (the
# frozen analysis and its run of record keep 24 songs x 3 kinds x 3 strengths). Never of record.
BOUNDS = [('SONGS = [f"main-{n:02d}" for n in range(1, 25)]', 'SONGS = ["main-01", "main-02"]'),
          ('    "transpose": {"strengths": [1, 3, 6],', '    "transpose": {"strengths": [3],'),
          ('\ndef discover(catalog):', 'KINDS = {"transpose": KINDS["transpose"]}\n\n\ndef discover(catalog):')]


def bounded_dry_run(c, dev_bin):
    text = ANALYSIS.read_text(encoding="utf-8")
    for old, new in BOUNDS:
        c.expect(text.count(old) == 1, f"bounded dry run: the planted analysis has the line to bound: {old.strip()}")
        text = text.replace(old, new)
    files = {"scripts/experiments/e64/analysis.py": text}
    for s in ("main-01", "main-02"):
        files[f"tests/fixtures/r6/main/songs/{s}.mgl"] = None
    with EP.EntryRoot("E64", files) as p:
        r, res = p.run(dev_bin=dev_bin)
        # The outcome is reported, never asserted: the dry run checks the pipeline, not the result (not of record).
        c.expect(res is not None and res.get("outcome") in ("support", "contrary"),
                 f"bounded dry run: a null-control outcome: {res and res.get('outcome')} {res and res.get('reason')} "
                 f"{r.stdout[-400:]} {r.stderr[-400:]}")
        pr = (res or {}).get("primary", {})
        c.expect(pr.get("n_songs") == 2 and pr.get("estimate") == len(pr.get("moved_metrics", []))
                 and all(m.get("crossings") for m in pr.get("moved_metrics", [])),
                 f"bounded dry run: violations over 2 songs, each with its crossing: {pr.get('estimate')}")
        print(f"note: bounded dry run (not of record): {pr.get('estimate')} null-control violation(s): " +
              ", ".join(f"{m['metric']} {'/'.join(m['crossings'])}" for m in pr.get("moved_metrics", [])))
        loss = (res or {}).get("secondary", {}).get("format_loss", {})
        c.expect("harmony.chord_tone_ratio" in loss, f"bounded dry run: the SMF crossing's format loss is described: {loss}")
        cov = (res or {}).get("coverage", [])
        c.expect([x["arm"] for x in cov] == ["null", "transpose-1"] * 2 and all(x["status"] == "observed" for x in cov),
                 f"bounded dry run: null + one perturbation cell per song observed: {cov}")
        pj = p.out / "perturbations.json"
        rec = json.loads(pj.read_text(encoding="utf-8")) if pj.is_file() else {}
        c.expect(rec.get("seed_base") == 20261203 and "transpose" in rec.get("kinds", {})
                 and rec.get("format_loss_rule", {}).get("card_inputs"),
                 "bounded dry run: perturbations.json records seeds, kinds, expected metrics and the card-named inputs")
        calls = [x["args"][:2] for x in p.attempts() if x.get("kind") == "call"]
        c.expect(calls.count(["export", "--input"]) == 6 and calls.count(["analyze", "--all"]) == 12,
                 f"bounded dry run: per song 3 exports and 6 analyses (base, project, 2 SMF, identity, 1 cell): {calls}")


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r6_e64")
    mod = load()
    c.expect(len(mod.SONGS) == 24 and mod.SEED == 20261203 and all(len(k["strengths"]) == 3 for k in mod.KINDS.values())
             and set(mod.KINDS) == {"displace", "transpose", "jitter"}, "E64 sizes, kinds, strengths and seed")
    c.expect(all(k["expected"] for k in mod.KINDS.values()), "expected metrics listed per kind before the run")
    song = smf.read(synthetic_smf())
    c.expect(smf.read(smf.write(song)) == song, "smf.write round trip: read(write(read(x))) == read(x)")
    c.expect(smf.read(smf.write(mod.rebuild(song, smf.notes(song)))) == song, "rebuild with unchanged notes is identity")

    mod.SONGS = ["main-01", "main-02"]  # the plan's test size: two songs
    mod.KINDS["displace"]["expected"] = ["sim.out_of_scale"]
    mod.KINDS["transpose"]["expected"] = ["sim.top_mean"]
    mod.KINDS["jitter"]["expected"] = ["sim.off_grid", "sim.flat"]

    def run(**kw):
        with tempfile.TemporaryDirectory() as td:
            sim = Sim(Path(td), **kw)
            res = mod.analyze(sim)
            pj, cj = sim.out_dir / "perturbations.json", sim.out_dir / "cells.json"
            rec = json.loads(pj.read_text(encoding="utf-8")) if pj.is_file() else None
            if rec is not None and cj.is_file():
                cr = json.loads(cj.read_text(encoding="utf-8"))
                rec["cells"], rec["cells_names_sha256"] = cr["cells"], cr["perturbations_sha256"]
            return res, sim, rec

    res, sim, rec = run()
    pr = res.get("primary", {})
    c.expect(res["outcome"] == "support" and pr.get("estimate") == 0 and pr.get("n_songs") == 2,
             f"US1-1 support, 0 null movers over 2 songs: {res.get('outcome')} {res.get('reason')}")
    c.expect(len(res["coverage"]) == 20 and all(x["status"] == "observed" for x in res["coverage"]),
             "2 songs x (1 null + 9 perturbation cells), all observed")
    c.expect(res["secondary"]["format_loss"] == {"harmony.chord_tone_ratio": 2, "sim.mean_pitch": 2, "sim.top_mean": 2},
             f"plan text -> SMF format loss (unknown, or a card naming the chord map or section plan), named with "
             f"counts: {res['secondary']['format_loss']}")
    rule = (sim.frozen_first or {}).get("format_loss_rule", {})
    c.expect(rule.get("card_inputs") == {"sim.mean_pitch": ["unknown_when"], "sim.top_mean": ["formula"]}
             and "cells" not in sim.frozen_first,
             f"perturbations.json with the card-named inputs is written before any arm runs: {rule}")
    c.expect(res["secondary"]["format_loss_rule"].get("perturbations_sha256") == rec.get("cells_names_sha256")
             and len(rec.get("cells_names_sha256") or "") == 64, "cells.json names the frozen perturbations.json sha256")
    c.expect(pr.get("mde", "").startswith("not_applicable") and "interval" not in pr and "p_raw" not in pr,
             "check: no interval, no p")
    g = {(r["kind"], r["metric"]): r for r in res["secondary"]["graded"]}
    top = g[("transpose", "sim.top_mean")]
    c.expect(top["monotone_share"] == 1.0 and top["spearman"] is not None and top["spearman"] > 0 and top["n_songs"] == 2,
             f"US2-1 graded transposition: monotone share 1 and a positive Spearman: {top}")
    flat = g[("jitter", "sim.flat")]
    c.expect(flat["monotone_share"] == 0.0 and flat["spearman"] is None, f"US2-3 an expected metric that never moves: {flat}")
    unexpected = {k: [x["metric"] for x in v] for k, v in res["secondary"]["unexpected"].items()}
    c.expect("sim.mean_pitch" in unexpected["displace"] and "sim.mean_pitch" in unexpected["transpose"]
             and "sim.mean_pitch" not in unexpected["jitter"], f"US2-2 unexpected movers named per kind: {unexpected}")
    c.expect(rec and rec["seed_base"] == 20261203 and set(rec["kinds"]) == {"displace", "transpose", "jitter"}
             and rec["kinds"]["transpose"]["strengths"] == [1, 3, 6], "perturbations.json: kinds, strengths, seeds")
    cells = {(x["song"], x["arm"]): x for x in rec["cells"]}
    c.expect(cells[("main-01", "displace-1")]["notes_changed"] == round(0.05 * 64)
             and cells[("main-01", "displace-3")]["notes_changed"] == round(0.30 * 64),
             "displacement moves the stated share of the 64 pitched notes; drums keep their pitches")
    c.expect(cells[("main-01", "transpose-2")]["notes_changed"] == 32, "transposition moves the top voice (32 notes)")
    c.expect(sum(1 for k in sim.kept if k[1] == "null") == 6 and sum(1 for k in sim.kept if k[1] == "identity") == 2
             and len(sim.kept) == 26, f"every written song is kept: {len(sim.kept)}")

    res, _, _ = run(null_move=("main-02", "sim.flat"))  # US1-2
    c.expect(res["outcome"] == "contrary" and res["primary"]["moved_metrics"] == [{"metric": "sim.flat", "songs": ["main-02"],
                                                                                   "crossings": ["project"]}]
             and res["primary"]["invalid_until_fixed"] == ["sim.flat"], f"US1-2 null mover named: {res.get('reason')}")
    res, _, _ = run(null_unknown=("main-01", "sim.top_mean"))
    c.expect(res["outcome"] == "contrary" and res["primary"]["invalid_until_fixed"] == ["sim.top_mean"],
             "a known -> unknown change under the SMF round trip is a move")
    cards = {k: v for k, v in Sim.CARDS.items() if k != "sim.mean_pitch"}
    res, _, _ = run(cards=cards)  # a known move on the plan -> SMF crossing the cards do not name
    c.expect(res["outcome"] == "contrary" and res["primary"]["moved_metrics"] ==
             [{"metric": "sim.mean_pitch", "songs": ["main-01", "main-02"], "crossings": ["plan_to_smf"]}]
             and "sim.mean_pitch" not in res["secondary"]["format_loss"],
             f"a crossing move that is neither unknown nor card-named is a violation: {res['primary'].get('moved_metrics')}")
    res, _, rec = run(cards="absent")
    c.expect(res["outcome"] == "contrary" and res["primary"]["invalid_until_fixed"] == ["sim.mean_pitch", "sim.top_mean"]
             and rec["format_loss_rule"]["card_inputs"] is None,
             f"without metric cards only unknown values are format loss: {res['primary'].get('invalid_until_fixed')}")
    res, _, _ = run(writer_move=True)
    c.expect(res["outcome"] == "not_estimable" and res["secondary"]["writer_moved"] == ["main-01", "main-02"]
             and {x["status"] for x in res["coverage"] if x["arm"] != "null"} == {"writer_moved"},
             "writer identity that moves a metric -> writer_moved cells, not_estimable")
    res, sim, _ = run(crash="main-01/displace-2")
    bad = [x for x in res["coverage"] if x["status"] != "observed"]
    c.expect(res["outcome"] == "not_estimable" and len(sim.excluded) == 1 and len(bad) == 1, f"crash excluded and listed: {bad}")
    res, sim, _ = run(catalog=False)  # US3-1
    c.expect(res["outcome"] == "not_estimable" and len(sim.calls) == 1 and len(res["coverage"]) == 20,
             "no analyze/export -> not_estimable after the catalog, coverage for every cell")

    tree = ast.parse(ANALYSIS.read_text(encoding="utf-8"))
    names = {n.names[0].name for n in ast.walk(tree) if isinstance(n, (ast.Import, ast.ImportFrom)) and n.names} | \
            {n.module for n in ast.walk(tree) if isinstance(n, ast.ImportFrom)}
    c.expect(not names & {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"},
             f"no network or process module imported: {sorted(n for n in names if n)}")

    if a.dev_bin and has_commands(a.dev_bin):
        bounded_dry_run(c, a.dev_bin)
    else:
        print("skip: the dry run needs midigenesis_ws with studio analyze and export, which this build does not have")
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
