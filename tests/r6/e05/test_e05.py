"""research.r6_e05 (MG-771, R6-021): the E05 validator error-rate study. The item generator is checked for determinism
and labels; analyze() runs on a simulated studio CLI (planted false passes, false rejects, invisible patches, internal
errors, crashes) and, bounded to two items per class, on the slot's real `studio plan lint` / `plan apply`; the real
entry then runs through the repository's runner on a planted root (a dry run, never of record), which refuses it with
`not_run: method_not_validated` while MG-721 has not written scripts/experiments/validated_methods.json. Offline only."""
import ast
import importlib.util
import json
import os
import math
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
import entry_plant as EP  # noqa: E402

# Round 7 M6 (MG-945/946, B2): the pre-migration analysis from the oracle export (load path only)
ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e05" / "analysis.py"
SONGS = "tests/fixtures/r6/main/songs"


def load():
    sys.path.insert(0, str(ANALYSIS.parent.parent))
    spec = importlib.util.spec_from_file_location("e05_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    if not hasattr(mod.stats, "binomial_exact"):
        # Labelled stand-in while MG-721 (stats.binomial_exact) is not on main: the exact lower tail, test use only.
        def binomial_exact(k, n, p0=0.5):
            return {"p_less": sum(math.comb(n, i) * p0 ** i * (1 - p0) ** (n - i) for i in range(k + 1))}
        mod.stats.binomial_exact = binomial_exact
        print("note: stats.binomial_exact stand-in (MG-721 not on main)")
    return mod


class Sim:
    """A simulated studio CLI with planted outcomes per item id (the item file stem)."""

    def __init__(self, root, out, catalog=("plan lint", "plan apply"), passes=(), internal=(), crash=(), invisible=()):
        self.root, self.out_dir = root, out
        self.catalog, self.passes, self.internal, self.crash, self.invisible = catalog, passes, internal, crash, invisible
        self.calls, self.excluded = [], []

    def check(self, *a):
        pass

    def exclude(self, unit, reason):
        self.excluded.append((unit, reason))

    def studio(self, config, program, args, request=None, timeout=300):
        self.calls.append(list(args))
        if args == ["--help"]:
            return 0, {"ok": True, "result": {"commands": [{"id": c} for c in self.catalog]}}
        item = Path(args[args.index("--mgl") + 1]).stem
        valid = item.split("-")[0] in {f.__name__ for f in MOD.VALID}
        if args[:2] == ["plan", "apply"]:
            return (0, {"ok": True}) if item in self.invisible else (5, {"ok": False, "error": {"code": "studio.validation.mgl"}})
        if item in self.crash:
            return 3221225477, None
        if item in self.internal:
            return 1, {"ok": False, "error": {"code": "studio.internal"}}
        if valid != (item in self.passes):
            return 0, {"ok": True, "result": {"errors": 0}}
        return 5, {"ok": False, "error": {"code": "studio.validation.mgl"}}


class RealCtx(Sim):
    """The slot's real studio CLI (dev binaries), for a bounded development run of analyze()."""

    def __init__(self, root, out, exe):
        super().__init__(root, out)
        self.exe = exe

    def studio(self, config, program, args, request=None, timeout=300):
        self.calls.append(list(args))
        r = subprocess.run([str(self.exe), "studio", *args, "--json"], capture_output=True, timeout=timeout)
        try:
            env = json.loads(r.stdout.decode("utf-8")) if r.stdout.strip() else None
        except ValueError:
            env = None
        return r.returncode, env


MOD = None


def main(argv=None) -> int:
    global MOD
    a = EP.args(argv)
    c = EP.Checks("r6_e05")
    MOD = mod = load()
    c.expect(len(mod.INVALID) == 12 and len(mod.VALID) == 6 and mod.PER_CLASS == 50 and mod.P0 == 0.05,
             "E05 sizes: 12 invalid and 6 valid classes, 50 items each, p0 0.05")
    with tempfile.TemporaryDirectory() as td:
        one = mod.make_items(EP.REPO, Path(td) / "a")
        two = mod.make_items(EP.REPO, Path(td) / "b")
        c.expect([x["sha256"] for x in one] == [x["sha256"] for x in two], "SC-001 items identical on rerun")
        c.expect(len(one) == 900 and sum(x["label"] == "invalid" for x in one) == 600, "900 items, 600 invalid")
        songs = {b: (EP.REPO / SONGS / f"{b}.mgl").read_bytes() for b in mod.BRIEFS}
        c.expect(all(x["file"].read_bytes() != songs[x["song"]] for x in one), "every item differs from its song")
        c.expect(len({x["sha256"] for x in one if x["class"] == "tempo_edge"}) > 1, "items of a class vary")

    def run(**kw):
        with tempfile.TemporaryDirectory() as td:
            out = Path(td) / "out"
            out.mkdir()
            sim = Sim(EP.REPO, out, **kw)
            res = mod.analyze(sim)
            pc = out / "per-class.json"
            return res, sim, (json.loads(pc.read_text(encoding="utf-8")) if pc.is_file() else None)

    res, sim, pc = run()
    pr = res.get("primary", {})
    c.expect(res["outcome"] == "support" and pr["estimate"] == 0 and pr["n"] == 600 and
             abs(pr["p_raw"] - 0.95 ** 600) < 1e-12 and len(pr["interval"]) == 2,
             f"US1-1 all rejected -> support, p = 0.95^600: {res.get('outcome')} {pr.get('p_raw')}")
    c.expect(0.015 < pr["mde"] < 0.03, f"MDE at n = 600 about 0.02: {pr.get('mde')}")
    c.expect(res["secondary"]["false_reject"]["k"] == 0 and res["secondary"]["patch_path_visibility"]["rate"] == 1.0,
             "no false rejects; every invalid item visible on the patch path")
    c.expect(len(pc["classes"]) == 18 and sum(x["items"] for x in pc["classes"]) == 900, "per-class.json: 18 classes")
    planted = [f"bad_note-{i:02d}" for i in range(40)]
    res, _, _ = run(passes=planted)
    c.expect(res["outcome"] == "contrary" and res["primary"]["k"] == 40 and "Wilson upper" in res["reason"],
             f"US1-2 planted false passes -> contrary: {res.get('outcome')}")
    res, _, _ = run(passes=["bad_note-00", "bad_key-03"])
    c.expect(res["outcome"] == "support" and res["primary"]["false_passes"] == ["bad_note-00", "bad_key-03"],
             "two false passes listed; still support")
    res, sim, _ = run(catalog=("plan apply",))
    c.expect(res["outcome"] == "not_estimable" and len(sim.calls) == 1, "US1-3 no plan lint -> not_estimable")
    res, _, pc = run(passes=["title-07"], invisible=["bad_key-01"], internal=["bad_meter-00"], crash=["tempo_range-02"])
    sec = res["secondary"]
    c.expect(sec["false_reject"]["k"] == 1 and [x for x in pc["classes"] if x["class"] == "title"][0]["k"] == 1,
             "US2-1 planted false reject counted in its class")
    c.expect(sec["patch_path_invisible"] == ["bad_key-01"], "US2-2 invisible patch listed")
    c.expect([x["id"] for x in sec["internal_rejects"]] == ["bad_meter-00"] and res["primary"]["k"] == 0,
             "US2-3 internal error is a reject, listed")
    c.expect(res["primary"]["n"] == 599 and [x for x in pc["classes"] if x["class"] == "tempo_range"][0]["excluded"] == 1,
             "crash excluded from the primary and listed")
    c.expect("holm" not in json.dumps(res).lower(), "raw p only (no adjusted value)")

    tree = ast.parse(ANALYSIS.read_text(encoding="utf-8"))
    imports = {n.names[0].name for n in ast.walk(tree) if isinstance(n, (ast.Import, ast.ImportFrom)) and n.names}
    c.expect(not imports & {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"},
             f"no network or process module imported: {sorted(imports)}")

    exe = Path(a.dev_bin or "") / "midigenesis_ws.exe"
    if not (a.dev_bin and exe.is_file()):
        print("skip: the real-binary runs need midigenesis_ws, which this build (Qt-free core) does not have")
        return c.done()
    # T005: bounded development run on the real studio CLI: two items per class (never of record)
    mod.PER_CLASS = 2
    with tempfile.TemporaryDirectory() as td:
        out = Path(td) / "out"
        out.mkdir()
        ctx = RealCtx(EP.REPO, out, exe)
        res = mod.analyze(ctx)
        items = json.loads((out / "items.json").read_text(encoding="utf-8"))
        wrong = [x["id"] for x in items if (x["lint"] == "passed") == (x["label"] == "invalid")]
        c.expect(len(items) == 36 and not ctx.excluded, f"bounded real run: 36 items, none excluded: {ctx.excluded}")
        c.expect(res["outcome"] in ("support", "contrary", "null") and res["primary"]["n"] == 24,
                 f"bounded real run: the primary is computed over 24 invalid items: {res.get('outcome')}")
        print(f"bounded real run (dev, never of record): outcome {res['outcome']}, misclassified {wrong}, internal "
              f"{[x['id'] for x in res['secondary']['internal_rejects']]}")
    mod.PER_CLASS = 50
    with EP.EntryRoot("E05") as p:
        r, res = p.run(dev_bin=a.dev_bin)
        # The planted root carries no validated_methods.json, so the dry run is refused at the method gate; every
        # method it names must be validated in the repository's file (MG-721), so the run of record passes the gate.
        c.expect(res is not None and res.get("outcome") == "not_run" and "method_not_validated" in res.get("reason", ""),
                 f"planted dry run -> not_run: method_not_validated: {res and res.get('reason')} {r.stdout[-300:]}")
        named = [x.strip() for x in (res or {}).get("reason", "").partition(":")[2].split(",") if x.strip()]
        vm = EP.REPO / "scripts" / "experiments" / "validated_methods.json"
        listed = json.loads(vm.read_text(encoding="utf-8")).get("methods", {}) if vm.is_file() else {}
        unvalidated = [x for x in named if (listed.get(x) or {}).get("status") != "validated"]
        c.expect(named and (not vm.is_file() or not unvalidated),
                 f"every entry method is validated in validated_methods.json (or MG-721 not merged): {named} -> {unvalidated}")
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
