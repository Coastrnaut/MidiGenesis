"""research.r6_e32 (MG-792, R6-105): the E32 analysis on a simulated studio CLI only.

No product binary is started: the simulator answers the catalog, `lab plant`, `album create`, `album add-track`,
`album duplicates` and `auto album` with planted guard reports, so every pair score is known. Cases: the route refusal
(one per missing step or fixture), support, null, both contrary rules, not_estimable, fold isolation of the threshold,
technical exclusions, the part 2 album counts and the runner's result validation. Hand-computed numbers to 1e-9.
Pre-build (spec FR-010): the run of record waits for MG-768 and MG-769 and the route items of plan.md.
"""
import importlib.util
import json
import math
import os
import shutil
import sys
import tempfile
from pathlib import Path
from types import SimpleNamespace

REPO = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(REPO / "scripts" / "experiments"))
import freeze  # noqa: E402
sys.path.insert(0, str(REPO / "tests" / "r6" / "runner"))
import oracle_runner  # noqa: E402  (MG-963: moved runner names from the evidence.r7_oracle_runner export)
import stats  # noqa: E402

ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e32" / "analysis.py"  # MG-942: oracle export
E04 = Path(os.environ.get("MG_R7_ORACLE_E04", "MG_R7_ORACLE_E04-unset")) / "scripts" / "experiments" / "e04" / "analysis.py"  # MG-943: oracle export
TYPES = ["exact", "transpose", "re_rhythm", "inner_voice", "section_transplant"]


def load(path, name):
    spec = importlib.util.spec_from_file_location(name, path)
    mod = importlib.util.module_from_spec(spec)
    sys.path.insert(0, str(path.parent))
    spec.loader.exec_module(mod)
    return mod


def catalog(drop=None):
    """Complete route; drop=(command id, param or None) removes a command or one parameter; ('enum', t) a transform."""
    cmds = {"lab plant": {"song": {}, "transform": {"enum": list(TYPES)}, "level": {}, "seed": {}, "out": {}},
            "album create": {"file": {}}, "album add-track": {"song": {}, "id": {}, "mgl": {}},
            "album duplicates": {"album": {}}, "auto album": {"album_brief": {}, "seed": {}, "guard": {}}}
    if drop:
        if drop[0] == "enum":
            cmds["lab plant"]["transform"]["enum"].remove(drop[1])
        elif drop[1] is None:
            cmds.pop(drop[0])
        else:
            cmds[drop[0]].pop(drop[1])
    return {"ok": True, "result": {"commands": [{"id": k, "params_schema": {"properties": v}} for k, v in cmds.items()]}}


class Sim:
    """Simulated studio CLI and runner context. score(project, track) gives a pair's planted score (whole-song
    resemblance / threshold); album(brief, guard, seed) the flagged pairs of an album-loop run."""

    def __init__(self, tmp, score, flagged=None, cat=None, crash=(), refuse=(), unmeasured=(), reuse=None):
        self.root, self.out_dir = tmp, tmp / "out"
        self.out_dir.mkdir(parents=True, exist_ok=True)
        self.score, self.flagged, self.cat = score, flagged or (lambda b, g, s: 0), cat or catalog()
        self.crash, self.refuse, self.unmeasured = set(crash), set(refuse), set(unmeasured)
        self.calls, self.excluded, self.checks, self.projects = [], [], [], {}
        (tmp / "tests/fixtures/r6/main/songs").mkdir(parents=True)
        for n in range(1, 25):
            (tmp / f"tests/fixtures/r6/main/songs/main-{n:02d}.mgl").write_text("MGL 1\n", encoding="utf-8")
        (tmp / "tests/r6/autonomy/album_duplicates/fixtures").mkdir(parents=True)
        (tmp / "tests/r6/autonomy/album_duplicates/fixtures/album-dup.json").write_text("{}", encoding="utf-8")
        if reuse is not None:
            d = tmp / "tests/fixtures/r6/album-reuse"
            d.mkdir(parents=True)
            (d / "pairs.json").write_text(json.dumps({"pairs": reuse}), encoding="utf-8")
        b = tmp / "tests/fixtures/r6/album-briefs"
        b.mkdir(parents=True)
        for i in range(1, 5):
            (b / f"b{i:02d}.json").write_text("{}", encoding="utf-8")

    def check(self, *a):
        self.checks.append(a)

    def exclude(self, unit, reason):
        self.excluded.append((unit, reason))

    def log(self, note):
        pass

    def studio(self, config, program, args, request=None, timeout=300):
        assert program == "midigenesis_ws" and config == "release"
        args = [str(a) for a in args]
        self.calls.append(args)
        if args == ["--help"]:
            return 0, self.cat
        opt = {args[i]: args[i + 1] for i in range(len(args) - 1) if args[i].startswith("--")}
        if args[:2] == ["lab", "plant"]:
            unit = (Path(opt["--song"]).stem, opt["--transform"], int(opt["--seed"]))
            if unit in self.crash:
                return None, None
            if unit in self.refuse:
                return 2, {"ok": False, "error": {"code": "studio.lab.plant"}}
            Path(opt["--out"]).write_text("planted", encoding="utf-8")
            return 0, {"ok": True, "result": {"transform": unit[1]}}
        proj = Path(opt["--project"]).as_posix()
        if args[:2] == ["album", "create"]:
            self.projects[proj] = []
            return 0, {"ok": True, "result": {"outcome": "created"}}
        if args[:2] == ["album", "add-track"]:
            self.projects[proj].append(opt["--id"])
            return 0, {"ok": True, "result": {"outcome": "added"}}
        if args[:2] == ["auto", "album"]:
            self.projects[proj] = ("auto", Path(opt["--album-brief"]).stem, opt["--guard"], int(opt["--seed"]))
            return 0, {"ok": True, "result": {"outcome": "satisfied"}}
        if args[:2] == ["album", "check"]:  # MG-1111: the step list's album step after `auto album`
            return 0, {"ok": True, "result": {"outcome": "pass"}}
        assert args[:2] == ["album", "duplicates"], args
        state = self.projects[proj]
        if isinstance(state, tuple):
            n = self.flagged(*state[1:])
            if n is None:
                return 9, {"ok": False, "error": {"code": "crash"}}
            return 0, {"ok": True, "result": {"report": {"pairs": [{"verdict": "flagged"}] * n + [{"verdict": "clear"}]}}}
        thresholds = [{"representation": "interval", "whole": 0.5, "span": 0.5},
                      {"representation": "onset", "whole": 0.5, "span": None}]
        name, first = proj.rsplit("/", 1)[-1], state[0]
        pairs = [{"a": first, "b": t, "verdict": "clear",
                  "whole": [{"representation": "interval", "resemblance": 0.5 * self.score(name, t)},
                            {"representation": "onset", "resemblance": 0.0}],
                  "span_max": {"interval": None, "onset": 1.0},
                  "reference": {"a_vs_b": {"outcome": "flagged" if self.score(name, t) >= 1.5 else "clear"},
                                "b_vs_a": {"outcome": "clear"}}}
                 for t in state[1:]]
        nm = [t for t in state if (name, t) in self.unmeasured]
        return 0, {"ok": True, "result": {"outcome": "clear", "report": {"thresholds": thresholds, "pairs": pairs,
                                                                         "not_measured": nm}}}


def reuse_pairs(folds, fold_scores):
    """100 intended-reuse pairs per fold between fold songs (never related) plus 20 unrelated; fold_scores[f][j] is
    the score of reuse pair j of fold f."""
    out = []
    for f, songs in folds.items():
        cand = [(a, b) for i, a in enumerate(songs) for b in songs[i + 1:]
                if tuple(sorted((a, b))) not in (("main-02", "main-03"), ("main-13", "main-15"))]
        for j in range(100):
            a, b = cand[j % len(cand)]  # 66 distinct pairs per fold: some pairs repeat with other ids
            out.append({"id": f"reuse-{f}-{j:03d}", "kind": "reuse", "album": "tests/fixtures/r6/album-reuse/bible.json",
                        "a": f"tests/fixtures/r6/album-reuse/{a}.reuse.mgl", "b": f"tests/fixtures/r6/album-reuse/{b}.reuse.mgl",
                        "score": fold_scores[f][j]})
        for j in range(10):
            a, b = cand[(100 + j) % len(cand)]
            out.append({"id": f"unrel-{f}-{j:03d}", "kind": "unrelated", "album": "tests/fixtures/r6/album-reuse/none.json",
                        "a": f"tests/fixtures/r6/main/songs/{a}.mgl", "b": f"tests/fixtures/r6/main/songs/{b}.mgl",
                        "score": 0.0})
    # the related-by-construction pair is listed in the fixture and must be skipped
    out.append({"id": "reuse-related", "kind": "reuse", "album": "x.json", "a": "tests/fixtures/r6/album-reuse/main-02.reuse.mgl",
                "b": "tests/fixtures/r6/album-reuse/main-03.reuse.mgl", "score": 9.0})
    return out


def scorer(pos, reuse):
    """pos(song, cid) for positive copies; reuse pairs by fixture id."""
    by_id = {g["id"]: g["score"] for g in reuse}

    def score(name, track):
        if name in by_id:
            return by_id[name]
        return pos(name, track)
    return score


def run(mod, pos, fold_scores=None, **kw):
    tmp = Path(tempfile.mkdtemp(prefix="r6_e32_"))
    try:
        folds = mod.folds()
        fs = fold_scores or {f: [j / 100 for j in range(100)] for f in folds}
        reuse = reuse_pairs(folds, fs)
        if kw.pop("no_fixture", False):
            reuse = None
        if kw.pop("only_fold_a", False):
            reuse = [g for g in reuse if "-B-" not in g["id"]]
        sim = Sim(tmp, scorer(pos, reuse or []), reuse=reuse, **kw)
        sim.out_dir = tmp / "out"
        res = mod.analyze(sim)
        text = json.dumps(res, default=str)
        return res, sim, str(tmp) not in text
    finally:
        shutil.rmtree(tmp)


def close(a, b, tol=1e-9):
    return a is not None and b is not None and abs(a - b) <= tol


def main() -> int:
    fails, count = [], 0

    def expect(cond, what):
        nonlocal count
        count += 1
        if not cond:
            fails.append(what)
            print("FAIL:", what)

    mod = load(ANALYSIS, "e32_analysis")
    mod.RESAMPLES = 200
    e04 = load(E04, "e04_analysis")
    entries, idx = freeze.load(REPO)
    entry = entries["E32"]
    reg = json.loads((REPO / "scripts/experiments/multiplicity_registry.json").read_text(encoding="utf-8"))
    frozen = freeze.read_frozen(REPO)

    # T001: frozen entry and registry keys
    expect(len(entry.sha256) == 64 and idx.get("E32") == entry.sha256 == frozen["entries"]["E32"],
           "E32 entry hash = Index = frozen")
    expect(reg["entries"]["E32"]["keys"] == ["E32.primary"] and reg["entries"]["E32"]["family"] == "C18-R4",
           "registry: E32.primary, family C18-R4")
    # T004: E04 folds
    e04f = e04.folds()
    expect(mod.folds() == {"A": e04f["calibration"], "B": e04f["test"]}, "E32 folds equal the E04 folds")
    expect(mod.TYPES == TYPES and mod.PLANT_SEEDS == [20261203, 20261204] and mod.MU == 0.8 and mod.D_MDE == 0.52,
           "pinned types, seeds, mu and MDE")
    folds = mod.folds()
    fold_of = {s: f for f, ss in folds.items() for s in ss}
    a3 = folds["A"][:3]

    # ---------------------------------------------------------------- US2: route refusal (T005)
    drops = [(("auto album", None), "auto album"), (("auto album", "guard"), "auto album --guard"),
             (("album add-track", "song"), "album add-track --song"), (("album create", None), "album create"),
             (("album duplicates", None), "album duplicates"), (("lab plant", None), "lab plant")]
    drops += [(("enum", t), f"lab plant --transform {t}") for t in TYPES]
    for drop, name in drops:
        res, sim, _ = run(mod, lambda s, c: 2.0, cat=catalog(drop))
        expect(res["outcome"] == "not_run" and res["reason"].startswith("route_missing:") and name in res["reason"],
               f"refusal names {name}: {res.get('reason')}")
        expect(sim.calls == [["--help"]], f"no call after the catalog when {name} is missing")
    res, sim, _ = run(mod, lambda s, c: 2.0, no_fixture=True)
    expect(res["outcome"] == "not_run" and "fixture tests/fixtures/r6/album-reuse/pairs.json" in res["reason"]
           and sim.calls == [["--help"]], f"missing reuse fixture refuses: {res.get('reason')}")

    # ---------------------------------------------------------------- US1: support (T007-T010)
    def pos_support(song, cid):
        if cid == "re-rhythm-20261204":
            return 0.5
        if song in a3 and cid == "inner-voice-20261204":
            return 0.5
        return 2.0
    res, sim, no_paths = run(mod, pos_support)
    pb = res.get("primary", {})
    expect(res["outcome"] == "support", f"support case: {res.get('outcome')} {res.get('reason')}")
    expect(pb.get("thresholds") == {"A": 0.95, "B": 0.95}, f"k = 0.95 on both folds (5/100 reuse at >= 0.95): {pb.get('thresholds')}")
    vals = [0.8 if s in a3 else 0.9 for s in sorted(fold_of)]
    m = sum(vals) / 24
    sd = math.sqrt(sum((v - m) ** 2 for v in vals) / 23)
    t = (m - 0.8) / (sd / math.sqrt(24))
    expect(close(pb.get("estimate"), 0.8875) and close(m, 0.8875), f"mean per-song recall 0.8875: {pb.get('estimate')}")
    expect(close(pb.get("p_raw"), stats.t_sf(t, 23)), f"one-sided t p: {pb.get('p_raw')} vs {stats.t_sf(t, 23)}")
    expect(close(pb.get("mde"), 0.52 * sd), "MDE = 0.52 x per-song SD")
    lo, hi = pb.get("interval") or [None, None]
    expect(lo is not None and close((lo + hi) / 2, m) and lo < 0.8875 < hi, f"t interval around the mean: {pb.get('interval')}")
    ff = res["secondary"]["false_flag_reuse"]
    expect(ff["k"] == 10 and ff["n"] == 200 and close(ff["wilson"][1], stats.wilson(10, 200)[1])
           and ff["wilson"][1] <= 0.1, f"false flags 10/200, Wilson upper <= 0.1: {ff}")
    rbt = res["secondary"]["recall_by_type"]
    expect(rbt["re_rhythm"]["k"] == 24 and rbt["re_rhythm"]["n"] == 48 and rbt["inner_voice"]["k"] == 45
           and rbt["exact"]["k"] == 48, f"recall by type: {rbt}")
    sec = {s["id"]: s for s in res.get("secondaries", [])}
    st = stats.sign_test([v - 0.8 for v in vals])
    expect(close(sec["E32.secondary.sign_test_recall_above_0_8"]["p_raw"], st["p_greater"]), "sign test reported")
    mc = sec.get("E32.secondary.mcnemar_guard_vs_reference")
    expect(mc and mc["n"] == 240 and close(mc["p_raw"], 1.0), f"reference flags the same copies (score >= 1.5): {mc}")
    expect("not_estimable" == res["secondary"]["fingerprint_detector"]["status"], "fingerprint absent -> not_estimable")
    expect(oracle_runner.load().validate(res, entry, reg) == [], f"runner validation: {oracle_runner.load().validate(res, entry, reg)}")
    expect(no_paths, "no temporary absolute path in the result (FR-013)")
    expect(not any("reuse-related" in str(c) for c in sim.calls), "related-by-construction pair never used (FR-009)")
    auc = res["secondary"]["rt_c18_1"]
    expect(auc["upheld"] is False and auc["auc_near_duplicate_vs_shared_bible"] > 0.6, f"RT-C18-1 AUC: {auc}")
    plants = [c for c in sim.calls if c[:2] == ["lab", "plant"]]
    expect(len(plants) == 240, f"240 plants (24 x 5 x 2): {len(plants)}")

    # fold isolation (US1 scenario 4): changing fold B's reuse scores leaves fold A's k unchanged
    fs = {"A": [j / 100 for j in range(100)], "B": [j / 200 for j in range(100)]}
    res2, _, _ = run(mod, pos_support, fold_scores=fs)
    expect(res2["primary"]["thresholds"]["A"] == 0.95 and res2["primary"]["thresholds"]["B"] == 95 / 200,
           f"k_A from fold A only; k_B = 0.475 (5/100 at >= 0.475): {res2['primary']['thresholds']}")

    # ---------------------------------------------------------------- null, contrary, not_estimable
    res, _, _ = run(mod, lambda s, c: 0.5 if c in ("re-rhythm-20261204", "inner-voice-20261204") else 2.0)
    expect(res["outcome"] == "null" and res["primary"]["p_raw"] == 1.0 and "limit p" in res["primary"]["note"],
           f"all recalls 0.8: null with limit p 1: {res.get('outcome')}")
    res, _, _ = run(mod, lambda s, c: 0.1 if c.startswith("section-transplant") else 2.0)
    expect(res["outcome"] == "contrary" and "section_transplant" in res["reason"], f"type missed -> contrary: {res.get('reason')}")
    fs = {"A": [0.99] * 25 + [0.0] * 75, "B": [j / 100 for j in range(100)]}
    res, _, _ = run(mod, pos_support, fold_scores=fs)
    expect(res["outcome"] == "contrary" and "false-flag" in res["reason"]
           and res["secondary"]["false_flag_reuse"]["k"] == 25, f"false-flag 25/200 -> contrary: {res.get('reason')}")
    res, _, _ = run(mod, pos_support, only_fold_a=True)
    expect(res["outcome"] == "not_estimable" and "fold B" in res["reason"] and res["coverage"],
           f"no reuse pairs in fold B -> not_estimable: {res.get('reason')}")
    expect(oracle_runner.load().validate(res, entry, reg) == [], "not_estimable passes validation")

    # ---------------------------------------------------------------- technical exclusions (FR-008)
    lost = folds["B"][0]
    crash = {(folds["A"][5], "transpose", 20261203)}
    refuse = {(lost, t, s) for t in TYPES for s in (20261203, 20261204)}
    res, sim, _ = run(mod, pos_support, crash=crash, refuse=refuse, unmeasured={(folds["A"][6], "exact-20261203")})
    units = [u for u, _ in sim.excluded]
    expect(f"{folds['A'][5]}|transpose|20261203" in units and any(r == "timeout" for _, r in sim.excluded),
           "a crashed plant is excluded as timeout and listed")
    expect(res["primary"]["n"] == 23 and lost in res["secondary"]["songs_without_positives"],
           f"a song with every plant refused leaves the primary: n={res['primary'].get('n')}")
    expect(any(e["reason"] == "pair not measured by the guard" for e in res["secondary"]["excluded"]),
           "an unmeasured pair is excluded, not scored")

    # ---------------------------------------------------------------- US3: part 2 (T013)
    off, on = {"b01": 3, "b02": 2, "b03": 4, "b04": 1}, {"b01": 1, "b02": 0, "b03": 2, "b04": 1}

    def flagged(brief, guard, seed):
        if brief == "b04" and guard == "on" and seed == 20261205:
            return None  # a failed album run (excluded)
        return (on if guard == "on" else off)[brief]
    res, sim, _ = run(mod, pos_support, flagged=flagged)
    alb = res["secondary"]["album_loop"]
    s2 = {s["id"]: s for s in res["secondaries"]}["E32.secondary.album_dup_guard_on_vs_off"]
    w = stats.wilcoxon_signed_rank([-2.0, -2.0, -2.0, 0.0])
    expect(alb["paired_briefs"] == 4 and alb["excluded_runs"] == 1, f"4 paired briefs, 1 excluded run: {alb}")
    expect(close(s2["estimate"], -2.0) and close(s2["p_raw"], w["p_two_sided"]), f"HL -2, Wilcoxon p: {s2}")
    autos = [c for c in sim.calls if c[:2] == ["auto", "album"]]
    expect(len(autos) == 24 and all("--guard" in c and "--provider" in c and c[c.index("--provider") + 1] == "offline"
                                    for c in autos), "24 album-loop runs (4 x 2 x 3), offline provider, guard named")

    # ---------------------------------------------------------------- chore C35: declared raw-table reason
    # The reason is a module constant the runner copies into manifest.json raw_tables; result.json must not move. The
    # same analysis with the declaration removed (the pre-C35 file) gives byte-identical result.json bytes (the
    # runner's write_json form) for the support and not_estimable cases.
    why = getattr(mod, "RAW_TABLE_NOT_REPRESENTABLE", None)
    expect(isinstance(why, str) and "not a signed paired difference" in why, f"C35 reason declared: {why!r}")
    tmpd = Path(tempfile.mkdtemp(prefix="r6_e32_c35_"))
    try:
        text = ANALYSIS.read_text(encoding="utf-8")
        start = text.index("RAW_TABLE_NOT_REPRESENTABLE = (")
        stripped = text[:start] + text[text.index(")\n", start) + 2:]
        (tmpd / "analysis.py").write_text(stripped, encoding="utf-8")
        old = load(tmpd / "analysis.py", "e32_pre_c35")
        old.RESAMPLES = 200
        expect(not hasattr(old, "RAW_TABLE_NOT_REPRESENTABLE"), "C35 the stripped copy has no declaration")

        def result_bytes(m, **kw):
            res, _, _ = run(m, pos_support, **kw)
            return (json.dumps(res, indent=2, sort_keys=True, allow_nan=False) + "\n").encode("utf-8")
        for kw in ({}, {"only_fold_a": True}):
            expect(result_bytes(mod, **kw) == result_bytes(old, **kw), f"C35 result.json byte-identical {kw or 'support'}")
        ns = SimpleNamespace(out_dir=tmpd, raw_not_representable=why)
        expect(oracle_runner.load().Run.raw_tables(ns) == {"not_representable": why}, "C35 manifest raw_tables carries the reason")
    finally:
        shutil.rmtree(tmpd)

    if fails:
        print(f"r6_e32: FAILED ({len(fails)} of {count} checks)")
        return 1
    print(f"r6_e32: OK ({count} checks)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
