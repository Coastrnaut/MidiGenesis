"""research.r6_e02 (MG-783, R6-053): the registered E02 analysis (scripts/experiments/e02/analysis.py) on a simulated
studio CLI whose realisations follow the plan's sections (planted effects: flat loses the form, identical arms,
reversed, THEME effect, key change under flat, uncompilable ablation), over the 24 R6-004 songs and a small synthetic
MG-286 corpus read through the R6-220 loader; then a dry run of the real E02 entry on a planted root with the slot's
binaries over two songs and one seed (never of record). Offline only."""
import ast
import hashlib
import importlib.util
import json
import os
import re
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
import entry_plant as EP  # noqa: E402

ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e02" / "analysis.py"  # MG-930 B2: the oracle export
sys.path.insert(0, str(EP.REPO / "scripts" / "experiments"))
import corpus  # noqa: E402
import freeze  # noqa: E402
import run_experiment  # noqa: E402
import oracle_runner  # noqa: E402  (MG-963: moved runner names from the evidence.r7_oracle_runner export)
import smf  # noqa: E402

NAMES = ["C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"]
CLA, LOC = "ev/MG-286/fx-claude", "ev/MG-286/fx-local"
REC_PLAN = ("MGL 1\nKEY D_MINOR\nTEMPO 90\nMETER 4/4\nSECTION VERSE_1 8 BARS { TYPE VERSE; ENERGY 0.5 }\n"
            "SECTION CHORUS_1 8 BARS { TYPE CHORUS; ENERGY 0.8 }\nTHEME T { MOTIF D4 F4 A4; RHYTHM 1/4 1/4 1/2 }\n"
            "TRACK LEAD { ROLE LEAD; REGISTER D4..D5; THEME T; SECTIONS CHORUS_1 }\n")
CARDS = [{"id": i, "family": f, "definition": {"units": "ratio 0..1 (normalized)"}} for i, f in
         (("baseline.harmony.a", "baseline.harmony"), ("baseline.melody.b", "baseline.melody"),
          ("arrangement.register_collisions", "baseline.arrangement"), ("form.motif_recurrence", "baseline.longform"))]


def load():
    spec = importlib.util.spec_from_file_location("e02_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


MOD = load()


def song_bytes(secs, uniform=False):
    """An SMF with one bar of notes per section bar; each section TYPE plays its own channel pair."""
    types, events, bar = [], [(0, "metre", 4, 4)], 1920
    for s in (secs if not uniform else [{"type": "X", "bars": sum(x["bars"] for x in secs) or 8}]):
        types += [s["type"]] if s["type"] not in types else []
        for _ in range(s["bars"]):
            t = len([e for e in events if e[1] == "on"]) // 2 * bar
            for ch in (0, 1 + types.index(s["type"]) % 14):
                events += [(t, "on", ch, 60, 90), (t + 480, "off", ch, 60)]
    events.sort(key=lambda e: (e[0], 0 if e[1] == "off" else 1))
    return smf.write({"format": 1, "ppq": 480, "tracks": [{"name": "", "events": events}]})


class Sim:
    """A simulated studio CLI. mode: effect (flat loses the form), same (every arm uniform), reverse (full uniform,
    flat structured), theme (THEME arm loses the form too); key_shift (flat realises another key); refuse (plan stems)."""

    def __init__(self, tmp, files=None, mode="effect", key_shift=False, refuse=(), crash=(), fallback=False):
        self.root, self.out_dir = tmp, tmp / "out"
        self.out_dir.mkdir()
        self.seeds = [20261203, 20261204]
        self.mode, self.key_shift, self.refuse, self.crash = mode, key_shift, set(refuse), set(crash)
        self.fallback_active, self.calls, self.excluded = fallback, [], []
        for rel in ("tests/fixtures/r6/main/songs", "tests/fixtures/r6/main/sidecars"):
            for f in (EP.REPO / rel).iterdir():
                (tmp / rel).mkdir(parents=True, exist_ok=True)
                (tmp / rel / f.name).write_bytes(f.read_bytes())
        files = files if files is not None else corpus_files(present=True)
        for rel, text in files.items():
            (tmp / rel).parent.mkdir(parents=True, exist_ok=True)
            (tmp / rel).write_bytes(text.encode("utf-8"))
        (tmp / corpus.TUNING_SIDECAR).parent.mkdir(parents=True, exist_ok=True)
        (tmp / corpus.TUNING_SIDECAR).write_bytes((EP.REPO / corpus.TUNING_SIDECAR).read_bytes())

    def check(self, *a):
        pass

    def exclude(self, unit, reason):
        self.excluded.append((unit, reason))

    def arm(self, path):
        return path.name.split(".")[-2] if path.name.count(".") >= 2 else "full"

    def studio(self, config, program, args, request=None, timeout=300, env=None, cwd=None, label=None):
        assert config == "release" and program == "midigenesis_ws"
        self.calls.append(list(args))
        if args[:3] == ["metrics", "card", "--all"]:
            return 0, {"ok": True, "result": {"cards": CARDS}}
        if args[0] == "reproduce":
            stem = Path(args[2]).name[:-4]
            return (5, {"ok": False}) if stem in self.refuse else (0, {"ok": True, "result": {}})
        if args[0] == "snapshot":
            plan = Path(args[args.index("--input") + 1])
            if plan.name[:-4] in self.crash:
                return 3221225477, None
            arm = self.arm(plan)
            full = plan.with_name(plan.name.rsplit(".", 2)[0] + ".full.mgl")
            secs = MOD.sections(MOD.statements(plan.read_text(encoding="utf-8")))
            uniform = {"effect": arm in ("flat", "looped"), "same": True, "theme": arm in ("flat", "looped", "theme"),
                       "reverse": arm != "flat"}[self.mode]
            if self.mode == "reverse" and arm == "flat":
                secs = MOD.sections(MOD.statements(full.read_text(encoding="utf-8")))
            Path(args[args.index("--out") + 1]).write_bytes(song_bytes(secs, uniform))
            return 0, {"ok": True, "result": {}}
        if args[0] == "adherence":
            plan = Path(args[args.index("--plan") + 1])
            if "--brief" not in args:  # RT-C17-1: plan-shaped section check on swapped notes
                return 0, {"ok": True, "result": {"score_vs_plan": {"sections": {"pass": True}}}}
            brief = json.loads(Path(args[args.index("--brief") + 1]).read_text(encoding="utf-8"))
            key = ((brief.get("key") or {}).get("value")) or "C major"
            if self.key_shift and self.arm(plan) == "flat":
                t, m = key.split()
                key = f"{NAMES[(NAMES.index(t) + 1) % 12] if t in NAMES else 'C#'} {m}"
            return 0, {"ok": True, "result": {"realised_key": {"key": key}, "score_vs_plan": {
                "tempo": {"pass": True}, "metre": {"pass": True}}}}
        if args[0] == "metrics":
            arm = self.arm(Path(args[args.index("--mgl") + 1]))
            vals = {"baseline.harmony.a": 0.5, "baseline.melody.b": 0.2 if arm == "theme" else 0.5,
                    "form.motif_recurrence": 0.3 if arm == "theme" else 0.6,
                    "arrangement.register_collisions": 0.3 if arm == "register" else 0.1,
                    "form.repeated_block_coverage": 0.7, "form.self_similarity_mean": 0.4, "seam.pitch_jump": 0.2}
            return 0, {"ok": True, "result": {"values": vals}}
        raise AssertionError(args)


def corpus_files(present):
    """A tiny MG-286 corpus: two Claude cells (one with a mismatching plan sha256) and one Qwen cell."""
    files, rows = {}, {CLA: [], LOC: []}
    for src, arm, prompt, seed, bad in ((CLA, "claude-direct-mgl", "P001", 2026, False),
                                        (CLA, "claude-tools", "P002", 2026, True), (LOC, "local-llm", "P003", 7, False)):
        files[f"{src}/mgl/{arm}_{prompt}_{seed}.mgl"] = REC_PLAN
        h = "00" * 32 if bad else hashlib.sha256(REC_PLAN.encode()).hexdigest()
        rows[src].append({"arm": arm, "prompt": prompt, "seed": seed, "status": "ok", "requests": 1, "repairs": 0,
                          "stop_reasons": ["end_turn"], "model": "fixture-model", "mgl_sha256": h, "midi_sha256": "11" * 32})
    for src, r in rows.items():
        files[f"{src}/cells.jsonl"] = "".join(json.dumps(x, sort_keys=True) + "\n" for x in r)
    sources = [{"id": "fx-claude", "kind": "mg286_run", "path": CLA if present else "ev/absent", "provider": "claude",
                "date": "2026-12-01"}, {"id": "fx-local", "kind": "mg286_run", "path": LOC, "provider": "local",
                                        "date": "2026-12-02"}]
    files["scripts/experiments/corpus_sources.json"] = json.dumps({"schema": corpus.SOURCES_SCHEMA, "sources": sources})
    return files if present else {"scripts/experiments/corpus_sources.json": files["scripts/experiments/corpus_sources.json"]}


def bounded_dry_run(c, dev_bin):
    text = ANALYSIS.read_text(encoding="utf-8")
    for old in ("N_SEEDS = 5 ", "MAX_UNITS = None "):
        c.expect(text.count(old) == 1, f"bounded dry run: the planted analysis has the line to bound: {old}")
    text = text.replace("N_SEEDS = 5 ", "N_SEEDS = 1 ").replace("MAX_UNITS = None ", "MAX_UNITS = 2 ")
    files = {f"tests/fixtures/r6/main/{d}/main-0{i}.{e}": None for i in (1, 2) for d, e in
             (("songs", "mgl"), ("sidecars", "targets.json"))}
    files.update({corpus.TUNING_SIDECAR: None, "scripts/experiments/e02/analysis.py": text,
                  "scripts/experiments/corpus_sources.json": corpus_files(False)["scripts/experiments/corpus_sources.json"],
                  run_experiment.VALIDATED_METHODS: json.dumps({"schema": "midigenesis.r6.validated_methods.v1", "methods": {
                      m: {"status": "validated", "evidence": "planted for the dry run"} for m in
                      ("wilcoxon_signed_rank_exact", "hodges_lehmann", "percentile_bootstrap_ci", "tost",
                       "mann_whitney_auc", "holm", "sign_test")}}),
                  # E02 is recorded in the repository's frozen.json before the MG-708 margin rule; recorded entries
                  # are never re-judged, so the planted root records it the same way.
                  freeze.FROZEN: json.dumps({"schema": freeze.SCHEMA, "runner_version": freeze.RUNNER_VERSION,
                                             "entries": {"E02": freeze.read_frozen(EP.REPO)["entries"]["E02"]},
                                             "claim_table_rules": {"path": freeze.RULES, "sha256": None}})})
    with EP.EntryRoot("E02", files) as p:
        r, res = p.run(dev_bin=dev_bin)
        ok = res is not None and res.get("outcome") in ("support", "null", "contrary")
        c.expect(ok, f"bounded dry run: a primary outcome on two songs: {res and res.get('outcome')} "
                     f"{res and res.get('reason')} {r.stdout[-400:]} {r.stderr[-800:]}")
        if not ok:
            return
        abl = json.loads((p.out / "ablations.json").read_text(encoding="utf-8"))
        st = {(x["unit"], x["arm"]): x["status"] for x in abl["plans"]}
        c.expect(len(st) == 10 and all(v == "ablated" for v in st.values()),
                 f"bounded dry run: every ablation of both songs written and compiled by the real reproduce: {st}")
        rows = json.loads((p.out / "realisations.json").read_text(encoding="utf-8"))
        c.expect(len(rows) == 10 and all(x["status"] == "scored" and x["realised_key"] for x in rows),
                 f"bounded dry run: 10 realisations segmented and read by the real adherence command: {len(rows)}")
        c.expect(res["primary"]["n_units"] == 2 and isinstance(res["primary"]["p_raw"], float) and
                 res["secondary"]["strata"]["S1"]["status"] == "not_estimable",
                 f"bounded dry run: primary on 2 units; S1 absent sources not_estimable: {res['primary']}")
        man = json.loads((p.out / "manifest.json").read_text(encoding="utf-8"))
        c.expect(man.get("mode") == "dry", f"never of record: mode {man.get('mode')}")
        raw = p.out / "raw.json"
        c.expect(raw.is_file() and man.get("raw_tables") == {"raw.json": hashlib.sha256(raw.read_bytes()).hexdigest()},
                 f"C13: the manifest lists the raw table's sha256: {man.get('raw_tables')}")


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r6_e02")
    entries, _ = freeze.load(EP.REPO)
    reg = json.loads((EP.REPO / freeze.REGISTRY).read_text(encoding="utf-8"))

    # rewrites (FR-002) on every R6-004 song and on a plan without THEME
    for song in sorted((EP.REPO / "tests/fixtures/r6/main/songs").glob("main-*.mgl")):
        st = MOD.statements(song.read_text(encoding="utf-8"))
        fl, th, rg, lp = MOD.flat(st), MOD.no_theme(st), MOD.no_register(st), MOD.looped(st)
        if not (len(MOD.sections(fl)) == 1 and not any(re.search(r"\bSECTIONS\b|\bIN \w+ \{", s) for s in fl) and
                not any(s.startswith("THEME") or " THEME " in s for s in th) and not any("REGISTER" in s for s in rg)
                and len({s["bars"] for s in MOD.sections(lp)}) == 1 and th != st and rg != st):
            c.expect(False, f"rewrites of {song.name}")
            break
    else:
        c.expect(True, "rewrites: flat one SECTION without section references, THEME and REGISTER removed, loop")
    bare = MOD.statements("MGL 1\nSECTION A 8 BARS\nTRACK X { ENGINE e; ROLE PIANO }\n")
    c.expect(MOD.no_theme(bare) == bare and MOD.no_register(bare) == bare, "an absent element leaves the text unchanged")
    starts, labels = MOD.segment([[1, 0], [1, 0], [1, 0], [1, 0], [0, 1], [0, 1], [0, 1], [0, 1], [1, 0], [1, 0], [1, 0], [1, 0]])
    c.expect(starts == [0, 4, 8] and labels == [0, 1, 0], f"segmentation: planted boundaries and recurrence: {starts} {labels}")
    side = json.loads((EP.REPO / "tests/fixtures/r6/main/sidecars/main-01.targets.json").read_text(encoding="utf-8"))
    c.expect(MOD.brief_order(side) == [0, 1, 2, 1, 2, 3] and MOD.form_score([0, 1, 2, 1, 2, 3], [0, 1, 2, 1, 2, 3])[2] == 1.0
             and MOD.form_score([5], [0, 1])[2] == 0.0, "brief order relabelled; score = share of the two targets")
    data = song_bytes([{"type": "VERSE", "bars": 2}, {"type": "CHORUS", "bars": 2}])
    sw = smf.read(MOD.swap_notes(data, {"start": 0, "bars": 2}, {"start": 2, "bars": 2}, 1920))
    chans = [(e[0] // 1920, e[2]) for e in sw["tracks"][0]["events"] if e[1] == "on"]
    c.expect(sorted(chans) == [(0, 0), (0, 2), (1, 0), (1, 2), (2, 0), (2, 1), (3, 0), (3, 1)] and
             sw["tracks"][0]["events"][0][1] == "metre", f"RT-C17-1 swap moves notes only: {sorted(chans)}")

    def run(**kw):
        with tempfile.TemporaryDirectory() as td:
            sim = Sim(Path(td), **kw)
            res = MOD.analyze(sim)
            outs = {f.name: json.loads(f.read_text(encoding="utf-8")) for f in sim.out_dir.glob("*.json")}
            sim.sha_ok = all(x["sha256"] == hashlib.sha256((sim.out_dir / x["file"]).read_bytes()).hexdigest()
                             for x in outs["ablations.json"]["plans"] if x["file"])
            return res, sim, outs

    res, sim, outs = run()  # US1-1
    p = res["primary"]
    c.expect(res["outcome"] == "support" and p["estimate"] > 0 and p["p_raw"] < 0.05 and p["n_units"] == 24 and
             p["method"] == "wilcoxon_signed_rank_exact" and isinstance(p["mde"], float), f"US1-1 flat loses form -> support: {p}")
    c.expect(oracle_runner.load().validate(res, entries["E02"], reg) == [], f"SC-003 runner validation: "
             f"{oracle_runner.load().validate(res, entries['E02'], reg)}")
    c.expect(sim.sha_ok and outs["ablations.json"]["analysis_sha256"] and
             sim.calls[0][:2] == ["metrics", "card"], "SC-002 every ablated file in the manifest with its sha256, "
             "written before the first realisation")
    c.expect(sorted(outs) == ["ablations.json", "offtarget.json", "pairs.json", "raw.json", "realisations.json", "redteam.json"],
             f"FR-009 evidence files: {sorted(outs)}")
    sec = {s["id"]: s for s in res["secondaries"]}
    c.expect(set(sec) == {"E02.theme", "E02.register"} and sec["E02.register"]["p_raw"] == 1.0 and
             not sec["E02.register"]["step_down_rejected"], f"US2 secondaries with ids: {sec}")
    off = res["secondary"]["offtarget"]["S3"]
    fields = {ab: {r["field"] for r in rows} for ab, rows in off.items()}
    c.expect("baseline.melody.b" not in fields["theme"] and "baseline.melody.b" in fields["flat"] and
             "arrangement.register_collisions" not in fields["register"] and "realised_key_met" in fields["flat"] and
             all(r["equivalent"] for r in off["flat"]), f"off-target families per element, all equivalent: {fields}")
    ch = res["secondary"]["checks"]
    c.expect(ch["flat_declared_sections"] == [1] and ch["theme"]["moved_as_expected"] == 24 and
             ch["register"]["moved_as_expected"] == 24 and ch["tempo_metre"]["S3.full"]["tempo_pass"] == 48,
             f"manipulation and by-construction checks: {ch}")
    rt = res["secondary"]["redteam"]
    c.expect(rt["RT-C15-1"]["upheld"] and all(r["separation"] == 0.5 for r in rt["RT-C15-1"]["rows"]),
             f"RT-C15-1 equal looped metrics -> separation 0.5, upheld: {rt['RT-C15-1']}")
    c.expect(rt["RT-C17-1"]["swapped"] > 0 and rt["RT-C17-1"]["rate"] == 1.0 and rt["RT-C17-1"]["upheld"],
             f"RT-C17-1 swapped notes scored by the plan-shaped check: {rt['RT-C17-1']}")
    s1, s2 = res["secondary"]["strata"]["S1"], res["secondary"]["strata"]["S2"]
    c.expect(s1 == {"status": "estimated", "units": 1} and s2["status"] == "estimated" and
             [x["reason"] for x in res["secondary"]["excluded"]] == ["mgl_sha256_mismatch"] and
             not any("claude-tools" in " ".join(cl) for cl in sim.calls), f"US3-2 S1/S2 via the loader, mismatch excluded: {s1} {s2}")
    c.expect("seam.pitch_jump" in res["secondary"]["seam"]["flat"], "seam metrics reported per ablation")

    res, _, _ = run(mode="same")  # US1-2
    c.expect(res["outcome"] == "null" and res["primary"]["estimate"] == 0 and res["primary"]["p_raw"] == 1.0,
             f"US1-2 identical arms -> null: {res['primary']}")
    res, _, _ = run(mode="reverse")  # US1-3
    c.expect(res["outcome"] == "contrary" and "flat above full" in res["reason"], f"US1-3 reversed -> contrary: {res.get('reason')}")
    res, _, _ = run(fallback=True)  # US1-4
    c.expect(res["primary"]["method"] == "sign_test" and res["primary"]["p_raw"] < 0.05, "US1-4 fallback sign test")
    res, _, _ = run(mode="theme")  # US2-1
    sec = {s["id"]: s for s in res["secondaries"]}
    c.expect(sec["E02.theme"]["p_raw"] < sec["E02.register"]["p_raw"] and sec["E02.theme"]["step_down_rejected"] and
             not sec["E02.register"]["step_down_rejected"], f"US2-1 THEME effect, step-down flags THEME only: {sec}")
    res, _, _ = run(key_shift=True)  # US2-2
    key = next(r for r in res["secondary"]["offtarget"]["S3"]["flat"] if r["field"] == "realised_key_met")
    c.expect(not key["equivalent"] and "S3.flat: realised_key_met" in res["secondary"]["offtarget_effects"],
             f"US2-2 key change under flat listed as an off-target effect: {key}")
    res, _, outs = run(refuse={"main-02.register"})  # US2-4
    st = {(x["unit"], x["arm"]): x["status"] for x in outs["ablations.json"]["plans"]}
    c.expect(st[("main-02", "register")] == "uncompilable" and "S3.main-02.register" in res["secondary"]["uncompilable"]
             and outs["pairs.json"]["S3.register"]["units"].count("main-02") == 0, "US2-4 uncompilable ablation listed, dropped")
    res, _, _ = run(files=corpus_files(False))  # US3-1
    c.expect(res["secondary"]["strata"]["S1"]["status"] == "not_estimable" and res["outcome"] == "support",
             "US3-1 absent sources: S1/S2 not_estimable, S3 still runs")
    res, sim, _ = run(crash={"main-03.flat"})
    c.expect(res["primary"]["n_units"] == 23 and any("main-03/flat" in u for u, _ in sim.excluded) and
             res["primary"]["mde"] > 0, f"a crash excludes the realisations, listed; the pair drops (n 23): "
             f"{res['primary']['n_units']} {sim.excluded[:2]}")
    EP.raw_table_checks(c, "E02", lambda: (lambda r: (r[0], r[2].get("raw.json")))(run(crash={"main-03.flat"})),
                        failed=["main-03"])
    keys = [k for k in json.dumps(res) .split('"') if run_experiment.freeze.P_WORD.fullmatch(k)]
    c.expect(keys.count("p_raw") == 3 and set(keys) == {"p_raw"}, f"p-named keys only at p_raw: {keys}")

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
