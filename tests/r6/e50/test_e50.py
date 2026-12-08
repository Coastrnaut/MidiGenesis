"""research.r6_e50 (MG-806, R6-175): E50 diagnostic information and fix effectiveness. The analyze() path runs on a
simulated studio CLI (a planted diagnostic registry, validate replies keyed by the item file name, repair outcomes
planted per code and arm); the registered entry then runs through the repository's runner on a planted root with the
slot's binaries, bounded to three codes and two songs (a dry run, never of record). Offline only, mock provider only."""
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

ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e50" / "analysis.py"  # MG-943: oracle export
sys.path.insert(0, str(EP.REPO / "scripts" / "experiments"))
import oracle_runner  # noqa: E402  (MG-963: moved runner names from the evidence.r7_oracle_runner export)
import freeze  # noqa: E402

SONGS = "tests/fixtures/r6/main/songs"
BS = chr(92)


def load():
    spec = importlib.util.spec_from_file_location("e50_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def ok(result, code=0):
    return code, {"schema": "mg.studio.cli/1", "ok": code == 0, "result": result}


class Sim:
    """`midigenesis_ws studio` with N planted codes c.k00..: each example is `MGL 1\\x0aBAD k` (escaped as the registry
    does). validate reads the item file name `<code>--<origin>.mgl` and reports that code first (or `c.other` for a
    planted drop) with one fix (prepend '#'). repair succeeds per `succeed(code_index, origin, info)`."""

    def __init__(self, tmp, n=30, succeed=None, drops=(), catalog=("mgl diagnostics", "mgl validate", "mgl repair"),
                 crash=None, worse=None, fallback=False):
        self.out_dir = tmp / "out"
        self.out_dir.mkdir()
        self.root, self.bin_dirs, self.fallback_active = EP.REPO, {"release": tmp}, fallback
        self.codes = [f"c.k{i:02d}" for i in range(n)]
        self.succeed = succeed or (lambda k, origin, info: info in ("hint", "fix"))
        self.drops, self.catalog, self.crash, self.worse = set(drops), catalog, crash, worse
        self.calls, self.excluded, self.checks = [], [], []

    def check(self, *a):
        self.checks.append(a)

    def exclude(self, unit, reason):
        self.excluded.append((unit, reason))

    def short(self, value):
        return Path(value).name

    def studio(self, config, program, args, request=None, timeout=300, env=None, cwd=None, label=None):
        assert config == "release" and program == "midigenesis_ws" and request is None
        self.calls.append(list(args))
        if args == ["--help"]:
            return ok({"commands": [{"id": c} for c in self.catalog]})
        if args[:3] == ["mgl", "diagnostics", "--list"]:
            codes = [{"code": c, "stage": "semantic" if i % 2 else "parse", "severity": "error"}
                     for i, c in enumerate(self.codes)]
            codes += [{"code": "c.json", "stage": "schema", "severity": "error"},
                      {"code": "c.warn", "stage": "lint", "severity": "warning"}]
            return ok({"codes": codes, "registry_schema": "x"})
        if args[:3] == ["mgl", "diagnostics", "--explain"]:
            if args[3] == "c.json":
                return ok({"entry": {"code": "c.json", "example": "{}", "example_kind": "jsonschema"}})
            return ok({"entry": {"code": args[3], "example": f"MGL 1{BS}x0aBAD {args[3]}", "example_kind": "plan"}})
        path = Path(args[args.index("--mgl") + 1])
        code, origin = path.stem.split("--")
        text = path.read_bytes()
        assert text.endswith(f"BAD {code}\n".encode()) or origin == "example", path.name
        if args[:2] == ["mgl", "validate"]:
            first = "c.other" if (code, origin) in self.drops else code
            return ok({"ok": False, "errors": 1, "diagnostics": [
                {"code": first, "severity": "error", "message": "m", "path": "/", "line": 1, "column": 1,
                 "fixes": [{"rationale": "r", "edits": [{"start": 0, "end": 0, "replacement": "#"}]}]}]}, 5)
        assert args[:2] == ["mgl", "repair"] and args[args.index("--provider") + 1] == "mock", args
        info = args[args.index("--info") + 1]
        if self.crash == (code, origin, info):
            return 1, None
        k = self.codes.index(code)
        good = self.succeed(k, origin, info)
        bad = self.worse == (code, info)
        reply = b"#" + text if info == "fix" else text + b" "
        return ok({"info": info, "provider_class": "mock", "cost_usd": 0.0, "errors_before": 1,
                   "errors_after": 0 if good else 2 if bad else 1,
                   "outcome": "repaired" if good else "worse" if bad else "unchanged",
                   "reply_sha256": hashlib.sha256(reply).hexdigest()})


class Entry:
    confirmatory, id = True, "E50"


def bounded_dry_run(c, dev_bin):
    text = ANALYSIS.read_text(encoding="utf-8")
    c.expect(text.count("MAX_CODES = None") == 1, "bounded dry run: the planted analysis has the MAX_CODES line")
    text = text.replace("MAX_CODES = None", "MAX_CODES = 3")
    songs = sorted((EP.REPO / SONGS).glob("*.mgl"))[:2]
    files = {f"{SONGS}/{p.name}": None for p in songs}
    files.update({"scripts/experiments/validated_methods.json": None, "tests/r6/mgl/taxonomy/taxonomy.json": None, "src/mgl/repair_turn.cpp": None,
                  "include/midigenesis/mgl/repair_turn.h": None, "scripts/experiments/e50/analysis.py": text})
    # E50 was recorded in the repository's frozen.json before the MG-708 margin rule, which judges only new entries;
    # the planted root carries that same record (its real hash) so the freeze treats E50 as recorded, as in the repo.
    recorded = json.loads((EP.REPO / freeze.FROZEN).read_text(encoding="utf-8"))["entries"]["E50"]
    c.expect(recorded == freeze.sha256_text(EP.real_entry("E50")[0]),
             "the repository's frozen.json records E50 with its entry hash")
    files[freeze.FROZEN] = json.dumps({"schema": freeze.SCHEMA, "runner_version": freeze.RUNNER_VERSION,
                                       "entries": {"E50": recorded},
                                       "claim_table_rules": {"path": freeze.RULES, "sha256": None}}, indent=2)
    with EP.EntryRoot("E50", files) as p:
        # Chore C8 (2026-12-06): the runner's default 900 s bound expired beside five agent builds and a gate (66 s in a
        # gate run); 1500 s, inside the ctest TIMEOUT of 1800 s (tests/r6/experiments.cmake).
        r, res = p.run(dev_bin=dev_bin, timeout=1500)
        good = res is not None and res.get("outcome") == "not_estimable" and "reachable codes" in (res.get("reason") or "")
        c.expect(good, f"bounded dry run: three codes -> not_estimable (fewer than 25): {res and res.get('outcome')} "
                       f"{res and res.get('reason')} {r.stdout[-400:]} {r.stderr[-600:]}")
        items = json.loads((p.out / "items.json").read_text(encoding="utf-8")) if (p.out / "items.json").is_file() else {}
        c.expect(len({i["code"] for i in items.get("items", [])}) == 3 and all(items.get("repairer", {}).values()),
                 f"bounded dry run: three reachable codes with the repairer pin: {items.get('repairer')}")
        kinds = {" ".join(x["args"][:2]) for x in p.attempts() if x.get("kind") == "call"}
        c.expect({"mgl diagnostics", "mgl validate"} <= kinds, f"bounded dry run: registry and validate calls made: {kinds}")
        man = json.loads((p.out / "manifest.json").read_text(encoding="utf-8"))
        c.expect(man.get("mode") == "dry", f"never of record: mode {man.get('mode')}")


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r6_e50")
    mod = load()
    reg = json.loads((EP.REPO / "scripts/experiments/multiplicity_registry.json").read_text(encoding="utf-8"))
    entry = freeze.load(EP.REPO)[0]["E50"]
    c.expect(mod.MIN_CODES == 25 and mod.MDE == 0.51 and [x[1] for x in mod.ARMS] == ["code", "locator", "hint", "fix"],
             "E50 frozen settings: 25 codes, MDE 0.51, arms A..D = code, locator, hint, fix")

    def run(**kw):
        with tempfile.TemporaryDirectory() as td:
            sim = Sim(Path(td), **kw)
            res = mod.analyze(sim)
            pc = sim.out_dir / "per-code.json"
            return res, sim, json.loads(pc.read_text(encoding="utf-8")) if pc.is_file() else None

    c.expect(mod.RESAMPLES == 10000, "the registered interval uses 10,000 cluster bootstrap resamples")
    res, sim, pc = run()  # US1-1 (full resample count)
    mod.RESAMPLES = 400   # the remaining simulated runs check outcomes and counts, not interval precision
    pr, sec = res["primary"], res["secondary"]
    c.expect(res["outcome"] == "support" and pr["estimate"] == 1.0 and pr["interval"] == [1.0, 1.0] and
             pr["p_raw"] < 0.05 and pr["n"] == 30 and pr["test"] == "sign_test",
             f"US1-1 C always repairs, B never: support, estimate 1, raw p < 0.05: {res.get('outcome')} {pr}")
    c.expect(oracle_runner.load().validate(res, entry, reg) == [], f"result passes the runner's validation: {oracle_runner.load().validate(res, entry, reg)}")
    c.expect(sec["items"] == 30 * 25 and sec["reachable_codes"] == 30 and sec["not_seedable"] == {"c.json": "jsonschema"}
             and len(sec["item_set_sha256"]) == 64 and all(sec["repairer_pin"].values()),
             f"US3 items: example + 24 songs per code, non-plan code not seedable, pins: {sec['items']}")
    repairs = [x for x in sim.calls if x[:2] == ["mgl", "repair"]]
    c.expect(len(repairs) == 4 * 750 and all("mock" in x for x in repairs), "one repair turn per item and arm, mock only")
    c.expect(sec["by_arm"] == {"A": 0.0, "B": 0.0, "C": 1.0, "D": 1.0} and sec["collateral_proxy"]["D"] == 1.0 and
             sec["collateral_proxy"]["C"] == 0.0, f"US2 success by arm and the collateral proxy: {sec['by_arm']}")
    ids = [s["id"] for s in res["secondaries"]]
    c.expect(ids == ["E50.d_minus_c", "E50.b_minus_a", "E50.mcnemar_c_vs_b", "E50.mcnemar_d_vs_c",
                     "E50.mcnemar_b_vs_a"] and res["secondaries"][2]["discordant_hi"] == 750,
             f"US2 secondaries with ids and raw p: {ids}")
    c.expect(len(pc) == 30 and pc[0]["c_minus_b"] == 1.0, "per-code.json written")

    res, _, _ = run(succeed=lambda k, o, info: info in ("hint", "fix") if (k + len(o)) % 3 else info == "fix")
    c.expect(res["primary"]["test"] == "cluster_mean_t" and 0 < res["primary"]["estimate"] < 1 and
             res["primary"]["p_raw"] < 0.05 and res["outcome"] == "support",
             f"varying code means: validated cluster_mean_t, support: {res['primary']}")
    res, _, _ = run(succeed=lambda k, o, info: info == "fix")  # US1-2
    c.expect(res["outcome"] == "null" and res["primary"]["estimate"] == 0.0 and res["primary"]["p_raw"] == 1.0,
             f"US1-2 identical B and C: null: {res['primary']}")
    res, _, _ = run(succeed=lambda k, o, info: info in ("locator", "fix"))  # US1-3
    c.expect(res["outcome"] == "contrary" and len(res["secondary"]["negative_codes"]) == 30,
             f"US1-3 C below B: contrary, codes named: {res.get('outcome')}")
    res, _, _ = run(n=24)  # US1-4
    c.expect(res["outcome"] == "not_estimable" and "24 reachable codes" in res["reason"], f"US1-4: {res.get('reason')}")
    res, _, _ = run(catalog=("mgl diagnostics", "mgl validate"))
    c.expect(res["outcome"] == "not_estimable" and "mgl repair" in res["reason"], "missing command named")

    res, sim, _ = run(drops={("c.k03", "main-05"), ("c.k07", "example")})  # US3-1
    sec = res["secondary"]
    c.expect(sec["dropped"] == {"c.k03": 1} and sec["unreachable"] == ["c.k07"] and sec["reachable_codes"] == 29 and
             sec["items"] == 29 * 25 - 1, f"US3-1 drops counted, a code without its example unreachable: {sec['dropped']}")
    res, sim, _ = run(crash=("c.k05", "main-02", "hint"), worse=("c.k01", "code"))
    c.expect(res["outcome"] == "support" and len(res["secondary"]["excluded"]) == 1 and len(sim.excluded) == 1 and
             res["primary"]["n_items"] == 749 and res["secondary"]["new_error_rate"]["A"] == 25 / 750,
             f"excluded attempt leaves the pairing; planted worse is a new error: {res['primary'].get('n_items')}")
    def with_raw(**kw):
        with tempfile.TemporaryDirectory() as td:
            sim = Sim(Path(td), **kw)
            res = mod.analyze(sim)
            raw = sim.out_dir / "raw.json"
            return res, (json.loads(raw.read_text(encoding="utf-8")) if raw.is_file() else None)
    EP.raw_table_checks(c, "E50", lambda: with_raw(
        succeed=lambda k, o, info: info in ("hint", "fix") if (k + len(o)) % 3 else info == "fix",
        crash=("c.k05", "main-02", "hint")), failed=["c.k05"])
    res, _, _ = run(succeed=lambda k, o, info: info in ("hint", "fix") if (k + len(o)) % 3 else info == "fix",
                    fallback=True)
    c.expect(res["primary"]["test"] == "sign_test" and res["secondary"]["fallback_reason"] == "method gate",
             "the runner's fallback switches the primary to the sign test")
    mined = {x["code"] for x in json.loads((EP.REPO / mod.TAXONOMY).read_text(encoding="utf-8"))["codes"]}
    c.expect(bool(mined), f"mined codes read from the taxonomy: {sorted(mined)}")

    tree = ast.parse(ANALYSIS.read_text(encoding="utf-8"))
    names = {n.names[0].name for n in ast.walk(tree) if isinstance(n, ast.Import)} | \
            {n.module for n in ast.walk(tree) if isinstance(n, ast.ImportFrom)}
    c.expect(not names & {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"},
             f"no network or process module imported: {sorted(n for n in names if n)}")
    c.expect(len(mod.DEVIATIONS) == 4, "DEVIATIONS lists the four method notes")

    if not (a.dev_bin and (Path(a.dev_bin) / "midigenesis_ws.exe").is_file()):
        print("skip: the real-entry dry run needs midigenesis_ws, which this build (Qt-free core) does not have")
        return c.done()
    bounded_dry_run(c, a.dev_bin)
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
