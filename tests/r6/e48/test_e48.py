"""research.r6_e48 (MG-804, R6-164 pre-build): the E48 analysis. analyze() runs on a simulated studio CLI over the frozen
R6-211 set (planted checkers: perfect, blind to contradictions, over-flagging; missing commands; a manifest mismatch),
the stage-2 gate, a synthetic stand-in for the stored items, planted mock text and consistency totals; the registered
entry then runs through the repository's runner on a planted root with the slot's binaries, bounded to a few
statements and two songs (a dry run, never of record). Offline only; out/r6-holdout is never read."""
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
ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e48" / "analysis.py"
SET = EP.REPO / "tests" / "r6" / "critique" / "validation_set"
STATEMENTS = {s["id"]: s for s in (json.loads(ln) for ln in
                                    (SET / "statements.jsonl").read_text(encoding="utf-8").splitlines() if ln.strip())}


def load():
    spec = importlib.util.spec_from_file_location("e48_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def perfect(st):
    return st["label"]


class Sim:
    """A simulated studio CLI. judge(statement) -> checker label for R6-211 statements; mock text: a value with a
    shift of 0.25 is contradicted, otherwise supported; stored and critic text: supported; consistency: 2 flips over
    40 unchanged slices per song, repeat identical."""

    def __init__(self, tmp, judge=perfect, commands=True, root=None):
        self.root, self.out_dir, self.seeds = root or EP.REPO, tmp, [20261203]
        self.judge, self.commands = judge, commands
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
            ids = ["critique check", "critique consistency", "critique run"] if self.commands else ["info"]
            return 0, {"ok": True, "result": {"commands": [{"id": i} for i in ids]}}
        if args[:2] == ["critique", "consistency"]:
            return 0, {"ok": True, "result": {"pairs": [{}] * 10, "totals": {"unchanged": 40, "flips": 2},
                                              "repeat_identity": {"identical": True}}}
        if args[:2] == ["critique", "run"]:
            return 0, {"ok": True, "result": {"report": {"findings": [
                {"metric": "harmony.chord_tone_ratio", "value": 0.9, "bar": 3, "bars": 2}]}}}
        assert args[:2] == ["critique", "check"]
        name = Path(args[args.index("--critique") + 1]).stem
        if name in STATEMENTS:
            labels = [self.judge(STATEMENTS[name])]
        elif name.startswith("mock-planted"):
            labels = ["contradicted"] * 5
        elif name.startswith("stored-"):
            labels = ["supported", "unsupported"]
        else:
            labels = ["supported"] * 5 if name.startswith("mock") else ["supported"]
        fid = "F4" if name.startswith("stored-") else None
        return 0, {"ok": True, "result": {"matches": [{"label": lab, "fact_id": fid} for lab in labels]}}


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r6_e48")
    mod = load()
    c.expect(mod.RECALL_BAR == 0.9 and mod.FALSE_FLAG_BAR == 0.02 and len(mod.SONGS) == 24 and len(mod.SEEDS) == 5
             and mod.LIMIT is None, "E48 frozen settings: 0.9 recall, 0.02 false flags, 24 songs x 5 seeds, all statements")
    c.expect(len(STATEMENTS) == 600, "the frozen R6-211 set has 600 statements")

    def run(**kw):
        with tempfile.TemporaryDirectory() as td:
            sim = Sim(Path(td), **kw)
            return mod.analyze(sim), sim

    res, sim = run()  # US1-1 a perfect checker
    p = res["primary"]
    c.expect(res["outcome"] == "support" and p["recall"] == {"k": 200, "n": 200, "rate": 1.0} and
             p["false_flag"] == {"k": 0, "n": 200, "rate": 0.0} and p["not_checkable_class"]["n"] == 200,
             f"US1-1 perfect checker: recall 1, false-flag 0, support: {res['outcome']} {p.get('recall')}")
    c.expect("p_raw" not in p and p["mde"].startswith("not_applicable"), "check weight: no p, census")
    calls = [x for x in sim.calls if x[:2] == ["critique", "check"] and "--facts-song" in x]
    c.expect(sum(1 for x in calls if Path(x[x.index("--critique") + 1]).stem in STATEMENTS) == 600,
             "one check call per statement with --facts-song")
    s2 = res["stage2"]
    c.expect(s2["described"] and s2["stored"].get("run") is False and "unavailable" in s2["stored"]["reason"],
             f"US2 stored arm not run without the recorded corpus: {s2['stored'].get('reason', '')[:80]}")
    c.expect(s2["mock_planted"]["contradicted"] == 24 * 5 and s2["mock_faithful"]["contradicted"] == 0 and
             s2["mock_faithful"]["label"] == "mock", "US2-1 planted mock contradicted, faithful mock none")
    c.expect(s2["critic"]["run"] and s2["critic"]["supported"] == 24, "critic text arm counted")
    cons = res["consistency"]
    c.expect(cons["totals"] == {"unchanged": 960, "flips": 48, "rate": 0.05} and cons["repeat_identical"]["k"] == 24,
             f"US3-1 consistency totals over songs: {cons['totals']}")

    res, _ = run(judge=lambda st: "supported" if st["label"] == "contradicted" else st["label"])  # US1-2
    c.expect(res["outcome"] == "contrary" and res["primary"]["recall"]["k"] == 50 and not res["stage2"]["described"],
             f"US1-2 blind to contradictions: contrary, stage 2 withheld: {res.get('reason')}")
    sup = sorted(i for i, s in STATEMENTS.items() if s["label"] == "supported")[:6]  # 3% of 200
    res, _ = run(judge=lambda st: "contradicted" if st["id"] in sup else st["label"])  # US1-3
    c.expect(res["outcome"] == "contrary" and res["primary"]["false_flag"]["k"] == 6,
             f"US1-3 over-flagging 3%: contrary: {res.get('reason')}")
    res, sim = run(commands=False)
    c.expect(res["outcome"] == "not_estimable" and len(sim.calls) == 1, "missing commands -> not_estimable")
    with tempfile.TemporaryDirectory() as td:  # a manifest mismatch
        root = Path(td) / "root"
        for rel in ("tests/r6/critique/validation_set/manifest.json", "tests/r6/critique/validation_set/statements.jsonl",
                    "tests/r6/critique/validation_set/facts.json", "tests/r6/critique/validation_set/README.md",
                    "scripts/experiments/critique_templates.json"):
            (root / rel).parent.mkdir(parents=True, exist_ok=True)
            (root / rel).write_bytes((EP.REPO / rel).read_bytes())
        (root / "tests/r6/critique/validation_set/README.md").write_bytes(b"edited\n")
        sim = Sim(Path(td), root=root)
        res = mod.analyze(sim)
    c.expect(res["outcome"] == "not_estimable" and "manifest" in res["reason"], f"unverified set: {res.get('reason')}")

    # D3 stored facts conversion and the stand-in stored arm (the recorded corpus is not in this tree)
    aliases = json.loads((EP.REPO / mod.FACT_MAP).read_text(encoding="utf-8"))["aliases"]
    item = json.loads((EP.REPO / mod.STORED_DIR / "manifest.json").read_text(encoding="utf-8"))["items"][0]
    facts, left = mod.stored_facts(item, aliases)
    by = {f["id"]: f for f in facts["facts"]}
    c.expect(by["F3"]["metric"] == "arrangement.register_collisions" and by["F3"]["value"] == 0.478 and
             sorted(left) == ["F1", "F2"], f"D3 stored facts converted, two left out: {sorted(by)} {left}")
    with tempfile.TemporaryDirectory() as td:
        sim = Sim(Path(td))
        stand_in = [(dict(item, id="stand-in-1"), {"text": "Stepwise ratio is 0.13."}),
                    (dict(item, id="stand-in-2", index=1), {"text": "Register collisions 0.478."})]
        arm = mod.stored_arm(sim, stand_in)
    c.expect(arm["statements"] == 4 and arm["rate"] == {"k": 2, "n": 4, "rate": 0.5} and
             arm["splitter_recall"]["n"] == 2 and arm["splitter_recall"]["k"] == 2 and arm["models"],
             f"stored arm on a stand-in: counts, rate with n, splitter recall, model label: {arm['rate']}")
    c.expect(mod.item_text({"b": "second", "a": "first."}) == "first. second.", "D3 item text in key order")

    tree = ast.parse(ANALYSIS.read_text(encoding="utf-8"))
    names = {n.names[0].name for n in ast.walk(tree) if isinstance(n, (ast.Import, ast.ImportFrom)) and n.names} | \
            {n.module for n in ast.walk(tree) if isinstance(n, ast.ImportFrom)}
    c.expect(not names & {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl", "multiprocessing"},
             f"no network or process module imported: {sorted(n for n in names if n)}")

    if not (a.dev_bin and (Path(a.dev_bin) / "midigenesis_ws.exe").is_file()):
        print("skip: the real-entry dry run needs midigenesis_ws, which this build (Qt-free core) does not have")
        return c.done()
    # T011: the bounded dry run of the registered entry (12 statements, two songs).
    text = ANALYSIS.read_text(encoding="utf-8")
    old = "LIMIT = None"
    c.expect(text.count(old) == 1, "bounded dry run: the planted analysis has the line to bound")
    text = text.replace(old, "LIMIT = 12")
    files = {"scripts/experiments/e48/analysis.py": text, "tests/r6/e48/stored-fact-map.json": None,
             "tests/fixtures/r6/main/songs/main-01.mgl": None, "tests/fixtures/r6/main/songs/main-02.mgl": None}
    for rel in ("manifest.json", "statements.jsonl", "facts.json", "README.md"):
        files[f"tests/r6/critique/validation_set/{rel}"] = None
    files["scripts/experiments/critique_templates.json"] = None
    with EP.EntryRoot("E48", files) as pr:
        r, res = pr.run(dev_bin=a.dev_bin)
        c.expect(res is not None and res.get("outcome") in ("support", "contrary", "not_estimable"),
                 f"bounded dry run: a valid result: {res and res.get('outcome')} {r.stdout[-400:]} {r.stderr[-400:]}")
        print(f"dry run (not of record): outcome {res and res.get('outcome')}: "
              f"{res and (res.get('reason') or (res.get('primary') or {}).get('recall'))}")
        calls = [x["args"][:2] for x in pr.attempts() if x.get("kind") == "call"]
        c.expect(calls.count(["critique", "check"]) >= 12 and calls.count(["critique", "consistency"]) == 2,
                 f"bounded dry run: statements checked and two songs measured: {len(calls)} calls")
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
