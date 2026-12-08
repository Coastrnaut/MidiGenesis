"""research.r6_e46 (MG-802, R6-157): the E46 performance scaling census. The analyze() path runs on a simulated studio
CLI returning mg.bench.v1 reports with planted medians (median = c * notes^k gives slope k); the registered entry then
runs through the repository's runner on a planted root with the slot's binaries, bounded to the smoke grid and 2
iterations (a dry run, never of record; the registered run is started outside ctest). Offline only."""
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
ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e46" / "analysis.py"
sys.path.insert(0, str(EP.REPO / "scripts" / "experiments"))


def load():
    spec = importlib.util.spec_from_file_location("e46_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


EXPONENT = {"mgl_compile": 1.0, "analyze_all": 0.8, "critic": 0.5, "export_smf": 1.0, "export_musicxml": 0.9,
            "pipeline": 0.95}


def report(mod, census, exp=None, drop=None, fail=None, zero=None, skip_cell=None, outcome="ok"):
    """A planted mg.bench.v1 report: stage median = c * notes^k (census 2 is 10% slower)."""
    exp = dict(EXPONENT, **(exp or {}))
    cells = []
    for b in mod.BARS:
        for t in mod.TRACKS:
            if (b, t) == skip_cell:
                continue
            notes = 8 * b * t
            stages = {}
            for s in mod.STAGES:
                if (b, t, s) == drop:
                    continue
                med = 0.0 if (b, t, s) == zero else 0.01 * notes ** exp[s] * (1.1 if census == 2 else 1.0)
                stages[s] = {"median_ms": med, "p95_ms": med * 1.2, "samples": 30, "ok": (b, t, s) != fail}
            cells.append({"bars": b, "tracks": t, "notes": notes, "stages": stages})
    return {"schema": "mg.bench.v1", "grid": "full", "warmup": 2, "iterations": 30, "seed": 20261203,
            "build": {"compiler": "MSVC 19.51", "preset": "windows-msvc-ninja", "source_commit": "abc"},
            "host": {"cpu": "planted cpu", "logical_processors": 32, "ram_bytes": 1, "os": "Windows"},
            "load": {"recorded": False, "note": "no load figure"}, "comparable": True, "cells": cells,
            "engines": [{"id": "e1", "median_ms": 0.05, "ok": True}], "peak_working_set_bytes": 1000 + census,
            "invocation": 1, "invocations": 1, "outcome": outcome, "failed_stages": [], "warnings": []}


class Sim:
    def __init__(self, tmp, mod, plants=None, crash=None, catalog=("bench run",)):
        self.out_dir = tmp / "out"
        self.out_dir.mkdir()
        self.bin_dirs, self.mod = {"release": tmp}, mod
        self.plants, self.crash, self.catalog = plants or {}, crash, catalog
        self.calls, self.excluded, self.n = [], [], 0

    def check(self, *a):
        pass

    def exclude(self, unit, reason):
        self.excluded.append((unit, reason))

    def studio(self, config, program, args, request=None, timeout=300, env=None, cwd=None, label=None):
        assert config == "release" and program == "midigenesis_ws"
        self.calls.append((list(args), timeout))
        if args == ["--help"]:
            return 0, {"ok": True, "result": {"commands": [{"id": c} for c in self.catalog]}}
        assert args[:3] == ["bench", "run", "--params"], args
        p = json.loads(args[3])
        assert p == {"grid": "full", "warmup": 2, "iterations": 30} and timeout == 86400, (p, timeout)
        self.n += 1
        if self.crash == self.n:
            return None, None
        return 0, {"ok": True, "result": report(self.mod, self.n, **self.plants.get(self.n, {}))}


BOUNDS = [('GRID = "full"', 'GRID = "smoke"'), ("ITERATIONS = 30", "ITERATIONS = 2"),
          ("BARS = (8, 16, 32, 64, 128, 256, 512)", "BARS = (8, 16)"), ("TRACKS = (1, 2, 4, 8, 16)", "TRACKS = (1, 2)")]


def bounded_dry_run(c, dev_bin):
    text = ANALYSIS.read_text(encoding="utf-8")
    for old, new in BOUNDS:
        c.expect(text.count(old) == 1, f"bounded dry run: the planted analysis has the line to bound: {old}")
        text = text.replace(old, new)
    with EP.EntryRoot("E46", {"scripts/experiments/e46/analysis.py": text}) as p:
        r, res = p.run(dev_bin=dev_bin)
        ok = res is not None and res.get("outcome") == "support"
        c.expect(ok, f"bounded dry run: support on the smoke grid: {res and res.get('outcome')} {res and res.get('reason')}"
                     f" {r.stdout[-400:]} {r.stderr[-600:]}")
        if not ok:
            return
        c.expect(res["primary"]["n_units"] == 4 and isinstance(res["primary"]["estimate"], float),
                 f"bounded dry run: 4 cells, a pipeline slope: {res['primary']}")
        lab = res["secondary"]["labels"]
        c.expect(lab["load"].endswith("without load control") and lab["host"].get("logical_processors"),
                 "bounded dry run: labelled without load control with the logical processor count")
        for name in ("cells.tsv", "bench-census-1.json", "bench-census-2.json"):
            c.expect((p.out / name).is_file(), f"bounded dry run: {name} written")
        dev = (p.out / "deviations.md").read_text(encoding="utf-8") if (p.out / "deviations.md").is_file() else ""
        c.expect("process invocation per cell" in dev, "bounded dry run: deviations.md lists the bench mismatch")
        man = json.loads((p.out / "manifest.json").read_text(encoding="utf-8"))
        c.expect(man.get("mode") == "dry", f"never of record: mode {man.get('mode')}")


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r6_e46")
    mod = load()
    c.expect(len(mod.BARS) * len(mod.TRACKS) == 35 and mod.ITERATIONS == 30 and mod.WARMUP == 2 and mod.CENSUSES == 2,
             "E46 grid 7 x 5, 30 iterations, 2 warm-ups, two censuses")

    def run(**kw):
        with tempfile.TemporaryDirectory() as td:
            sim = Sim(Path(td), mod, **kw)
            res = mod.analyze(sim)
            files = sorted(f.name for f in sim.out_dir.iterdir())
            tsv = (sim.out_dir / "cells.tsv").read_text(encoding="utf-8") if "cells.tsv" in files else ""
            return res, sim, files, tsv

    res, sim, files, tsv = run()  # US1-1
    pr = res["primary"]
    c.expect(res["outcome"] == "support" and abs(pr["estimate"] - 0.95) < 1e-6 and pr["n_units"] == 35 and
             abs(pr["range"][0] - 0.95) < 1e-6 and abs(pr["range"][1] - 0.95) < 1e-6,
             f"US1-1 support, pipeline slope 0.95 with its range over both censuses: {res.get('outcome')} {pr}")
    sl = res["secondary"]["stage_slopes"]
    c.expect(all(abs(sl[s]["slopes"][0] - k) < 1e-6 for s, k in EXPONENT.items()), "US1-1 every stage has its slope")
    c.expect(files == ["bench-census-1.json", "bench-census-2.json", "cells.tsv"] and
             len(tsv.splitlines()) == 2 + 2 * 35 * 6 and "without load control" in tsv.splitlines()[0],
             f"cells.tsv (labelled, 420 rows) and both raw reports written: {files}")
    lab = res["secondary"]["labels"]  # US1-4
    c.expect(lab["load"] == mod.LOAD and lab["host"]["logical_processors"] == 32 and lab["build"]["compiler"] and
             res["secondary"]["logical_processors"] == 32, "US1-4 labels: no load control, host, build")
    c.expect("p_raw" not in pr and "interval" not in pr and pr["mde"].startswith("not_applicable"), "no p, no interval")
    sh = res["secondary"]["stage_share"]  # US2-1
    c.expect(len(sh) == 2 and all(abs(sum(x.values()) - 1) < 1e-4 and "pipeline" not in x for x in sh),
             "US2-1 shares of the five component stages sum to 1 per census")
    rr = res["secondary"]["repeat_ratio"]
    c.expect(all(abs(rr[s]["median"] - 1.1) < 1e-6 and rr[s]["cells"] == 35 for s in mod.STAGES),
             f"US2-1 repeat ratio census 2 / census 1 per stage: {rr['pipeline']}")
    c.expect(res["secondary"]["slope_above_1"] == [], "no stage above slope 1")
    c.expect(all(res["secondary"][k]["status"] == "not_estimable" and res["secondary"][k]["reason"]
                 for k in mod.NOT_MEASURABLE), "US2-3 unmeasurable secondaries not_estimable with reasons")
    c.expect(res["secondary"]["peak_working_set_per_invocation"] == [1001, 1002], "peak working set per invocation")

    res, _, _, _ = run(plants={1: {"exp": {"analyze_all": 1.3}}, 2: {"exp": {"analyze_all": 1.25}}})  # US2-2
    c.expect(res["outcome"] == "support" and res["secondary"]["slope_above_1"] == ["analyze_all"] and
             res["secondary"]["stage_slopes"]["analyze_all"]["range"] == [1.25, 1.3],
             f"US2-2 superlinear stage listed, outcome stays support: {res['secondary']['slope_above_1']}")
    res, _, _, _ = run(plants={2: {"exp": {"critic": 1.4}}})
    c.expect(res["secondary"]["slope_above_1"] == [], "a slope above 1 in one census only is not listed")
    res, _, _, _ = run(plants={1: {"zero": (8, 1, "critic")}})
    lo = res["secondary"]["stage_slopes"]["critic"]["left_out"]
    c.expect(res["outcome"] == "support" and lo == [{"census": 1, "notes": 64, "median_ms": 0.0}],
             f"a zero median left out of the fit and listed: {lo}")

    res, _, _, _ = run(plants={2: {"drop": (64, 4, "critic")}})  # US1-2
    c.expect(res["outcome"] == "not_estimable" and "census 2: cell 64x4 stage critic" in res["reason"],
             f"US1-2 missing stage -> void, named: {res.get('reason')}")
    res, _, _, _ = run(plants={1: {"fail": (512, 16, "pipeline")}})
    c.expect(res["outcome"] == "not_estimable" and "512x16 stage pipeline" in res["reason"], "failed stage -> void")
    res, _, _, _ = run(plants={1: {"outcome": "stage_failed"}})
    c.expect(res["outcome"] == "not_estimable" and "stage_failed" in res["reason"], "bench stage_failed -> void")
    res, _, _, _ = run(plants={1: {"skip_cell": (128, 2)}})
    c.expect(res["outcome"] == "not_estimable" and "cell 128x2 absent" in res["reason"], "absent cell -> void")
    res, _, _, _ = run(catalog=("export",))  # US1-3
    c.expect(res["outcome"] == "not_estimable" and "bench run" in res["reason"] and res["coverage"],
             "US1-3 no bench run -> not_estimable with coverage")
    res, sim, _, _ = run(crash=2)
    c.expect(res["outcome"] == "not_estimable" and sim.excluded == [("census 2", "timeout")] and
             {"census": 2, "status": "excluded:timeout"} in res["coverage"], "timeout excluded, listed, void")

    tree = ast.parse(ANALYSIS.read_text(encoding="utf-8"))
    names = {n.names[0].name for n in ast.walk(tree) if isinstance(n, ast.Import)} | \
            {n.module for n in ast.walk(tree) if isinstance(n, ast.ImportFrom)}
    c.expect(not names & {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"},
             f"no network or process module imported: {sorted(n for n in names if n)}")
    c.expect(any("process invocation per cell" in d for d in mod.DEVIATIONS), "DEVIATIONS lists the bench mismatch")

    if not (a.dev_bin and (Path(a.dev_bin) / "midigenesis_ws.exe").is_file()):  # Qt-free core build: no studio CLI
        print("skip: the real-entry dry run needs midigenesis_ws, which this build (Qt-free core) does not have")
        return c.done()
    bounded_dry_run(c, a.dev_bin)
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
