"""research.r6_e57 (MG-812, R6-221): the E57 descriptive re-measurement, LLM plan vs the parser-only route. The
analyze() path runs on a simulated studio CLI over a synthetic 30-prompt recorded corpus in the MG-286 cell schema (two
failed Claude cells, a planted realised-key miss, local cells at Qwen seeds, one sha256-mismatched plan) read through
the R6-220 loader with the real sidecar and tuning prompts; the simulated stand-ins miss the key on prompts whose tonic
has an accidental. The registered entry then runs through the repository's runner on a planted root with the slot's
binaries over one recorded cell and a reduced random baseline (a dry run, never of record). Offline only."""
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

# MG-936 (B2, the platform plan M2): the pre-migration analysis from the oracle export (tests/evidence/entries/CMakeLists.txt)
ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e57" / "analysis.py"
sys.path.insert(0, str(EP.REPO / "scripts" / "experiments"))
import corpus  # noqa: E402

SIDECAR, PROMPTS_FILE = corpus.TUNING_SIDECAR, corpus.TUNING_PROMPTS
GRAMMAR = "docs/mgl/grammar/mgl-1.grammar.json"
ATTRS = {a["id"]: a for a in json.loads((EP.REPO / SIDECAR).read_text(encoding="utf-8"))["prompts"]}
NAMES = ["C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"]
CLA, LOC = "ev/MG-286/fx-claude", "ev/MG-286/fx-local"
PROMPTS = [f"P{i:03d}" for i in range(1, 31)]
ACCIDENTAL = {p for p, a in ATTRS.items() if len(a["key_tonic"]["value"]) > 1}


def sha(b):
    return hashlib.sha256(b).hexdigest()


def key_of(prompt):
    a = ATTRS[prompt]
    mode = ((a["mode"] or {}).get("value") or "major")
    pc = a["key_tonic"]["pc"]
    if mode not in ("major", "minor"):
        pc, mode = (pc - corpus.MODE_STEPS[mode]) % 12, "major"
    return f"{NAMES[pc]} {mode}"


def plan_text(prompt):
    a = ATTRS[prompt]
    return (f"MGL 1\nKEY {key_of(prompt)}\nTEMPO {a['tempo']['value']}\nMETER {(a['metre'] or {}).get('value') or '4/4'}\n"
            "SECTION A 8 BARS\n")


def default_cells():
    c = []
    for p in PROMPTS:
        bad = p in ("P029", "P030")
        c.append((CLA, "claude-direct-mgl", p, 2026, "failed" if bad else "ok", None if bad else plan_text(p), None))
        c.append((CLA, "claude-tools", p, 2026, "ok", plan_text(p) + "# tools\n", None))
    c += [(CLA, "claude-direct-mgl", "P001", 7, "ok", plan_text("P001"), None),
          (LOC, "local-llm", "P001", 2026, "ok", plan_text("P001"), None),
          (LOC, "local-llm", "P002", 99, "ok", plan_text("P002"), None),
          (LOC, "local-llm", "P003", 7, "ok", plan_text("P003"), "00" * 32),
          (LOC, "local-llm-tools", "P002", 99, "failed", None, None)]
    return c


def corpus_files(cells):
    files, rows = {}, {CLA: [], LOC: []}
    for src, arm, prompt, seed, status, text, mgl in cells:
        base = {"arm": arm, "prompt": prompt, "seed": seed, "status": status, "requests": 1, "repairs": 0,
                "stop_reasons": ["end_turn"], "model": "claude-fixture-model" if src == CLA else "local-fixture-model"}
        if text is None:
            rows[src].append(dict(base, mgl_sha256=None, midi_sha256=None))
            continue
        files[f"{src}/mgl/{arm}_{prompt}_{seed}.mgl"] = text
        rows[src].append(dict(base, mgl_sha256=mgl or sha(text.encode()), midi_sha256="11" * 32))
    for src, r in rows.items():
        files[f"{src}/cells.jsonl"] = "".join(json.dumps(x, sort_keys=True) + "\n" for x in r)
    sources = [{"id": "fx-claude", "kind": "mg286_run", "path": CLA, "provider": "claude", "date": "2026-12-01"},
               {"id": "fx-local", "kind": "mg286_run", "path": LOC, "provider": "local", "date": "2026-12-02"}]
    files["scripts/experiments/corpus_sources.json"] = json.dumps({"schema": corpus.SOURCES_SCHEMA,
                                                                   "sources": [s for s in sources if rows[s["path"]]]})
    return files


def load():
    spec = importlib.util.spec_from_file_location("e57_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


class Sim:
    """A simulated studio CLI. Stand-ins parse the key except on prompts whose tonic has an accidental; `wrong_key`
    plan stems realise another key; `hint_key` prompts make P-hint parse another key; `crash` names stand-in units."""

    def __init__(self, tmp, files, wrong_key=(), hint_key=(), crash=()):
        self.root, self.out_dir = tmp, tmp / "out"
        self.out_dir.mkdir()
        self.bin_dirs, self.seeds = {"release": tmp}, [20261203 + i for i in range(10)]
        self.wrong_key, self.hint_key, self.crash = set(wrong_key), set(hint_key), set(crash)
        self.calls, self.excluded = [], []
        files = dict(files, **{p: (EP.REPO / p).read_text(encoding="utf-8") for p in (SIDECAR, PROMPTS_FILE, GRAMMAR)})
        for rel, text in files.items():
            (tmp / rel).parent.mkdir(parents=True, exist_ok=True)
            (tmp / rel).write_bytes(text.encode("utf-8"))

    def check(self, *a):
        pass

    def exclude(self, unit, reason):
        self.excluded.append((unit, reason))

    def studio(self, config, program, args, request=None, timeout=300, env=None, cwd=None, label=None):
        assert config == "release" and program == "midigenesis_ws"
        self.calls.append(list(args))
        val = (lambda k: args[args.index(k) + 1])
        if args[0] == "reproduce":
            return (5 if "METER 7/" in Path(val("--mgl")).read_text(encoding="utf-8") else 0), {"ok": True, "result": {}}
        if args[0] == "snapshot":
            plan = Path(val("--input"))
            text = plan.read_text(encoding="utf-8")
            Path(val("--out")).write_text(json.dumps({"stem": plan.stem, "text": text}), encoding="utf-8")
            return 0, {"ok": True, "result": {}}
        if args[0] == "adherence":
            score = json.loads(Path(val("--score")).read_text(encoding="utf-8"))
            if "text" in score:
                lines = {}
                for ln in score["text"].splitlines():
                    if " " in ln:
                        k, v = ln.split(" ", 1)
                        lines.setdefault(k, v)
                t, m = lines["KEY"].replace("_", " ").split()
                m = m.lower() if m.lower() in ("major", "minor") else "major"
                if score["stem"] in self.wrong_key:
                    t = NAMES[(NAMES.index(t) + 1) % 12]
                score = {"key": f"{t} {m}", "tempo": lines["TEMPO"], "metre": lines["METER"]}
            return 0, {"ok": True, "result": {"realised_key": {"key": score["key"], "evidence": "notes_only"},
                                              "score_vs_plan": {"tempo": {"actual": str(score["tempo"])},
                                                                "metre": {"actual": score["metre"]}}}}
        if args[:2] == ["lab", "arm"]:
            arm, prompt, seed = val("--arm"), val("--prompt-id"), int(val("--seed"))
            if (arm, prompt, seed) in self.crash:
                return 3221225477, None
            a = ATTRS[prompt]
            key = key_of(prompt) if prompt not in ACCIDENTAL or arm.startswith("A") else "C major"
            if arm == "P-hint" and prompt in self.hint_key:
                key = "G major"
            hint = "--tempo-hint" in args
            assert (arm == "P-text") != hint, f"hints: P-text none, the others both: {args}"
            genre = val("--genre-hint") if "--genre-hint" in args else None
            Path(val("--out")).write_text(json.dumps({"key": key, "tempo": val("--tempo-hint") if hint else "120",
                                                      "metre": (a["metre"] or {}).get("value") or "4/4"}), encoding="utf-8")
            return 0, {"ok": True, "result": {"constraint_set": {"key": key, "genre": genre},
                                              "manifest": {"grammar": "current"}}}
        raise AssertionError(args)


def bounded_dry_run(c, dev_bin):
    text = ANALYSIS.read_text(encoding="utf-8")
    c.expect(text.count("RANDOM_PLANS = 30") == 1, "bounded dry run: the planted analysis has the line to bound")
    pop = (EP.REPO / "tests/fixtures/mgl/genres/pop.mgl").read_bytes().replace(b"\r\n", b"\n").decode("utf-8")
    files = {"scripts/experiments/e57/analysis.py": text.replace("RANDOM_PLANS = 30", "RANDOM_PLANS = 2"),
             "scripts/experiments/corpus.py": None, SIDECAR: None, PROMPTS_FILE: None, GRAMMAR: None}
    files.update({k: v.encode("utf-8") for k, v in corpus_files([(CLA, "claude-direct-mgl", "P001", 2026, "ok", pop, None)]).items()})
    with EP.EntryRoot("E57", files) as p:
        r, res = p.run(dev_bin=dev_bin)
        ok = res is not None and res.get("outcome") in ("support", "contrary")
        c.expect(ok, f"bounded dry run: a description with the decisive X8 row: {res and res.get('outcome')} "
                     f"{res and res.get('reason')} {r.stdout[-400:]} {r.stderr[-600:]}")
        if not ok:
            return
        rows = json.loads((p.out / "realisations.json").read_text(encoding="utf-8"))
        st = [x for x in rows if x["kind"] == "stand_in"]
        c.expect(len(st) == 6 and all(x["status"] == "ran" and x["realised"]["key"] for x in st) and
                 res["primary"]["n_units"] == 1 and res["primary"]["grammar"] == {"P-text": ["current"], "P-hint": ["current"]},
                 f"bounded dry run: six stand-ins realised and read by the real commands: {[(x['status'], x['realised']) for x in st]} {res['primary']['n_units']} {res['primary']['grammar']}")
        ctl = json.loads((p.out / "controls.json").read_text(encoding="utf-8"))
        c.expect(all(ctl["random"][s]["kept"] == 2 for s in ("2026", "7")),
                 f"bounded dry run: random plans kept after the reproduce compile check: {ctl['random']}")
        man = json.loads((p.out / "manifest.json").read_text(encoding="utf-8"))
        c.expect(man.get("mode") == "dry", f"never of record: mode {man.get('mode')}")


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r6_e57")
    mod = load()
    c.expect(mod.RANDOM_PLANS == 30 and mod.RANDOM_SEEDS == (2026, 7) and mod.STAND_INS ==
             ("P-text", "P-hint", "A0", "A1", "A2", "A3"), "E57 sizes: 30 random plans per seed 2026 and 7; six stand-ins")
    der = mod.derangement(PROMPTS)
    c.expect(sorted(der.values()) == PROMPTS and all(k != v for k, v in der.items()) and der == mod.derangement(PROMPTS),
             "derangement: a reproducible permutation with no fixed point")

    def run(cells=None, files=None, **kw):
        with tempfile.TemporaryDirectory() as td:
            sim = Sim(Path(td), corpus_files(cells or default_cells()) if files is None else files, **kw)
            res = mod.analyze(sim)
            outs = {f.name: json.loads(f.read_text(encoding="utf-8")) for f in sim.out_dir.glob("*.json")}
            return res, sim, outs

    res, sim, outs = run(wrong_key={"claude-direct-mgl_P001_2026"})  # US1-1
    p = res["primary"]
    direct_met = {q for q in PROMPTS if q not in ("P001", "P029", "P030")}
    hint_met = set(PROMPTS) - ACCIDENTAL
    c.expect(res["outcome"] == "support" and p["n_units"] == 30 and abs(p["estimate"] - 27 / 30) < 1e-6 and
             abs(p["hint_stand_in"]["estimate"] - len(hint_met) / 30) < 1e-6 and len(p["interval"]) == 2 and
             p["b"] == len(direct_met - hint_met) and p["c"] == len(hint_met - direct_met) and "p_raw" not in p and
             p["mde"].startswith("not_applicable"),
             f"US1-1 primary at seed 2026 with Wilson intervals and exact b, c: {p}")
    c.expect(p["per_protocol"]["n"] == 28, "US1-2 failed cells not satisfied ITT, absent per protocol")
    c.expect(sorted(outs) == ["comparisons.json", "controls.json", "realisations.json", "x8.json"], f"files: {sorted(outs)}")
    x8 = outs["x8.json"]
    c.expect(x8[0]["decisive"] and x8[0]["agrees"] and all(not x["decisive"] and x["cause"] for x in x8[1:]) and
             {x["x8"] for x in x8[1:]} == {20, 10, 2}, f"X8 rows beside, one decisive: {x8}")
    cmp_ = outs["comparisons.json"]  # US2-1
    c.expect(len([x for x in cmp_ if x["arm"] == "claude-direct-mgl"]) == 12 and
             {(x["arm"], x["seed"]) for x in cmp_ if x["provider"] == "local"} ==
             {("local-llm", 2026), ("local-llm", 99), ("local-llm", 7), ("local-llm-tools", 99)} and
             all(x["itt"]["n"] == 1 for x in cmp_ if x["provider"] == "local"),
             "US2-1 every LLM arm vs six stand-ins per seed; local rows only at Qwen seeds, never pooled")
    a0 = next(x for x in cmp_ if x["arm"] == "claude-tools" and x["against"] == "A0")
    c.expect(a0["itt"]["arm_met"] == 30 and a0["itt"]["against_met"] == 30 and a0["itt"]["b"] == 0, f"vs A0: {a0['itt']}")
    ctl = outs["controls.json"]  # US2-2/3
    sh = ctl["shuffled"]["arms"]["claude-tools"]
    c.expect(sh["plans"] == 30 and sh["mean_difference"] > 0 and sh["positive"] + sh["zero"] + sh["negative"] == 30,
             f"US2-2 matched minus deranged share per plan: {sh}")
    rnd = ctl["random"]["2026"]
    c.expect(rnd["kept"] == 30 and rnd["attempts"] > 30 and rnd["attributes"]["key"]["judged"] == 900 and
             0 <= rnd["attributes"]["tempo"]["rate"] < 0.2, f"US2-3 random baseline, 7/8 plans dropped: {rnd}")
    miss = res["secondary"]["key_misses"]["P-text|2026"]  # US2-4
    c.expect(miss == {"hyphenated_accidental": len(ACCIDENTAL)}, f"US2-4 stand-in misses classified: {miss}")
    c.expect(res["secondary"]["genre"]["P-hint|2026"]["stated"] == 30 and
             res["secondary"]["genre"]["P-text|2026"]["met"] == 0 and res["secondary"]["genre_llm"].startswith("not_estimable"),
             "genre for stand-ins only")
    bc = res["secondary"]["by_construction"]["claude-tools"]
    c.expect(bc["tempo"] == {"met": 30, "stated": 30} and bc["metre"]["stated"] == 2, f"tempo/metre by construction: {bc}")
    ex = res["secondary"]["excluded"]
    c.expect([x["id"] for x in ex] == ["cell:MG-286:local-llm:P003:7"], f"sha256 mismatch excluded and listed: {ex}")

    res, _, _ = run(hint_key={"P004"})  # US1-3
    c.expect(res["outcome"] == "contrary" and "P004@2026" in res["reason"], f"P-hint key change -> contrary: {res.get('reason')}")
    res, sim, _ = run(crash={("A2", "P010", 2026)})
    c.expect(res["outcome"] == "not_estimable" and any("A2:P010" in u for u, _ in sim.excluded),
             "a crashed stand-in is excluded and leaves the census incomplete")
    res, sim, _ = run(files={"scripts/experiments/corpus_sources.json": corpus_files(default_cells())[
        "scripts/experiments/corpus_sources.json"]})  # US1-4
    c.expect(res["outcome"] == "not_estimable" and not sim.calls, "US1-4 sources absent -> not_estimable, no studio call")

    tree = ast.parse(ANALYSIS.read_text(encoding="utf-8"))
    names = {n.names[0].name for n in ast.walk(tree) if isinstance(n, ast.Import)} | \
            {n.module for n in ast.walk(tree) if isinstance(n, ast.ImportFrom)}
    c.expect(not names & {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"},
             f"no network or process module imported: {sorted(n for n in names if n)}")

    if not (a.dev_bin and EP.exe(a.dev_bin, "midigenesis_ws").is_file()):  # Qt-free core build: no studio CLI
        print("skip: the real-entry dry run needs midigenesis_ws, which this build (Qt-free core) does not have")
        return c.done()
    bounded_dry_run(c, a.dev_bin)
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
