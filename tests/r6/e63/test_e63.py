"""research.r6_e63 (MG-817, R6-226): the E63 parser-only route on held-out phrasings. The analyze() path runs on a
simulated studio CLI whose P-text realises the key and metre its prompt text states (planted misses per case) over the
real committed held-out and tuning prompts and a synthetic stand-in folder of 30 briefs with brief_targets.v1 sidecars
(never the real holdout); then the real E63 entry runs through the repository's runner on a planted root whose holdout
is a synthetic stand-in unsealed in the MG-776 layout, bounded to two prompts per source and one seed, with the slot's
binaries (a dry run, never of record). Offline only."""
import ast
import importlib.util
import json
import os
import re
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "holdout"))
import entry_plant as EP  # noqa: E402
import standin as SI  # noqa: E402

# MG-936 (B2, the platform plan M2): the pre-migration analysis from the oracle export (tests/evidence/entries/CMakeLists.txt)
ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e63" / "analysis.py"
sys.path.insert(0, str(EP.REPO / "scripts" / "experiments"))
import corpus  # noqa: E402
import freeze  # noqa: E402
import run_experiment  # noqa: E402
import oracle_runner  # noqa: E402  (MG-963: moved runner names from the evidence.r7_oracle_runner export)

NAMES = ["C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"]
FILES = (corpus.HOLDOUT_PROMPTS, corpus.HOLDOUT_SIDECAR, corpus.TUNING_PROMPTS, corpus.TUNING_SIDECAR, corpus.PREREG)
TEMPO_STATED = {"brief-01", "brief-02", "brief-03"}  # tempo 100 stated in the text; the stand-in arm defaults to 120
MARKER = "stand-in brief text"


def load():
    spec = importlib.util.spec_from_file_location("e63_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    mod.RESAMPLES = 400  # faster bootstraps on the simulated runs
    return mod


def brief_files():
    """30 synthetic briefs and sidecars: key stated in the text; a tempo hint not in the text on every brief, except
    briefs 1-3 whose text states tempo 100."""
    files = {}
    for n in range(1, 31):
        bid = f"brief-{n:02d}"
        stated = bid in TEMPO_STATED
        files[f"briefs/{bid}.md"] = f"A {MARKER} {n}: a short piece in D minor{' at 100 BPM' if stated else ''}.\n"
        files[f"sidecars/{bid}.targets.json"] = json.dumps(
            {"schema": "midigenesis.r6.brief_targets.v1", "brief_id": bid,
             "key": {"value": "D minor", "stated_in_text": True},
             "tempo_bpm": {"value": 100 if stated else 90 + n, "stated_in_text": stated}}, sort_keys=True) + "\n"
    return files


class Sim:
    """A simulated studio CLI. `lab arm --arm P-text` parses the text's 'in <tonic>[ <mode>]' and 'N/M' (the tempo is
    always the announced default 120); `miss` names prompt ids realised a semitone off; `crash` = {(id, seed)};
    `refuse` = {(id, seed)}; `grammar` is the manifest grammar reported."""

    def __init__(self, tmp, miss=(), crash=(), refuse=(), grammar="current", e57=None):
        self.root, self.out_dir = tmp, tmp / "out"
        self.out_dir.mkdir()
        self.fallback_active, self.calls, self.excluded, self.checks = False, [], [], []
        self.miss, self.crash, self.refuse, self.grammar = set(miss), set(crash), set(refuse), grammar
        for rel in FILES:
            (tmp / rel).parent.mkdir(parents=True, exist_ok=True)
            (tmp / rel).write_bytes((EP.REPO / rel).read_bytes())
        self.holdout = tmp / "standin-holdout"
        for rel, text in brief_files().items():
            (self.holdout / rel).parent.mkdir(parents=True, exist_ok=True)
            (self.holdout / rel).write_text(text, encoding="utf-8")
        if e57 is not None:
            p = tmp / "docs/lab/engineering/rounds/round6/results/E-57/result.json"
            p.parent.mkdir(parents=True)
            p.write_text(json.dumps(e57), encoding="utf-8")

    def check(self, *a):
        self.checks.append(a)

    def exclude(self, unit, reason):
        self.excluded.append((unit, reason))

    def studio(self, config, program, args, request=None, timeout=300, env=None, cwd=None, label=None):
        assert config == "release" and program == "midigenesis_ws"
        self.calls.append(list(args))
        val = (lambda k: args[args.index(k) + 1])
        if args[:2] == ["lab", "arm"]:
            assert val("--arm") == "P-text" and "--tempo-hint" not in args and "--genre-hint" not in args
            pid, seed, text = val("--prompt-id"), int(val("--seed")), val("--prompt")
            if (pid, seed) in self.crash:
                return 3221225477, None
            if (pid, seed) in self.refuse:
                return 5, {"ok": False, "error": {"code": "studio.validation"}}
            m, mm = corpus.KEY_RE.search(text), corpus.METRE_RE.search(text)
            key = None
            if m:
                pc = (corpus.PITCH_CLASS[m.group(1)] + {"-sharp": 1, "-flat": -1}.get(m.group(2), 0)) % 12
                mode = {"ionian": "major", "aeolian": "minor"}.get(m.group(3), m.group(3) or "major")
                if mode not in ("major", "minor"):  # a church mode realises as its relative major scale
                    pc, mode = (pc - corpus.MODE_STEPS[mode]) % 12, "major"
                pc = (pc + 1) % 12 if pid in self.miss else pc
                key = f"{NAMES[pc]} {mode}"
            Path(val("--out")).write_text(json.dumps({"key": key or "C major", "tempo": 120,
                                                      "metre": mm.group(1) if mm else "4/4"}), encoding="utf-8")
            return 0, {"ok": True, "result": {"arm": "P-text", "manifest": {"grammar": self.grammar},
                                              "defaulted": ["genre", "tempo"] + ([] if m else ["key"])}}
        if args[0] == "adherence":
            s = json.loads(Path(val("--score")).read_text(encoding="utf-8"))
            return 0, {"ok": True, "result": {"realised_key": {"key": s["key"], "evidence": "notes_only"},
                                              "score_vs_plan": {"tempo": {"actual": str(s["tempo"])},
                                                                "metre": {"actual": s["metre"]}}}}
        raise AssertionError(f"unexpected call {args}")


def run(mod, holdout=True, **kw):
    with tempfile.TemporaryDirectory() as td:
        sim = Sim(Path(td), **kw)
        res = mod.analyze(sim, sim.holdout if holdout else None)
        outs = {f.name: f.read_text(encoding="utf-8") for f in sim.out_dir.glob("*.json")}
        return res, sim, outs


def simulated(c, mod):
    # support: every key met; briefs 1-3 miss their stated tempo (announced default), so they score 2/3
    res, sim, outs = run(mod)
    c.expect(res["outcome"] == "support", f"US1-1 support: {res['outcome']} {res.get('reason')} {res.get('primary')}")
    pr = res["primary"]
    want = (10 + 27 + 3 * 2 / 3) / 40 - 1.0  # briefs 1-3: tonic and mode met, tempo missed
    c.expect(pr["n_units"] == 40 and pr["n_tuning"] == 30 and abs(pr["estimate"] - round(want, 6)) < 1e-9
             and pr["rates"]["tuning"] == 1.0 and pr["margin"] == -0.15 and pr["lower_one_sided_95"] > -0.15
             and 0 < pr["p_raw"] < 0.05 and pr["grammar"] == ["current"] and isinstance(pr["mde"], float),
             f"SC-001 hand-computed rates and difference {want}: {pr}")
    c.expect(len(sim.calls) == 70 * 3 * 2, f"one lab arm and one adherence call per prompt and seed: {len(sim.calls)}")
    rows = {r["id"]: r for r in json.loads(outs["prompts.json"])}
    c.expect(all("tempo" not in rows[f"brief-{n:02d}"]["attrs"] for n in range(4, 31))
             and all("tempo" not in rows[p]["attrs"] for p in rows if p.startswith("P")),
             "SC-003 hint-only tempo never scored (sealed hints and the P001..P040 tempo hints)")
    sec = res["secondary"]
    c.expect(sec["misses"]["tempo"] == {"announced_default": 9} and sec["misses"]["key"] == {}
             and sec["per_attribute"]["tempo"] == {"k": 0, "n": 3, "interval": sec["per_attribute"]["tempo"]["interval"]}
             and sec["per_attribute"]["key_tonic"]["k"] == 40,
             f"US2-2 miss classes and per-prompt coverage: {sec['misses']} {sec['per_attribute']}")
    der = json.loads(outs["derangement.json"])
    c.expect(len(der["map"]) == 40 and all(k != v for k, v in der["map"].items())
             and der["order"][:10] == [f"P{i:03d}" for i in range(31, 41)] and der["order"][10] == "brief-01",
             "FR-006 derangement over the ordered held-out ids with no fixed point")
    ids = [x["id"] for x in res["secondaries"]]
    c.expect(ids == ["E63.derangement", "E63.source_committed", "E63.source_sealed"]
             and all(isinstance(x["p_raw"], float) and isinstance(x["step_down_rejected"], bool) for x in res["secondaries"])
             and sec["sources"]["committed"]["n"] == 10 and sec["sources"]["sealed"]["n"] == 30,
             f"FR-006 Holm over three members, sources apart: {res['secondaries']} {sec['sources']}")
    c.expect(sec["e57_check"]["status"] == "not_estimable", f"US2-3 no recorded E57 result: {sec['e57_check']}")
    c.expect(MARKER not in "".join(outs.values()), "FR-008 the analysis' files name sealed briefs by id only")
    probs = oracle_runner.load().validate(res, freeze.load(EP.REPO)[0]["E63"], freeze.read_registry(EP.REPO))
    c.expect(probs == [], f"the result passes the runner's validation (raw p only, registered keys): {probs}")

    # contrary: every held-out prompt realised a semitone off
    held = [f"P{i:03d}" for i in range(31, 41)] + [f"brief-{n:02d}" for n in range(1, 31)]
    res, _, _ = run(mod, miss=held)
    c.expect(res["outcome"] == "contrary" and res["primary"]["interval"][1] < -0.15,
             f"US1-2 contrary: {res['outcome']} {res.get('primary', {}).get('interval')}")
    c.expect(res["secondary"]["misses"]["key"].get("hyphenated_accidental", 0) > 0
             and sum(res["secondary"]["misses"]["key"].values()) == 40 * 3,
             f"US2-2 key miss classes: {res['secondary']['misses']['key']}")

    # null: 8 sealed briefs missed, the interval spans the margin
    res, _, _ = run(mod, miss=[f"brief-{n:02d}" for n in range(4, 12)])
    iv = res["primary"]["interval"]
    c.expect(res["outcome"] == "null" and iv[0] < -0.15 < iv[1], f"US1-3 null: {res['outcome']} {iv}")

    # sealed holdout: no verified unseal record in the root
    res, sim, _ = run(mod, holdout=False)
    c.expect(res["outcome"] == "not_estimable" and "holdout not verified" in res["reason"] and not sim.calls,
             f"US1-4 / SC-002 sealed: {res['outcome']} {res.get('reason')} calls {len(sim.calls)}")

    # Round 1 grammar
    res, _, _ = run(mod, grammar="round1")
    c.expect(res["outcome"] == "not_estimable" and res["reason"].startswith("round1_grammar"),
             f"US1-5 Round 1 grammar: {res['outcome']} {res.get('reason')}")

    # crash and refusal
    res, sim, outs = run(mod, crash=[("P001", 20261204)], refuse=[("P031", 20261203)])
    rows = {r["id"]: r for r in json.loads(outs["prompts.json"])}
    c.expect(sim.excluded == [("tuning:P001:20261204", "crash exit 3221225477")]
             and len([s for s in rows["P001"]["seeds"] if s["status"] == "ok"]) == 2 and rows["P001"]["value"] == 1.0,
             f"edge: a crash is excluded and listed, the prompt keeps its other seeds: {sim.excluded}")
    c.expect(res["secondary"]["refused"] == [{"id": "heldout:P031:20261203", "exit": 5}]
             and abs(rows["P031"]["value"] - 2 / 3) < 1e-12,
             f"edge: a refusal scores 0 on every stated attribute: {res['secondary']['refused']} {rows['P031']['value']}")

    # the E57 equality check against a recorded result
    e57 = {"of_record": True, "secondary": {"x8": [{"statement": "P-text met the stated key at seed 2026", "observed": 30}]}}
    res, sim, _ = run(mod, e57=e57)
    chk = res["secondary"]["e57_check"]
    c.expect(chk["status"] == "equal" and chk["ours"] == 30
             and sum(1 for a in sim.calls if a[:2] == ["lab", "arm"] and "2026" == a[a.index("--seed") + 1]) == 30,
             f"US2-3 E57 seed-2026 check: {chk}")
    res, _, _ = run(mod, e57=dict(e57, of_record=False))
    c.expect(res["secondary"]["e57_check"]["status"] == "not_estimable", "US2-3 a dry E57 result is never used")

    tree = ast.parse(ANALYSIS.read_text(encoding="utf-8"))
    names = {a.name.split(".")[0] for n in ast.walk(tree) if isinstance(n, (ast.Import, ast.ImportFrom))
             for a in n.names} | {n.module.split(".")[0] for n in ast.walk(tree) if isinstance(n, ast.ImportFrom) and n.module}
    c.expect(not names & {"socket", "urllib", "http", "subprocess", "requests", "ssl"},
             f"FR-008 offline: no network or process module imported ({sorted(names)})")


def bounded_dry_run(c, dev_bin):
    text = ANALYSIS.read_text(encoding="utf-8")
    bounds = {"MAX_PROMPTS = None": "MAX_PROMPTS = 2", "SEEDS = (20261203, 20261204, 20261205)": "SEEDS = (20261203,)",
              "RESAMPLES = stats.BOOTSTRAP_RESAMPLES": "RESAMPLES = 200", "E57_CHECK = True": "E57_CHECK = False"}
    for old, new in bounds.items():
        c.expect(text.count(old) == 1, f"bounded dry run: the planted analysis has the line {old!r}")
        text = text.replace(old, new)
    # MG-936: the oracle E57 script beside the oracle E63 (the repository file is now a step list)
    files = {"scripts/experiments/e63/analysis.py": text,
             "scripts/experiments/e57/analysis.py": (ANALYSIS.parents[1] / "e57" / "analysis.py").read_text(encoding="utf-8"),
             run_experiment.VALIDATED_METHODS: None,
             # E63 is recorded in the repository's frozen.json before the MG-708 margin rule; recorded entries are
             # never re-judged, so the planted root records it the same way.
             freeze.FROZEN: json.dumps({"schema": freeze.SCHEMA, "runner_version": freeze.RUNNER_VERSION,
                                        "entries": {"E63": freeze.read_frozen(EP.REPO)["entries"]["E63"]},
                                        "claim_table_rules": {"path": freeze.RULES, "sha256": None}})}
    files.update({rel: None for rel in FILES})
    standin = {rel: t.encode("utf-8") for rel, t in brief_files().items()
               if re.search(r"brief-0[12]\.", rel)}
    with EP.EntryRoot("E63", files) as p:
        SI.plant_unsealed(p.root, standin)
        r, res = p.run(dev_bin=dev_bin)
        ok = res is not None and res.get("outcome") in ("support", "null", "contrary")
        c.expect(ok, f"bounded dry run: an outcome on the stand-in holdout: {res and res.get('outcome')} "
                     f"{res and res.get('reason')} {r.stdout[-400:]} {r.stderr[-600:]}")
        if not ok:
            return
        pr, sec = res["primary"], res["secondary"]
        c.expect(pr["n_units"] == 4 and pr["n_tuning"] == 2 and pr["grammar"] == ["current"]
                 and sec["sources"]["sealed"]["n"] == 2,
                 f"bounded dry run: 2 committed + 2 stand-in briefs vs 2 tuning prompts, current grammar: {pr} {sec['sources']}")
        own = "".join((p.out / n).read_text(encoding="utf-8") for n in ("result.json", "prompts.json", "derangement.json"))
        everything = own + (p.out / "attempts.jsonl").read_text(encoding="utf-8")
        c.expect(MARKER not in own and str(p.tmp) not in everything,
                 "FR-008 briefs by id only in the analysis' files; no absolute path in the evidence")
        man = json.loads((p.out / "manifest.json").read_text(encoding="utf-8"))
        c.expect(man.get("mode") == "dry", f"never of record: mode {man.get('mode')}")


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r6_e63")
    mod = load()
    c.expect(mod.SEEDS == (20261203, 20261204, 20261205) and mod.MARGIN == -0.15 and mod.BOOT_SEED == 20261203
             and mod.CHECK_SEED == 2026 and mod.MAX_PROMPTS is None and mod.E57_CHECK is True,
             "E63 sizes: seeds 20261203..05, margin -0.15, bootstrap seed 20261203, E57 check at seed 2026")
    simulated(c, mod)
    if not (a.dev_bin and EP.exe(a.dev_bin, "midigenesis_ws").is_file()):  # Qt-free core build: no studio CLI
        print("skip: the real-entry dry run needs midigenesis_ws, which this build (Qt-free core) does not have")
        return c.done()
    bounded_dry_run(c, a.dev_bin)
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
