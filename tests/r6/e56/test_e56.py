"""research.r6_e56 (MG-811, R6-198): the E56 descriptive re-analysis of the MG-286 recorded arms. The analyze() path
runs on a simulated studio CLI over a synthetic 30-prompt recorded corpus in the MG-286 cell schema (X8-shaped Claude
arms, A4 cells sharing the direct plans, local cells with one plan whose sha256 differs from its cell) read through
the R6-220 loader with the real attribute sidecar; the registered entry then runs through the repository's runner on
a planted root with the slot's binaries over a two-cell corpus (a dry run, never of record). Offline only."""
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

ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e56" / "analysis.py"  # MG-944: oracle export
sys.path.insert(0, str(EP.REPO / "scripts" / "experiments"))
import corpus  # noqa: E402

SIDECAR = corpus.TUNING_SIDECAR
ATTRS = {a["id"]: a for a in json.loads((EP.REPO / SIDECAR).read_text(encoding="utf-8"))["prompts"]}
NAMES = ["C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"]
CLA, LOC = "ev/MG-286/fx-claude", "ev/MG-286/fx-local"
PROMPTS = [f"P{i:03d}" for i in range(1, 31)]


def sha(b):
    return hashlib.sha256(b).hexdigest()


def plan_text(prompt):
    """A plan that declares the prompt's stated tempo, key and metre (church modes as their relative major)."""
    a = ATTRS[prompt]
    mode = ((a["mode"] or {}).get("value") or "major")
    pc = a["key_tonic"]["pc"]
    if mode not in ("major", "minor"):
        pc, mode = (pc - corpus.MODE_STEPS[mode]) % 12, "major"
    metre = (a["metre"] or {}).get("value") or "4/4"
    return f"MGL 1\nKEY {NAMES[pc]} {mode}\nTEMPO {a['tempo']['value']}\nMETER {metre}\nSECTION A 8 BARS\n"


def default_cells():
    """(source, arm, prompt, seed, status, plan text or None, mgl override)"""
    c = []
    for p in PROMPTS:
        bad = p in ("P029", "P030")
        c.append((CLA, "claude-direct-mgl", p, 2026, "failed" if bad else "ok", None if bad else plan_text(p), None))
        c.append((CLA, "claude-tools", p, 2026, "ok", plan_text(p) + "# tools\n", None))
    for p in ("P001", "P002", "P030"):
        c.append((CLA, "A4", p, 2026, "ok", None, "direct"))
    c += [(LOC, "local-llm", "P001", 2026, "ok", plan_text("P001"), None),
          (LOC, "local-llm", "P002", 99, "ok", plan_text("P002"), None),
          (LOC, "local-llm", "P003", 7, "ok", plan_text("P003"), "00" * 32),
          (LOC, "local-llm-tools", "P001", 2026, "ok", plan_text("P001"), None),
          (LOC, "local-llm-tools", "P002", 99, "ok", plan_text("P002"), None)]
    return c


def corpus_files(cells):
    files, rows, direct = {}, {CLA: [], LOC: []}, {}
    for src, arm, prompt, seed, status, text, mgl in cells:
        base = {"arm": arm, "prompt": prompt, "seed": seed, "status": status, "requests": 1, "repairs": 0,
                "stop_reasons": ["end_turn"], "model": "claude-fixture-model" if src == CLA else "local-fixture-model"}
        if mgl == "direct":
            rows[src].append(dict(base, mgl_sha256=direct.get((prompt, seed)), midi_sha256=None))
            continue
        if text is None:
            rows[src].append(dict(base, mgl_sha256=None, midi_sha256=None))
            continue
        files[f"{src}/mgl/{arm}_{prompt}_{seed}.mgl"] = text
        h = mgl or sha(text.encode())
        if arm == "claude-direct-mgl":
            direct[(prompt, seed)] = h
        rows[src].append(dict(base, mgl_sha256=h, midi_sha256="11" * 32))
    for src, r in rows.items():
        files[f"{src}/cells.jsonl"] = "".join(json.dumps(x, sort_keys=True) + "\n" for x in r)
    sources = [{"id": "fx-claude", "kind": "mg286_run", "path": CLA, "provider": "claude", "date": "2026-12-01"},
               {"id": "fx-local", "kind": "mg286_run", "path": LOC, "provider": "local", "date": "2026-12-02"}]
    files["scripts/experiments/corpus_sources.json"] = json.dumps({"schema": corpus.SOURCES_SCHEMA,
                                                                   "sources": [s for s in sources if rows[s["path"]]]})
    return files


def load():
    spec = importlib.util.spec_from_file_location("e56_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


class Sim:
    """A simulated studio CLI. `wrong_key` plans realise another key; `refuse` / `crash` name plan stems."""

    def __init__(self, tmp, files, wrong_key=(), refuse=(), crash=()):
        self.root, self.out_dir = tmp, tmp / "out"
        self.out_dir.mkdir()
        self.bin_dirs, self.seeds = {"release": tmp}, [20261203 + i for i in range(10)]
        self.wrong_key, self.refuse, self.crash = set(wrong_key), set(refuse), set(crash)
        self.calls, self.excluded = [], []
        files = dict(files, **{SIDECAR: (EP.REPO / SIDECAR).read_text(encoding="utf-8")})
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
        if args[0] == "snapshot":
            plan = Path(args[args.index("--input") + 1])
            if plan.stem in self.crash:
                return 3221225477, None
            if plan.stem in self.refuse:
                return 5, {"ok": False, "error": {"code": "studio.validation.mgl.compile"}}
            Path(args[args.index("--out") + 1]).write_bytes(plan.read_bytes() + b"|" + args[args.index("--seed") + 1].encode())
            return 0, {"ok": True, "result": {}}
        if args[0] == "adherence":
            plan = Path(args[args.index("--plan") + 1])
            brief = json.loads(Path(args[args.index("--brief") + 1]).read_text(encoding="utf-8"))
            lines = dict(ln.split(" ", 1) for ln in plan.read_text(encoding="utf-8").splitlines() if " " in ln)
            key = lines["KEY"]
            real = key
            if plan.stem in self.wrong_key:
                t, m = key.split()
                real = f"{NAMES[(NAMES.index(t) + 1) % 12]} {m}"
            pvb = {"tempo": {"pass": float(lines["TEMPO"]) == brief["tempo_bpm"]["value"]} if "tempo_bpm" in brief else
                   {"pass": None}, "metre": {"pass": lines["METER"] == brief["metre"]["value"]} if "metre" in brief else
                   {"pass": None}}
            return 0, {"ok": True, "result": {"plan_vs_brief": pvb, "declared_key": key,
                                              "realised_key": {"key": real, "evidence": "notes_only"}}}
        if args[:2] == ["lab", "critique-loop"]:
            assert args[args.index("--mode") + 1] == "a1"
            assert args[args.index("--compile-seed") + 1] == args[args.index("--seed") + 1]
            song = Path(args[args.index("--song") + 1])
            init = 0.5 + int(song.stem.split("_")[1][1:]) / 100
            return 0, {"ok": True, "result": {"refinement": {"initial": init, "final": init + 0.1, "improvement": 0.1,
                                                             "accepted": 2}}}
        raise AssertionError(args)


def bounded_dry_run(c, dev_bin):
    pop = (EP.REPO / "tests/fixtures/mgl/genres/pop.mgl").read_bytes().replace(b"\r\n", b"\n").decode("utf-8")
    cells = [(CLA, "claude-direct-mgl", "P001", 2026, "ok", pop, None), (CLA, "claude-tools", "P001", 2026, "failed", None, None)]
    files = {"scripts/experiments/corpus.py": None, SIDECAR: None}
    files.update({k: v.encode("utf-8") for k, v in corpus_files(cells).items()})
    with EP.EntryRoot("E56", files) as p:
        r, res = p.run(dev_bin=dev_bin)
        ok = res is not None and res.get("outcome") in ("support", "contrary")
        c.expect(ok, f"bounded dry run: a description with its X8 verdict: {res and res.get('outcome')} "
                     f"{res and res.get('reason')} {r.stdout[-400:]} {r.stderr[-600:]}")
        if not ok:
            return
        rows = json.loads((p.out / "cells.json").read_text(encoding="utf-8"))
        acc = [x for x in rows if x["status"] == "accepted"]
        c.expect(len(rows) == 2 and len(acc) == 1 and acc[0]["realised_key"] and
                 set(acc[0]["verdicts"]) == {"tempo", "key", "metre"},
                 f"bounded dry run: the accepted plan realised and scored by the real adherence command: {rows}")
        c.expect(res["outcome"] == "contrary" and "claude-tools accepted cells" in res["reason"],
                 f"bounded dry run: a two-cell corpus differs from X8 and says so: {res.get('reason')}")
        man = json.loads((p.out / "manifest.json").read_text(encoding="utf-8"))
        c.expect(man.get("mode") == "dry", f"never of record: mode {man.get('mode')}")


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r6_e56")
    mod = load()

    # shared helpers in corpus.py (also used by E57)
    fs, gm, dm = ({"key_tonic": {"pc": 6}, "mode": {"value": "minor"}}, {"key_tonic": {"pc": 7}, "mode": {"value": "mixolydian"}},
                  {"key_tonic": {"pc": 2}, "mode": None})
    c.expect(corpus.key_met("F# minor", fs) is True and corpus.key_met("F# major", fs) is False and
             corpus.key_met("Gb minor", fs) is True and corpus.key_met("C major", gm) is True and
             corpus.key_met("G major", gm) is False and corpus.key_met("D major", dm) is True and
             corpus.key_met("D minor", dm) is True and corpus.key_met("E minor", dm) is False and
             corpus.key_met("nonsense", dm) is None and corpus.key_met("D major", {"key_tonic": None}) is None,
             "key_met: tonic, mode family, church mode by pitch-class set, bare tonic, unparsable")
    bt = corpus.brief_targets(ATTRS["P001"])
    c.expect(bt["key"]["value"] == "D minor" and bt["tempo_bpm"] == {"value": 66, "stated_in_text": False} and
             "metre" not in bt, f"brief_targets from the sidecar: {bt}")
    bare = next(p for p, x in ATTRS.items() if not x["mode"])
    c.expect("key" not in corpus.brief_targets(ATTRS[bare]), "a bare tonic stays out of the brief (would read as major)")

    def run(cells=None, files=None, **kw):
        with tempfile.TemporaryDirectory() as td:
            sim = Sim(Path(td), corpus_files(cells or default_cells()) if files is None else files, **kw)
            res = mod.analyze(sim)
            outs = {f.name: json.loads(f.read_text(encoding="utf-8")) for f in sim.out_dir.glob("*.json")}
            return res, sim, outs

    res, sim, outs = run()  # US1-1
    arms = outs["arms.json"]["arms"]
    c.expect(res["outcome"] == "support" and all(x["agrees"] for x in outs["x8.json"]),
             f"US1-1 X8-shaped corpus -> support: {res.get('outcome')} {res.get('reason')}")
    c.expect(abs(arms["claude-direct-mgl"]["itt"] - 28 / 30) < 1e-6 and arms["claude-direct-mgl"]["per_protocol"] == 1.0
             and arms["claude-tools"]["itt"] == 1.0, f"US1-2 failed cells score 0 ITT, absent per protocol: {arms}")
    p = res["primary"]
    c.expect(p["n_units"] == 30 and abs(p["estimate"] - 2 / 30) < 1e-6 and p["hodges_lehmann"] == 0.0 and
             len(p["interval"]) == 2 and "p_raw" not in p and p["mde"].startswith("not_applicable"),
             f"US1-1 paired ITT difference over 30 prompts with HL and interval, no p: {p}")
    c.expect(p["per_protocol"]["pairing"]["prompts"] == 28, "per protocol: prompts without an accepted plan leave the pair")
    ex = res["secondary"]["excluded"]
    c.expect([x["id"] for x in ex] == ["cell:MG-286:local-llm:P003:7"] and
             not any("local-llm_P003_7" in " ".join(cl) for cl in sim.calls), f"US1-3 sha256 mismatch excluded, never realised: {ex}")
    c.expect(sorted(outs) == ["arms.json", "cells.json", "x8.json"], f"evidence files: {sorted(outs)}")
    a4 = outs["arms.json"]["a4"]  # US2-1/2
    c.expect(len(a4["rows"]) == 2 and [n["id"] for n in a4["not_refinable"]] == ["cell:MG-286:A4:P030:2026"] and
             abs(a4["final_minus_initial"]["mean_difference"] - 0.1) < 1e-6 and "by construction" in a4["note"],
             f"US2-1/2 A4 refined from the shared plan; P030 (direct failed) not refinable: {a4}")
    loc = outs["arms.json"]["pairings"]["local-llm-tools - local-llm"]  # US2-3
    c.expect(loc["provider"] == "local" and loc["itt"]["prompts"] == 2 and res["secondary"]["local"] == loc,
             f"US2-3 local pairing in its own table: {loc}")
    cen = outs["arms.json"]["census"]  # US2-4
    c.expect(cen["claude-direct-mgl"] == {"matching": 28, "differing": 0, "no_plan": 2} and
             cen["local-llm"]["differing"] == 1, f"US2-4 census per arm: {cen}")
    c.expect(arms["claude-tools"]["attributes"]["metre"]["stated"] == 2 and
             arms["claude-tools"]["attributes"]["key"] == {"met": 30, "stated": 30}, "per-attribute counts per arm")

    res, _, outs = run(wrong_key={"claude-tools_P001_2026"})
    arms = outs["arms.json"]["arms"]
    c.expect(res["outcome"] == "support" and abs(arms["claude-tools"]["itt"] - 29 / 30) < 1e-6 and
             next(x for x in outs["cells.json"] if x["id"] == "cell:MG-286:claude-tools:P001:2026")["verdicts"]["key"] is False,
             "the notes-only realised key decides the key, never the declared one")
    cells = [x if (x[1], x[2]) != ("claude-tools", "P005") else x[:4] + ("failed", None, None) for x in default_cells()]
    res, _, _ = run(cells)  # US1-4
    c.expect(res["outcome"] == "contrary" and "claude-tools accepted cells at seed 2026: X8 30, observed 29" in res["reason"],
             f"US1-4 a count differing from X8 -> contrary, named: {res.get('reason')}")
    res, _, outs = run(refuse={"local-llm-tools_P002_99"})
    row = next(x for x in outs["cells.json"] if x["id"] == "cell:MG-286:local-llm-tools:P002:99")
    c.expect(row["status"] == "refused" and row["itt"] == 0.0 and row["pp"] == 0.0 and res["outcome"] == "support",
             f"a refused realisation scores 0 (ITT and per protocol), listed: {row}")
    res, sim, _ = run(crash={"claude-tools_P010_2026"})
    c.expect(res["outcome"] == "not_estimable" and any("P010" in u for u, _ in sim.excluded),
             "a crash excludes the cell and leaves the census incomplete")
    res, sim, _ = run(files={"scripts/experiments/corpus_sources.json": corpus_files(default_cells())[
        "scripts/experiments/corpus_sources.json"]})  # US1-5
    c.expect(res["outcome"] == "not_estimable" and len(res["coverage"]) == 2 and not sim.calls,
             "US1-5 recorded sources absent -> not_estimable, no studio call")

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
