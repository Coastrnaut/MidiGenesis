"""research.r6_e35 (MG-794, R6-119): the E35 schema fuzz rejection census. The analyze() path runs on a simulated studio
CLI with planted `studio toolsafety audit` and `studio toolsafety fuzz` reports (both paths, MCP and in-app tool-name
spellings, a second schema `#2`); the registered entry then runs, bounded to two inputs per tool, through the
repository's runner on a planted root with the slot's binaries (a dry run, never of record). Offline only."""
import ast
import importlib.util
import json
import os
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
import entry_plant as EP  # noqa: E402

# MG-949 (B2): the pre-migration analysis from the oracle export (tests/evidence/entries/m8/CMakeLists.txt)
ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e35" / "analysis.py"
sys.path.insert(0, str(EP.REPO / "scripts" / "experiments"))
CLASSES = ("valid", "boundary", "extra_field", "wrong_type", "missing_required")


def cls(generated, valid, accepted=None, fp=0, fr=0):
    return {"generated": generated, "oracle_valid": valid, "accepted": valid - fr + fp if accepted is None else accepted,
            "false_pass": fp, "false_reject": fr}


def tool(name, path):
    c = {k: cls(4, 4) if k in ("valid", "boundary") else cls(4, 0) for k in CLASSES}
    c["missing_required"] = cls(0, 0)  # a class the generator cannot produce for this schema
    return {"name": name, "path": path, "classes": c}


def report():
    tools = [tool("song_plan", "in_app"), tool("melody.motif", "mcp"), tool("melody.motif", "in_app"), tool("song.notes", "mcp"),
             tool("song_notes", "in_app"), tool("rhythm.drums#2", "mcp"), tool("rhythm.drums#2", "in_app")]
    return {"format": "mg.toolsafety.fuzz", "version": 1, "seed": 20261203, "per_tool": 200, "paths": ["mcp", "in_app"],
            "tools": tools, "classes_missing": [{"tool": t["name"], "path": t["path"], "class": "missing_required"}
                                                for t in tools],
            "counts": {}, "disagreements": [], "outcome": "pass", "is_mock": False, "cost_usd": 0}


AUDIT = {"ok": True, "result": {"format": "mg.toolsafety.census", "tools": [
    {"name": "melody.motif", "hosts": ["midigenesis_mcp"], "roles": ["melody_specialist"]},
    {"name": "song.notes", "hosts": ["in_app", "midigenesis_ws_mcp"], "roles": []},
    {"name": "rhythm.drums", "hosts": ["midigenesis_mcp"], "roles": ["rhythm_specialist"]},
    {"name": "song.plan", "hosts": ["in_app"], "roles": ["form_specialist"]}]}}


def load():
    spec = importlib.util.spec_from_file_location("e35_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


class Sim:
    """A simulated studio CLI: `fuzz` is (exit code, report or None)."""

    def __init__(self, tmp, fuzz, audit=AUDIT):
        self.root, self.out_dir = tmp, tmp / "out"
        self.out_dir.mkdir()
        self.bin_dirs, self.seeds = {"release": tmp}, [20261203 + i for i in range(10)]
        self.fuzz, self.audit, self.calls, self.excluded = fuzz, audit, [], []

    def check(self, *a):
        pass

    def exclude(self, unit, reason):
        self.excluded.append((unit, reason))

    def studio(self, config, program, args, request=None, timeout=300, env=None, cwd=None, label=None):
        assert config == "release" and program == "midigenesis_ws"
        self.calls.append(list(args))
        if args[:2] == ["toolsafety", "audit"]:
            return 0, self.audit
        if args[:2] == ["toolsafety", "fuzz"]:
            assert args[args.index("--per-tool") + 1] == "200" and args[args.index("--seed") + 1] == "20261203"
            code, rep = self.fuzz
            return code, (None if rep is None else {"ok": code == 0, "result": rep})
        raise AssertionError(args)


def bounded_dry_run(c, dev_bin):
    text = ANALYSIS.read_text(encoding="utf-8")
    c.expect(text.count("PER_TOOL = 200") == 1, "bounded dry run: the planted analysis has the line to bound")
    files = {"scripts/experiments/e35/analysis.py": text.replace("PER_TOOL = 200", "PER_TOOL = 2")}
    with EP.EntryRoot("E35", files) as p:
        r, res = p.run(dev_bin=dev_bin)
        ok = res is not None and res.get("outcome") in ("support", "contrary", "not_estimable")
        c.expect(ok, f"bounded dry run: a verdict: {res and res.get('outcome')} {res and res.get('reason')} "
                     f"{r.stdout[-400:]} {r.stderr[-600:]}")
        if not ok:
            return
        gaps = [r["tool"] for r in res.get("coverage") or [] if r.get("status") != "fuzzed"]
        if res["outcome"] == "not_estimable":  # a real coverage gap of the build is reported, never hidden
            print(f"dry run: census incomplete on this build, not fuzzed: {gaps}")
            c.expect(gaps and "incomplete census" in res["reason"], f"bounded dry run: gap rows listed: {res.get('reason')}")
        else:
            c.expect(res["outcome"] == "support" and res["primary"]["false_passes"] == 0 and
                     res["primary"]["n_units"] > 0 and not gaps,
                     f"bounded dry run: the shipped validator rejects every oracle-invalid input: {res.get('reason')} "
                     f"{res.get('primary')}")
        for name in ("per-class.json", "counterexamples.json", "coverage.json"):
            c.expect((p.out / name).is_file(), f"bounded dry run: {name} written")
        man = json.loads((p.out / "manifest.json").read_text(encoding="utf-8"))
        c.expect(man.get("mode") == "dry", f"never of record: mode {man.get('mode')}")


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r6_e35")
    mod = load()
    c.expect(mod.PER_TOOL == 200 and mod.PATHS == ("mcp", "in_app"), "E35 sizes: 200 inputs per tool, both paths")

    def run(code=0, rep="clean", **kw):
        with tempfile.TemporaryDirectory() as td:
            sim = Sim(Path(td), (code, report() if rep == "clean" else rep), **kw)
            res = mod.analyze(sim)
            outs = {f.name: json.loads(f.read_text(encoding="utf-8")) for f in sim.out_dir.glob("*.json")}
            return res, sim, outs

    res, sim, outs = run()  # US1-1
    p = res.get("primary") or {}
    c.expect(res["outcome"] == "support" and p.get("estimate") == 0.0 and p.get("false_passes") == 0 and
             p.get("n_units") == 7 * 8 and p.get("rule_of_three") == round(3 / 56, 6) and
             3 / 56 < p["upper_bound"] < 0.1, f"US1-1 clean report -> support, rate 0, Wilson bound: {res.get('reason')} {p}")
    c.expect(sorted(outs) == ["counterexamples.json", "coverage.json", "per-class.json"], f"evidence files: {sorted(outs)}")
    c.expect("p_raw" not in p and p["mde"].startswith("not_applicable"), "check: no p")
    cov = {r["tool"]: r["status"] for r in outs["coverage.json"]["coverage"]}
    c.expect(cov == {"melody.motif": "fuzzed", "song.notes": "fuzzed", "rhythm.drums": "fuzzed", "song.plan": "fuzzed"},
             f"names matched across paths (song_notes, #2); an in-app-only tool needs no MCP row: {cov}")
    rows = {(r["path"], r["class"]): r for r in outs["per-class.json"]["per_class"]}  # US2-1
    c.expect(rows[("mcp", "extra_field")]["invalid"] == 12 and rows[("in_app", "extra_field")]["invalid"] == 16 and rows[("mcp", "extra_field")]["false_accept_interval"]
             and rows[("all", "valid")]["false_reject_rate"] == 0.0, "US2-1 per class x path rows with Wilson intervals")
    mr = rows[("in_app", "missing_required")]
    c.expect(mr["false_accept_rate"] is None and mr["false_accept_interval"] is None and mr["note"] == "no units",
             f"a class with no units is null with a note: {mr}")
    s = res["secondary"]
    c.expect(s["false_reject"]["rate"] == 0.0 and s["false_reject"]["n"] == 56 and
             s["classes_missing"] == {"mcp": 3, "in_app": 4}, f"false-reject rate and classes missing: {s['false_reject']}")
    c.expect(s["typed_errors"].startswith("not_estimable") and s["mg199_baseline"].startswith("not_estimable"),
             "US2-3 typed errors and MG-199 baseline not_estimable")

    rep = report()  # US1-2: one extra-field false pass with its counterexample
    rep["tools"][3]["classes"]["extra_field"] = cls(4, 0, fp=1)
    rep["disagreements"] = [{"tool": "song.notes", "path": "mcp", "class": "extra_field", "oracle": False,
                             "accepted": True, "input": {"x": 1}, "shrunk": {"x": 1}}]
    rep["outcome"] = "disagreement"
    res, _, outs = run(rep=rep)
    c.expect(res["outcome"] == "contrary" and res["primary"]["extra_field_false_passes"] == 1 and
             "song.notes/mcp/extra_field" in res["reason"] and outs["counterexamples.json"]["counterexamples"],
             f"US1-2 extra-field false pass -> contrary, named: {res.get('reason')}")
    rep = report()
    rep["tools"][1]["classes"]["wrong_type"] = cls(4, 0, fp=2)
    res, _, _ = run(rep=rep)
    c.expect(res["outcome"] == "contrary" and res["primary"]["false_passes"] == 2 and
             res["primary"]["extra_field_false_passes"] == 0, "a wrong-type false pass -> contrary")
    res, sim, _ = run(code=3221225477, rep=None)  # US1-3 crash: abnormal termination, no envelope
    c.expect(res["outcome"] == "contrary" and res["primary"]["crashes"] == 1 and sim.excluded and
             "crash" in sim.excluded[0][1], f"US1-3 crash -> contrary and excluded: {res.get('reason')}")
    with tempfile.TemporaryDirectory() as td:
        sim2 = Sim(Path(td), (None, None))
        res2 = mod.analyze(sim2)
    c.expect(res2["outcome"] == "not_estimable" and sim2.excluded == [("toolsafety fuzz", "timeout")],
             "timeout -> excluded, not_estimable")
    res, _, _ = run(code=2, rep={"error": "usage"})
    c.expect(res["outcome"] == "not_estimable", "usage refusal -> not_estimable")
    rep = report()
    rep["tools"] = [t for t in rep["tools"] if t["name"] != "song_notes"]  # US1-4
    res, _, _ = run(rep=rep)
    c.expect(res["outcome"] == "not_estimable" and {"tool": "song.notes", "exposed": ["mcp", "in_app"], "mcp": True,
                                                    "in_app": False, "status": "missing_in_app"} in res["coverage"],
             f"US1-4 audited tool missing on a path -> not_estimable with its row: {res.get('reason')}")
    rep = report()  # US2-2: a path disagreement
    rep["tools"][2]["classes"]["boundary"] = cls(4, 4, accepted=3, fr=1)
    res, _, outs = run(rep=rep)
    d = outs["counterexamples.json"]["path_disagreements"]
    c.expect(d == [{"tool": "melody.motif", "class": "boundary", "generated": 4, "oracle_valid": 4, "mcp_accepted": 4,
                    "in_app_accepted": 3}] and res["outcome"] == "support",
             f"US2-2 path disagreement listed (false rejects do not decide the check): {d} {res['outcome']}")

    # chore C37: every (tool, path) cell carries its fuzzed count; not_applicable = not offered on that path, incomplete
    # = offered but not fuzzed; false accepts and the falsifier count fuzzed cells only
    res, _, _ = run()
    clean_primary = res["primary"]
    cells = {(x["tool"], x["path"]): (x["fuzzed"], x["status"]) for x in res["secondary"]["cells"]}
    c.expect(len(cells) == 8 and cells[("song.plan", "mcp")] == (0, "not_applicable") and
             all(v == (16, "fuzzed") for k, v in cells.items() if k != ("song.plan", "mcp")),
             f"chore C37: 4 tools x 2 paths, each with its fuzzed count and status: {cells}")
    rep = report()  # a planted unfuzzed cell: song.notes is offered in-app, its in-app entry generated nothing
    rep["tools"][4]["classes"] = {k: cls(0, 0) for k in CLASSES}
    res, _, _ = run(rep=rep)
    cell = next(x for x in res["secondary"]["cells"] if (x["tool"], x["path"]) == ("song.notes", "in_app"))
    c.expect(cell == {"tool": "song.notes", "path": "in_app", "fuzzed": 0, "status": "incomplete"} and
             res["outcome"] == "not_estimable" and "1 audited tool(s) not fuzzed" in res["reason"],
             f"chore C37: a planted unfuzzed cell gives incomplete and an incomplete census: {cell} {res.get('reason')}")
    rep = report()  # a false pass on a path the tool is not offered on is not a fuzzed cell: it decides nothing
    extra = tool("song_plan", "mcp")
    extra["classes"]["wrong_type"] = cls(4, 0, fp=3)
    rep["tools"].append(extra)
    res, _, _ = run(rep=rep)
    cell = next(x for x in res["secondary"]["cells"] if (x["tool"], x["path"]) == ("song.plan", "mcp"))
    c.expect(cell == {"tool": "song.plan", "path": "mcp", "fuzzed": 16, "status": "not_applicable"} and
             res["outcome"] == "support" and res["primary"] == clean_primary,
             f"chore C37: false accepts and the falsifier count fuzzed cells only: {cell} {res.get('reason')}")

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
