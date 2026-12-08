"""research.r6_e65 (MG-819, R6-229; bounded dry run MG-696 T015): the E65 preset check. The analyze() path runs on a simulated studio CLI over two
presets and two briefs (plus planted violations); the registered entry then runs through the repository's runner on a
planted root with the slot's binaries (a dry run, never of record). Offline only."""
import ast
import importlib.util
import json
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
import entry_plant as EP  # noqa: E402

# MG-949 (B2): the pre-migration analysis from the oracle export (tests/evidence/entries/m8/CMakeLists.txt)
ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e65" / "analysis.py"
SIDECARS = "tests/fixtures/r6/main/sidecars"


def load():
    spec = importlib.util.spec_from_file_location("e65_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


class Sim:
    """A simulated studio CLI: catalog, `song create` with a genre block and `adherence`, with planted faults."""

    def __init__(self, tmp, create=True, silent=None, announced=None, no_block=False, crash=None, fail=None):
        self.root, self.out_dir = tmp, tmp / "out"
        self.out_dir.mkdir()
        self.bin_dirs = {"release": tmp}
        self.create, self.silent, self.announced = create, silent, announced
        self.no_block, self.crash, self.fail = no_block, crash, fail
        self.calls, self.excluded = [], []
        (tmp / SIDECARS).mkdir(parents=True)
        for b in ("main-01", "main-02"):
            shutil.copyfile(EP.REPO / SIDECARS / f"{b}.targets.json", tmp / SIDECARS / f"{b}.targets.json")

    def check(self, *a):
        pass

    def exclude(self, unit, reason):
        self.excluded.append((unit, reason))

    def studio(self, config, program, args, request=None, timeout=300):
        assert program == "midigenesis_ws" and config == "release"
        self.calls.append(list(args))
        if args == ["--help"]:
            return 0, {"ok": True, "result": {"commands": [{"id": "song create"}] if self.create else [{"id": "info"}]}}
        brief_file = Path(args[args.index("--brief") + 1])
        brief = json.loads(brief_file.read_text(encoding="utf-8"))
        want = (brief.get("hints") or {}).get("genre") or "pop"
        unit = f"{want}|{brief['brief_id']}"
        if args[0] == "adherence":
            return 0, {"ok": True, "result": {"outcome": "fail" if unit == self.fail else "pass"}}
        if unit == self.crash:
            return 3221225477, None
        if self.no_block:
            return 0, {"ok": True, "result": {"step": "generate"}}
        used = "pop" if unit in (self.silent, self.announced) else want
        return 0, {"ok": True, "result": {"genre": {"requested": want, "used": used, "default": "pop",
                                                    "available": ["pop", "lofi", "progressive_trance"],
                                                    "fallback_announced": unit == self.announced}}}


def has_song_create(dev_bin) -> bool:
    exe = Path(dev_bin) / "midigenesis_ws.exe"
    if not exe.is_file():
        return False
    r = subprocess.run([str(exe), "studio", "--help", "--json"], capture_output=True, text=True, timeout=120)
    try:
        return any(cmd.get("id") == "song create" for cmd in json.loads(r.stdout)["result"]["commands"])
    except (ValueError, KeyError, TypeError):
        return False


# T015 (MG-696): the bounded dry run of the registered entry on a planted root with this build's `studio song create`:
# two briefs (main-01, main-02) and two presets (the default and the first non-default one), bounded by editing two
# lines of the planted copy of the analysis (the frozen analysis and its run of record keep all 24 briefs and every
# preset). Never of record.
BOUNDS = [('BRIEFS = [f"main-{n:02d}" for n in range(1, 25)]', 'BRIEFS = ["main-01", "main-02"]'),
          ('presets = [p for p in probe["available"] if p != default]',
           'presets = [p for p in probe["available"] if p != default][:1]')]


def bounded_dry_run(c, dev_bin):
    text = ANALYSIS.read_text(encoding="utf-8")
    for old, new in BOUNDS:
        c.expect(text.count(old) == 1, f"bounded dry run: the planted analysis has the line to bound: {old}")
        text = text.replace(old, new)
    files = {"scripts/experiments/e65/analysis.py": text}
    for b in ("main-01", "main-02"):
        files[f"{SIDECARS}/{b}.targets.json"] = None
        files[f"tests/fixtures/r6/main/songs/{b}.mgl"] = None
    with EP.EntryRoot("E65", files) as p:
        r, res = p.run(dev_bin=dev_bin)
        c.expect(res is not None and res.get("outcome") == "support",
                 f"bounded dry run: support (0 silent fallbacks): {res and res.get('outcome')} {res and res.get('reason')} "
                 f"{r.stdout[-400:]} {r.stderr[-400:]}")
        pp = p.out / "per-preset.json"
        per = json.loads(pp.read_text(encoding="utf-8")) if pp.is_file() else {}
        rows = per.get("presets", [])
        c.expect(len(rows) == 2 and rows[0].get("default") and all(t.get("observed") == 2 for t in rows),
                 f"bounded dry run: two presets x two briefs observed: {rows}")
        c.expect(res is not None and res.get("primary", {}).get("estimate") == 0 and res["primary"].get("n_cells") == 2,
                 "bounded dry run: 0 silent fallbacks over the 2 non-default cells")
        calls = [x["args"][:2] for x in p.attempts() if x.get("kind") == "call"]
        c.expect(calls.count(["song", "create"]) == 5 and calls.count(["adherence", "--plan"]) == 5,
                 f"bounded dry run: probe + 4 realisations, each scored with adherence: {calls}")


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r6_e65")
    mod = load()
    c.expect(len(mod.BRIEFS) == 24 and mod.PRESETS_EXPECTED == 23 and mod.SEED == 20261203, "E65 sizes and seed")
    mod.BRIEFS = ["main-01", "main-02"]  # the plan's test size: two presets x two briefs

    def run(**kw):
        with tempfile.TemporaryDirectory() as td:
            sim = Sim(Path(td), **kw)
            res = mod.analyze(sim)
            pp = sim.out_dir / "per-preset.json"
            return res, sim, (json.loads(pp.read_text(encoding="utf-8")) if pp.is_file() else None)

    res, sim, pp = run()
    pr = res.get("primary", {})
    c.expect(res["outcome"] == "support" and pr.get("estimate") == 0 and pr.get("n_cells") == 4,
             f"US1-1 support, 0 silent, 2 x 2 cells: {res.get('outcome')} {res.get('reason')}")
    c.expect(pp and pp["presets_found"] == 2 and [t["preset"] for t in pp["presets"]] == ["pop", "lofi",
                                                                                         "progressive_trance"],
             "per-preset.json: default first, then the non-default presets")
    c.expect(res["secondary"].get("deviation", "").startswith("2 non-default"), "a preset count other than 23 is a deviation")
    c.expect(pr.get("mde", "").startswith("not_applicable") and "interval" not in pr and "p_raw" not in pr,
             "check: no interval, no p")
    with tempfile.TemporaryDirectory() as td:
        sim = Sim(Path(td))
        mod.analyze(sim)
        f = sim.out_dir / "briefs" / "main-02-lofi.json"
        orig = json.loads((EP.REPO / SIDECARS / "main-02.targets.json").read_text(encoding="utf-8"))
        got = json.loads(f.read_text(encoding="utf-8"))
        c.expect(got["hints"]["genre"] == "lofi" and {k: v for k, v in got.items() if k != "hints"} ==
                 {k: v for k, v in orig.items() if k != "hints"}, "re-targeting replaces the genre only")
        create = [x for x in sim.calls if x[:2] == ["song", "create"]]
        c.expect(all(x[x.index("--seed") + 1] == "20261203" and x[x.index("--until") + 1] == "generate" for x in create),
                 "one seed of the 20261203 family, realised to generate")

    res, _, _ = run(silent="lofi|main-02")  # US1-2
    c.expect(res["outcome"] == "contrary" and res["primary"]["silent_cells"] == [
        {"preset": "lofi", "brief": "main-02", "used": "pop"}], f"US1-2 silent fallback named: {res.get('reason')}")
    res, _, pp = run(announced="lofi|main-01")  # US1-3
    lofi = [t for t in pp["presets"] if t["preset"] == "lofi"][0]
    c.expect(res["outcome"] == "support" and lofi["announced"] == 1 and lofi["silent"] == 0,
             "US1-3 announced fallback counted, not silent")
    res, _, _ = run(fail="progressive_trance|main-01")
    c.expect(res["secondary"]["below_default"] == ["progressive_trance"], "a preset below the default's rate is named")
    res, _, _ = run(no_block=True)  # US1-4
    c.expect(res["outcome"] == "not_estimable" and res["coverage"], "US1-4 no genre block -> not_estimable")
    res, sim, _ = run(crash="lofi|main-01")
    bad = [x for x in res.get("coverage", []) if x["status"] != "observed"]
    c.expect(res["outcome"] == "not_estimable" and sim.excluded and len(bad) == 1, f"crash excluded and listed: {bad}")
    res, sim, _ = run(create=False)
    c.expect(res["outcome"] == "not_estimable" and len(sim.calls) == 1, "no song create -> not_estimable after the catalog")

    tree = ast.parse(ANALYSIS.read_text(encoding="utf-8"))
    names = {n.names[0].name for n in ast.walk(tree) if isinstance(n, (ast.Import, ast.ImportFrom)) and n.names} | \
            {n.module for n in ast.walk(tree) if isinstance(n, ast.ImportFrom)}
    c.expect(not names & {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"},
             f"no network or process module imported: {sorted(n for n in names if n)}")

    if a.dev_bin and has_song_create(a.dev_bin):
        bounded_dry_run(c, a.dev_bin)
        return c.done()
    if not (a.dev_bin and (Path(a.dev_bin) / "midigenesis_ws.exe").is_file()):  # Qt-free core build: no studio CLI
        print("skip: the real-entry dry run needs midigenesis_ws, which this build (Qt-free core) does not have")
        return c.done()
    with EP.EntryRoot("E65") as p:  # the registered entry on this build (dry run, never of record)
        r, res = p.run(dev_bin=a.dev_bin)
        c.expect(res and res["outcome"] == "not_estimable" and "song create" in res.get("reason", ""),
                 f"dry run without song create -> not_estimable: {r.stdout[-400:]} {r.stderr[-400:]}")
        calls = [x for x in p.attempts() if x.get("kind") == "call"]
        c.expect(len(calls) == 1 and calls[0]["args"] == ["--help"], f"the catalog is the only studio call: {calls}")
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
