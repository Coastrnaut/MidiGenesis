"""research.r6_e04 (MG-770, R6-020): the E04 detector calibration. analyze() runs on a simulated studio CLI (all
found, one transform type missed, a missing command, a planted flag on the related pair main-02/main-03, crashes);
then, bounded to two songs, two transforms and two levels, on the slot's real `studio lab plant`, `lab detect` and
`screen`; then the real entry runs through the repository's runner on a planted root (a dry run, never of record),
which refuses it with `not_run: method_not_validated` while MG-721 has not written
scripts/experiments/validated_methods.json. Offline only."""
import ast
import importlib.util
import json
import math
import os
import random
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
import entry_plant as EP  # noqa: E402

ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e04" / "analysis.py"  # MG-943: oracle export


def load():
    sys.path.insert(0, str(EP.REPO / "scripts" / "experiments"))
    spec = importlib.util.spec_from_file_location("e04_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    if not hasattr(mod.stats, "cluster_mean_t"):
        # Labelled stand-in while MG-721 (stats.cluster_mean_t) is not on main: a t test of the cluster means with a
        # normal tail, test use only.
        def cluster_mean_t(clusters, mu=0.0):
            m = [sum(c) / len(c) for c in clusters if c]
            k, avg = len(m), sum(m) / len(m)
            sd = math.sqrt(sum((x - avg) ** 2 for x in m) / (k - 1)) if k > 1 else 0.0
            if sd == 0.0:
                return {"mean": avg, "p_greater": float("nan"), "reason": "no variation between cluster means"}
            t = (avg - mu) / (sd / math.sqrt(k))
            return {"mean": avg, "t": t, "p_greater": 0.5 * math.erfc(t / math.sqrt(2))}
        mod.stats.cluster_mean_t = cluster_mean_t
        print("note: stats.cluster_mean_t stand-in (MG-721 not on main)")
    return mod


class Sim:
    """A simulated studio CLI. Planted cases: `miss` transform types are never found; `noisy` songs miss level 4;
    `related_flag` makes the main-02 motif match inside main-03; `crash` case ids crash on plant."""

    def __init__(self, out, catalog=("lab plant", "lab detect", "screen"), miss=(), noisy=(), related_flag=False,
                 crash=(), neg_flag=0.0, refuse=()):
        self.root, self.out_dir = EP.REPO, out
        self.refuse = refuse  # chore C36: case ids whose planting is refused (exit 2, transform.no_source)
        self.catalog, self.miss, self.noisy, self.related_flag, self.crash = catalog, miss, noisy, related_flag, crash
        self.neg_flag = neg_flag
        self.calls, self.excluded = [], []

    def check(self, *a):
        pass

    def exclude(self, unit, reason):
        self.excluded.append((unit, reason))

    def studio(self, config, program, args, request=None, timeout=300):
        self.calls.append(list(args))
        if args == ["--help"]:
            return 0, {"ok": True, "result": {"commands": [{"id": c} for c in self.catalog]}}
        opt = {args[i]: args[i + 1] for i in range(2 if args[0] == "lab" else 1, len(args) - 1, 2)}
        if args[:2] == ["lab", "plant"]:
            case = Path(opt["--out"]).parent.name
            if case in self.crash:
                return 3221225477, None
            if case in self.refuse:
                return 2, {"ok": False, "error": {"code": "transform.no_source", "message": "planted refusal"}}
            start = 9600 * int(opt["--level"])
            Path(opt["--labels-out"]).write_text(json.dumps({"occurrences": [
                {"track": "LEAD", "start_tick": start, "end_tick": start + 1920, "type": opt["--transform"]}]}),
                encoding="utf-8")
            Path(opt["--out"]).write_text(case, encoding="utf-8")
            return 0, {"ok": True, "result": {}}
        if args[:2] == ["lab", "detect"]:
            song = Path(opt["--song"])
            motif_case = Path(opt["--labels"]).parent.name
            if song.suffix == ".mgproj":  # a positive
                case = song.parent.name
                s, lvl = case[:7], int(case.rsplit("-L", 1)[1])
                t = case[8:].rsplit("-L", 1)[0]
                if t in self.miss or (s in self.noisy and lvl == 4):
                    return 0, {"ok": True, "result": {"matches": [], "report": {"occurrences": []}}}
                start = 9600 * lvl
                return 0, {"ok": True, "result": {
                    "matches": [{"bar": 9, "score": 1.0, "source": False}, {"bar": 1, "score": 1.0, "source": True}],
                    "report": {"occurrences": [
                        {"bar": 9, "track": "LEAD", "start_tick": start, "end_tick": start + 1920, "source": False},
                        {"bar": 1, "track": "LEAD", "start_tick": 0, "end_tick": 1920, "source": True}]}}}
            hit = (self.related_flag and motif_case.startswith("main-02") and song.stem == "main-03") or \
                random.Random(f"{motif_case}{song}").random() < self.neg_flag
            m = [{"bar": 3, "score": 0.5, "source": False}] if hit else []
            o = [{"bar": 3, "track": "LEAD", "start_tick": 0, "end_tick": 960, "source": False}] if hit else []
            return 0, {"ok": True, "result": {"matches": m, "report": {"occurrences": o}}}
        if args[0] == "screen":
            pos = Path(opt["--score"]).suffix == ".mgproj"
            return 0, {"ok": True, "result": {"outcome": "hit" if pos else "clear", "max_overlap": 1.0 if pos else 0.0}}
        raise AssertionError(args)


class RealCtx(Sim):
    """The slot's real studio CLI (dev binaries), for a bounded development run of analyze()."""

    def __init__(self, out, exe):
        super().__init__(out)
        self.exe = exe

    def studio(self, config, program, args, request=None, timeout=300):
        self.calls.append(list(args))
        r = subprocess.run([str(self.exe), "studio", *args, "--json"], capture_output=True, timeout=timeout)
        try:
            env = json.loads(r.stdout.decode("utf-8")) if r.stdout.strip() else None
        except ValueError:
            env = None
        return r.returncode, env


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r6_e04")
    mod = load()
    mod.RESAMPLES = 200
    c.expect(len(mod.ALL_SONGS) == 24 and len(mod.TRANSFORMS) == 7 and mod.LEVELS == [1, 2, 3, 4] and mod.MU == 0.8,
             "E04 sizes: 24 songs x 7 transforms x 4 levels, mu 0.8")
    c.expect(mod.RELATED_BY_CONSTRUCTION == [("main-02", "main-03"), ("main-13", "main-15")] and
             "2f4ad7b85" in mod.RELATED_SOURCE, "related-by-construction pairs copied with their source commit")
    f = mod.folds()
    c.expect(len(f["calibration"]) == 12 and not set(f["calibration"]) & set(f["test"]) and f == mod.folds(),
             "folds: 12 + 12 songs, disjoint, reproducible")
    targets = [mod.negative_targets(EP.REPO, s, t, "absent") for s in mod.ALL_SONGS for t in range(7)]
    c.expect(all(x[0][1] != s for x, s in zip(targets, [s for s in mod.ALL_SONGS for _ in range(7)])) and
             all(len(x) == 2 for x in targets), "source (a) never the song itself; source (c) absent when missing")
    units = [(1, 0.9), (1, 0.5), (0, 0.5), (0, 0.1), (1, 0.3), (0, 0.7)]

    def run(**kw):
        with tempfile.TemporaryDirectory() as td:
            out = Path(td)
            sim = Sim(out, **kw)
            res = mod.analyze(sim)
            cj = out / "cases.json"
            return res, sim, (json.loads(cj.read_text(encoding="utf-8")) if cj.is_file() else None)

    res, sim, cj = run(noisy=("main-05", "main-06"))
    pr = res.get("primary", {})
    c.expect(res["outcome"] == "support" and pr["n"] == 24 and pr["cases"] == 672 and len(pr["interval"]) == 2 and
             pr["p_raw"] < 0.05 and pr["estimate"] > 0.8, f"US1-1 found -> support: {res.get('outcome')} {pr.get('p_raw')}")
    c.expect(pr["mde"] > 0 and "holm" not in json.dumps(res).lower(), "MDE in recall units; raw p only")
    c.expect(len(cj["cases"]) == 672 and len(cj["negatives"]) == 336 and cj["related_source"] == mod.RELATED_SOURCE,
             "cases.json: 672 cases, 336 negatives of sources a and b (MG-286 absent here)")
    fp = res["secondary"]["false_positive"]["motif"]
    c.expect(fp["c"]["status"] == "not_estimable" and fp["a"]["primary_view"]["n"] == 168 - 2,
             f"US2-2 source c not_estimable; source a primary view drops the related pairs: {fp['a']}")
    auc = res["secondary"]["auc"]["motif"]["primary_view"]
    c.expect(auc["estimate"] > 0.97, f"US2-3 separating scores (14 missed cases tie at 0) -> AUC near 1: {auc['estimate']}")
    cal = res["secondary"]["calibrated"]["motif"]
    c.expect(cal["test_false_positive"]["k"] == 0 and cal["test_recall"]["rate"] > 0.9, f"calibrated threshold: {cal}")

    res, _, _ = run()
    c.expect(res["outcome"] == "support" and "limit p" in res["primary"].get("note", "") and res["primary"]["p_raw"] == 0,
             "every per-song recall equal (1.0): limit p = 0, support")

    res, _, _ = run(miss=("ornament",), noisy=("main-07",))
    c.expect(res["outcome"] in ("contrary", "support") and res["primary"]["falsifier_types"] == ["ornament"] and
             res["secondary"]["recall_by_transform"]["motif"]["ornament"]["rate"] == 0,
             f"US1-2 a missed type is named under the falsifier: {res.get('outcome')}")
    res, _, _ = run(miss=("ornament", "fragment", "augment"), noisy=("main-07",))
    c.expect(res["outcome"] == "contrary" and "ornament" in res["reason"], f"US1-2 contrary: {res.get('outcome')}")

    res, sim, _ = run(catalog=("lab plant", "screen"))
    c.expect(res["outcome"] == "not_estimable" and len(sim.calls) == 1, "US1-3 no lab detect -> not_estimable")

    res, sim, cj = run(related_flag=True, noisy=("main-05",))
    fpa = res["secondary"]["false_positive"]["motif"]["a"]
    flags = res["secondary"]["related_flags"]
    c.expect(fpa["primary_view"]["k"] == 0 and fpa["sensitivity_view"]["k"] == 1 and
             [x["id"] for x in flags] == ["a-main-02-transpose"],
             f"US2-1 / SC-003 related flag only in the sensitivity view and named: {fpa} {flags}")

    res, sim, _ = run(crash=("main-04-augment-L3",), noisy=("main-05",))
    c.expect(res["primary"]["cases"] == 671 and any(u == "main-04-augment-L3|plant" for u, _ in sim.excluded),
             "a crash excludes that case only and is listed")

    # chore C36: refused plantings listed by song and counted as misses in the sensitivity; the primary is unchanged
    refused = ("main-01-ornament-L4", "main-02-ornament-L4")
    res, sim, cj = run(refuse=refused, noisy=("main-05",))
    crashed, _, _ = run(crash=refused, noisy=("main-05",))
    lst, sens = res["secondary"]["refused_plantings"], res["secondary"]["recall_refusals_as_misses"]
    c.expect(lst == {s: [{"case": f"{s}-ornament-L4", "transform": "ornament", "size": 4,
                          "refusal_code": "transform.no_source", "exit": 2}] for s in ("main-01", "main-02")}
             and crashed["secondary"]["refused_plantings"] == {},
             f"chore C36: refused plantings listed by song with transform, size and refusal code: {lst}")
    c.expect(sens["denominator"] == 672 and sens["refused"] == 2 and sens["per_song"]["main-01"] == 27 / 28
             and sens["per_song"]["main-02"] == 27 / 28 and res["primary"]["per_song"]["main-01"] == 1.0
             and res["primary"]["cases"] == 670 and sens["estimate"] < res["primary"]["estimate"]
             and sens["disagreement"] is None,
             f"chore C36: the sensitivity counts the 2 refusals as misses over 672: {sens}")
    c.expect(json.dumps(res["primary"], sort_keys=True) == json.dumps(crashed["primary"], sort_keys=True)
             and res["outcome"] == crashed["outcome"] and "refusal" not in json.dumps(cj["cases"]),
             "chore C36: the primary with refusals is byte-identical to the old exclusion path (a crash) and "
             "cases.json is unchanged in shape")
    nores, _, _ = run(noisy=("main-05",))
    ns = nores["secondary"]["recall_refusals_as_misses"]
    c.expect(nores["secondary"]["refused_plantings"] == {} and ns["refused"] == 0
             and ns["estimate"] == nores["primary"]["estimate"],
             f"chore C36: without refusals the sensitivity equals the primary: {ns}")

    real_rows = mod.auc_row([{"song": "s1", "motif": {"score": x}} for k, x in units if k],
                            [{"motif_song": "s1", "motif": {"score": x}} for k, x in units if not k], "motif")
    c.expect(abs(real_rows["estimate"] - mod.stats.auc_mann_whitney([x for k, x in units if k],
                                                                    [x for k, x in units if not k])) < 1e-12,
             "mid-rank AUC equals stats.auc_mann_whitney with ties")

    saved = mod.mg286_plans
    mod.mg286_plans = lambda root: [(f"rec-{i}", p) for i, p in enumerate(sorted((root / mod.GENRES).glob("*.mgl")))]
    res, _, cj = run(noisy=("main-05",), neg_flag=0.3)
    mod.mg286_plans = saved
    fpc = res["secondary"]["false_positive"]["motif"]["c"]
    c.expect(fpc["primary_view"]["n"] == 168 and len(cj["negatives"]) == 504 and 0 < fpc["primary_view"]["k"] < 168,
             f"source (c) through the loader: 168 negatives, flagged rate measured: {fpc['primary_view']}")

    tree = ast.parse(ANALYSIS.read_text(encoding="utf-8"))
    imports = {n.names[0].name for n in ast.walk(tree) if isinstance(n, (ast.Import, ast.ImportFrom)) and n.names}
    c.expect(not imports & {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"},
             f"no network or process module imported: {sorted(imports)}")

    exe = Path(a.dev_bin or "") / "midigenesis_ws.exe"
    if not (a.dev_bin and exe.is_file()):
        print("skip: the real-binary runs need midigenesis_ws, which this build (Qt-free core) does not have")
        return c.done()
    # T007: bounded development run on the real studio CLI (never of record)
    mod.BRIEFS, mod.USE_TRANSFORMS, mod.LEVELS = ["main-02", "main-13"], ["transpose", "fragment"], [1, 2]
    with tempfile.TemporaryDirectory() as td:
        ctx = RealCtx(Path(td), exe)
        res = mod.analyze(ctx)
        cj = json.loads((Path(td) / "cases.json").read_text(encoding="utf-8"))
        c.expect(len(cj["cases"]) == 8 and not [u for u, r in ctx.excluded if "crash" in r or "adapter" in r],
                 f"bounded real run: 8 cases, no crash or adapter exclusion: {ctx.excluded}")
        c.expect(res["outcome"] in ("support", "contrary", "null") and res["primary"]["n"] == 2,
                 f"bounded real run: primary over 2 songs: {res.get('outcome')} {res.get('reason')}")
        print(f"bounded real run (dev, never of record): outcome {res['outcome']}, recall "
              f"{ {d: round(r['estimate'], 3) for d, r in res['secondary']['recall'].items()} }, motif FP a "
              f"{res['secondary']['false_positive']['motif']['a']}, related flags {res['secondary']['related_flags']}")
    mod.BRIEFS, mod.USE_TRANSFORMS, mod.LEVELS = list(mod.ALL_SONGS), list(mod.TRANSFORMS), [1, 2, 3, 4]
    # E04 was frozen before MG-708 (equivalence margins), so the planted root carries its recorded hash, as the real
    # repository does; a fresh freeze would refuse it as a new entry without a margin.
    real = json.loads((EP.REPO / "scripts" / "experiments" / "frozen.json").read_text(encoding="utf-8"))
    planted = {"schema": real["schema"], "runner_version": real["runner_version"],
               "entries": {"E04": real["entries"]["E04"]}}
    with EP.EntryRoot("E04", files={"scripts/experiments/frozen.json": json.dumps(planted)}) as p:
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
