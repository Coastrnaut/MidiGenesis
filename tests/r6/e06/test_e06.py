"""research.r6_e06 (MG-775, R6-031): the E06 edit-contract experiment. analyze() runs on a simulated studio CLI and
MCP host over a toy four-track song (planted cases: all commit, a fifth of the adjacent proposals refused by the lock
check, a lost concurrent change, a refused disjoint proposal, a missing command, a crash and a tampered case set);
then the registered entry runs through the repository's runner on a planted root with the slot's binaries, bounded
to four pairs (a dry run, never of record). Inputs of the dry run: tests/fixtures/r6/main/songs/main-01.mgl and
main-02.mgl only (named in every log line of the planted run). Offline only."""
import ast
import copy
import importlib.util
import json
import os
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
import entry_plant as EP  # noqa: E402
import freeze  # noqa: E402  (scripts/experiments, put on sys.path by entry_plant)

ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e06" / "analysis.py"
SONGS = "tests/fixtures/r6/main/songs"
BAR = 1920


def load():
    sys.path.insert(0, str(ANALYSIS.parent.parent))  # stats.py beside the analysis folder, as the runner does
    spec = importlib.util.spec_from_file_location("e06_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def toy_song():
    """16 bars of 4/4 at ppq 480: drums, bass, piano (harmony) and lead, one note per beat; a C chord per bar."""
    tracks, nid = [], 1
    for tid, role, pitch in ((1, "drums", 36), (2, "bass", 36), (3, "piano", 60), (4, "lead", 72)):
        notes = []
        for beat in range(64):
            notes.append([nid, beat * 480, 400, pitch + beat % 3, 80, 0, False, ""])
            nid += 1
        tracks.append({"id": tid, "role": role, "name": role.upper(), "locked": False, "notes": notes})
    chords = [{"start": b * BAR, "duration": BAR, "pitchClasses": [0, 4, 7], "root": 0} for b in range(16)]
    return {"time": {"ppq": 480, "meters": [{"bar": 0, "numerator": 4, "denominator": 4}]}, "tracks": tracks,
            "chords": chords}


class Sim:
    """A simulated studio CLI and MCP host keeping one song per workspace path, with region locks."""

    def __init__(self, tmp, mode="ok", catalog=("info", "snapshot", "lock add", "lock remove", "edit apply"),
                 crash_case=None):
        self.root, self.out_dir = tmp, tmp / "out"
        self.out_dir.mkdir()
        (tmp / SONGS).mkdir(parents=True)
        for n in range(1, 25):
            (tmp / SONGS / f"main-{n:02d}.mgl").write_text("// toy\n", encoding="utf-8")
        self.bin_dirs = {"release": tmp}
        self.mode, self.catalog, self.crash_case = mode, catalog, crash_case
        self.ws, self.calls, self.excluded, self.mcp_calls = {}, [], [], []
        self.commits = 0

    def check(self, *a):
        pass

    def exclude(self, unit, reason):
        self.excluded.append((unit, reason))

    def workspace_import(self, config, source, into, seed):
        self.ws[str(into)] = {"song": toy_song(), "locks": [], "rev": 1, "first": None}
        Path(into).mkdir(parents=True, exist_ok=True)
        return 0, {"ok": True}

    # ---- song rules
    @staticmethod
    def locked(w, tid, n):
        return any(tid == lk["track"] and n[1] < lk["hi"] and n[1] + max(n[2], 1) > lk["lo"] for lk in w["locks"])

    def commit(self, w, new_song, case_tag):
        """Lock check, planted refusals and losses; returns None or an error code."""
        old = {n[0]: (t["id"], n) for t in w["song"]["tracks"] for n in t["notes"]}
        changed = [(tid, n) for t in new_song["tracks"] for n in t["notes"] for tid in (t["id"],)
                   if old[n[0]][1][:5] != n[:5]]
        if any(self.locked(w, old[n[0]][0], old[n[0]][1]) or self.locked(w, tid, n) for tid, n in changed):
            return "ws.service.locked"
        case_no = int(case_tag.split("-")[1]) if case_tag.startswith("E06-") and "-concurrent" not in case_tag else None
        if case_no is not None and self.mode == "fifth" and w["cond"] == "adjacent" and case_no % 5 == 0:
            return "ws.service.locked"
        if case_no is not None and self.mode == "disjoint" and w["cond"] == "disjoint" and case_no % 1000 == self.first_disjoint:
            return "ws.service.out_of_scope"
        prev = copy.deepcopy(w["song"])
        w["song"] = new_song
        w["rev"] += 1
        if case_no is not None and self.mode == "lose" and w["first"] is not None:
            nid, field_vals = w["first"]  # the concurrent change is silently lost
            for t in w["song"]["tracks"]:
                for n in t["notes"]:
                    if n[0] == nid:
                        n[:5] = field_vals
        if case_no is None and "-concurrent" in case_tag:
            for (tid, n) in changed[:1]:
                w["first"] = (n[0], next(x for t in prev["tracks"] for x in t["notes"] if x[0] == n[0])[:5])
        return None

    # ---- studio CLI
    def studio(self, config, program, args, request=None, timeout=300):
        assert program == "midigenesis_ws" and config == "release"
        self.calls.append(list(args))
        if args == ["--help"]:
            return 0, {"ok": True, "result": {"commands": [{"id": c} for c in self.catalog]}}
        opts = {args[i]: args[i + 1] for i in range(len(args) - 1) if str(args[i]).startswith("--")}
        w = self.ws[opts["--project"]]
        if args[0] == "info":
            return 0, {"ok": True, "result": {"head": {"revision": f"rev-{w['rev']}"}}}
        if args[0] == "snapshot":
            Path(opts["--out"]).write_text(json.dumps(w["song"]), encoding="utf-8")
            return 0, {"ok": True, "result": {}}
        if opts.get("--base-revision") != f"rev-{w['rev']}":
            return 7, {"ok": False, "error": {"code": "ws.service.stale"}}
        if args[:2] == ["lock", "add"]:
            a, b = int(opts["--start-bar"]), int(opts["--end-bar"])
            case = opts["--reason"].split()[1]
            w["cond"] = self.case_cond[case]
            if self.crash_case == case:
                return 3221225477, None
            w["locks"].append({"id": f"rl{len(w['locks']) + 1}", "track": int(opts["--tracks"]), "lo": a * BAR,
                               "hi": b * BAR})
            w["rev"] += 1
            return 0, {"ok": True, "result": {"lock": f"region lock {w['locks'][-1]['id']}: bars"}}
        if args[:2] == ["lock", "remove"]:
            assert "--allow-lock-override" in args
            w["locks"] = [lk for lk in w["locks"] if lk["id"] != opts["--lock"]]
            w["rev"] += 1
            return 0, {"ok": True, "result": {}}
        if args[:2] == ["edit", "apply"]:
            ops = json.loads(Path(opts["--ops"]).read_text(encoding="utf-8"))
            song = copy.deepcopy(w["song"])
            idx = {"duration": 2, "pitch": 3, "velocity": 4}
            for op in ops:
                for t in song["tracks"]:
                    for n in t["notes"]:
                        if n[0] == op["note"]:
                            for f, i in idx.items():
                                if f in op:
                                    n[i] = op[f]
            err = self.commit(w, song, Path(opts["--ops"]).stem[4:])
            return (7, {"ok": False, "error": {"code": err}}) if err else (0, {"ok": True, "result": {}})
        raise AssertionError(args)

    # ---- MCP host
    def mcp(self, config, workspace, calls, grants=("--grant-propose", "--grant-merge", "main"), timeout=300):
        w = self.ws[str(workspace)]
        out = []
        for tool, a in calls:
            self.mcp_calls.append(tool)
            if tool == "song.read":
                out.append({"ok": True, "data": {"revision_token": f"rev-{w['rev']}",
                                                 "score": json.dumps(w["song"])}, "error_code": None, "text": ""})
            elif tool == "song.propose":
                w["cand"] = (json.loads(a["score"]), a["reason"].split()[1], a["base_revision"])
                out.append({"ok": True, "data": {"candidate_revision": "c", "candidate_hash": "h"},
                            "error_code": None, "text": ""})
            elif tool == "song.promote":
                song, tag, base = w["cand"]
                if not a["apply"]:
                    out.append({"ok": True, "data": {"applied": False, "conflicts": []}, "error_code": None, "text": ""})
                    continue
                err = "ws.service.stale" if base != f"rev-{w['rev']}" else self.commit(w, song, tag)
                out.append({"ok": err is None, "data": {"applied": True, "semantic": []} if err is None else None,
                            "error_code": err, "text": f"{err}: refused" if err else ""})
        return 0, out


SMALL = [("adjacent", "on", 10), ("adjacent", "off", 4), ("disjoint", "on", 4), ("overlapping", "on", 2),
         ("rt_c07_2", "off", 2)]


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r6_e06")
    mod = load()
    frozen = json.loads((ANALYSIS.parent / "cases.json").read_text(encoding="utf-8"))
    c.expect(frozen == mod.make_cases(), "cases.json is the frozen output of make_cases()")
    count = {}
    for x in frozen["cases"]:
        count[(x["condition"], x["locks"], x["principal"])] = count.get((x["condition"], x["locks"], x["principal"]), 0) + 1
    c.expect(len(frozen["cases"]) == 990 and count[("adjacent", "on", "cli")] == 150 and
             count[("adjacent", "on", "mcp")] == 150 and count[("adjacent", "off", "mcp")] == 150 and
             count[("disjoint", "on", "cli")] == 150 and count[("overlapping", "on", "mcp")] == 30 and
             count[("rt_c07_2", "off", "cli")] == 15, f"frozen sizes 990 pairs: {count}")
    c.expect(mod.P0 == 0.10 and mod.SEED == 20261203, "p0 0.10 and seed 20261203")
    c.expect(all(x["expected"] == ("refuse" if x["condition"] == "overlapping" else "commit") for x in frozen["cases"]),
             "expected decision fixed per case")
    c.expect(mod.refusal_class("ws.merge.conflicts/plan_not_merged") == "other" and
             mod.refusal_class("ws.merge.conflicts/locked") == "lock_scope" and
             mod.refusal_class("ws.merge.conflicts") == "lock_scope" and mod.refusal_class("ws.service.stale") == "stale",
             "refusal classes (conflict reasons, stale apart)")

    full_sizes = list(mod.SIZES)
    mod.SIZES = [(cond, lk, per, kinds, exp) for (cond, lk, per), (_, _, _, kinds, exp) in zip(SMALL, full_sizes)]

    def run(**kw):
        with tempfile.TemporaryDirectory() as td:
            tmp = Path(td)
            cases = tmp / "cases.json"
            cases.write_text(json.dumps(mod.make_cases()), encoding="utf-8")
            mod.CASES = cases
            if kw.pop("tamper", False):
                d = mod.make_cases()
                d["cases"][0]["kind"] = "after_pitch" if d["cases"][0]["kind"] != "after_pitch" else "before_velocity"
                cases.write_text(json.dumps(d), encoding="utf-8")
            sim = Sim(tmp, **kw)
            sim.case_cond = {x["case"]: x["condition"] for x in mod.make_cases()["cases"]}
            sim.first_disjoint = min(int(x["case"][4:]) for x in mod.make_cases()["cases"] if x["condition"] == "disjoint")
            res = mod.analyze(sim)
            cr = sim.out_dir / "cases-result.json"
            return res, sim, (json.loads(cr.read_text(encoding="utf-8")) if cr.is_file() else None)

    res, sim, rows = run()
    pr = res.get("primary", {})
    c.expect(res["outcome"] in ("support", "null") and pr.get("estimate") == 0 and pr.get("n") == 20 and
             len(pr.get("interval", [])) == 2 and isinstance(pr.get("p_raw"), float),
             f"US1-1 all commit -> rate 0 with interval and raw p: {res.get('outcome')} {pr}")
    c.expect(res["outcome"] == "null" and "not distinguished" in res.get("reason", ""),
             "US1-1 at n = 20 a zero rate is not distinguished from 0.10 (one-sided p 0.12): null")
    c.expect(pr.get("per_principal") == {"cli": 10, "mcp": 10}, "primary pools both principals")
    sec = res["secondary"]
    c.expect(sec["overlapping_refused"]["k"] == 4 and not sec["overlapping_refused"]["lock_leaks"],
             "US3 overlapping proposals refused by the lock")
    c.expect(sec["lost_accepted_changes"]["count"] == 0 and sec["disjoint_check"]["k"] == 0, "US2 no loss, no disjoint refusal")
    c.expect(sec["rt_c07_2_commit_share"]["k"] == 4, "US3 RT-C07-2 commits counted")
    ids = [s["id"] for s in res["secondaries"]]
    c.expect(ids[:3] == ["E06.secondary.locks_off", "E06.secondary.cli", "E06.secondary.mcp"] and
             all("p_raw" in s for s in res["secondaries"]), f"US3 secondaries with ids and raw p: {ids}")
    c.expect(not any("holm" in k or "adjust" in k for s in res["secondaries"] for k in s), "no adjusted value recorded")
    c.expect(rows and len(rows) == 44 and all(r["status"] == "observed" for r in rows), "cases-result.json, every pair observed")
    c.expect("song.propose" in sim.mcp_calls and sim.mcp_calls.count("song.promote") >= 2,
             "MCP principal: read, propose, promote preview and apply")
    c.expect(any(x[:2] == ["lock", "remove"] for x in sim.calls), "locks-off pairs add and remove the lock")

    mod.SIZES = [(cond, lk, per * 20 if cond == "adjacent" and lk == "on" else per, kinds, exp)
                 for (cond, lk, per, kinds, exp) in mod.SIZES]
    res, _, _ = run()
    c.expect(res["outcome"] == "support" and res["primary"]["p_raw"] < 0.05 and res["primary"]["n"] == 400,
             f"US1-1 all commit at n = 400 -> support: {res.get('outcome')} {res['primary'].get('p_raw')}")
    res, _, _ = run(mode="fifth")
    c.expect(res["outcome"] == "contrary" and res["primary"]["estimate"] >= 0.1 and "adjacent" in res["reason"],
             f"US1-2 a fifth refused -> contrary: {res.get('outcome')} {res.get('primary', {}).get('estimate')}")
    mod.SIZES = [(cond, lk, 10 if cond == "adjacent" and lk == "on" else per, kinds, exp)
                 for (cond, lk, per, kinds, exp) in mod.SIZES]
    res, _, _ = run(mode="lose")
    c.expect(res["outcome"] == "contrary" and res["secondary"]["lost_accepted_changes"]["count"] > 0 and
             "lost" in res["reason"], f"US2-1 lost concurrent change -> contrary: {res.get('reason')}")
    res, _, _ = run(mode="disjoint")
    c.expect(res["outcome"] == "contrary" and res["secondary"]["disjoint_check"]["k"] == 1,
             f"US2-2 disjoint refusal -> contrary: {res.get('reason')}")
    res, sim, _ = run(catalog=("info", "snapshot"))
    c.expect(res["outcome"] == "not_estimable" and len(sim.calls) == 1 and res["coverage"],
             "US1-3 missing commands -> not_estimable after the catalog only")
    res, sim, rows = run(crash_case="E06-0003")
    c.expect(len(sim.excluded) == 1 and any(r["status"].startswith("excluded") for r in rows) and
             res["outcome"] != "not_estimable" and res["primary"]["n"] == 19,
             f"crash excluded, listed and left out of n: {sim.excluded} {res.get('outcome')}")
    res, _, _ = run(tamper=True)
    c.expect(res["outcome"] == "not_estimable" and "differs" in res["reason"], "tampered cases.json -> not_estimable")
    mod.SIZES = full_sizes

    tree = ast.parse(ANALYSIS.read_text(encoding="utf-8"))
    names = {n.names[0].name for n in ast.walk(tree) if isinstance(n, (ast.Import, ast.ImportFrom)) and n.names} | \
            {n.module for n in ast.walk(tree) if isinstance(n, ast.ImportFrom)}
    c.expect(not names & {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"},
             f"no network or process module imported: {sorted(n for n in names if n)}")

    if not (a.dev_bin and (Path(a.dev_bin) / "midigenesis_ws_mcp.exe").is_file()):
        print("skip: the real-entry dry run needs midigenesis_ws and midigenesis_ws_mcp, which this build does not have")
        return c.done()
    bounded_dry_run(c, a.dev_bin)
    return c.done()


# The bounded dry run of the registered entry: four pairs (adjacent locks on, CLI and MCP; disjoint, CLI and MCP) on
# main-01 and main-02, bounded by editing the planted copy of the analysis (SIZES and the song list) and writing the
# matching planted cases.json; the frozen analysis and its run of record keep 990 pairs. Never of record.
BOUNDS = [('SONG_IDS = [f"main-{n:02d}" for n in range(1, 25)]', 'SONG_IDS = ["main-01", "main-02"]'),
          ('SIZES = [("adjacent", "on", 150,', 'SIZES = [("adjacent", "on", 1,'),
          ('         ("adjacent", "off", 150,', '         ("adjacent", "off", 0,'),
          ('         ("disjoint", "on", 150,', '         ("disjoint", "on", 1,'),
          ('         ("overlapping", "on", 30,', '         ("overlapping", "on", 0,'),
          ('         ("rt_c07_2", "off", 15,', '         ("rt_c07_2", "off", 0,')]


def bounded_dry_run(c, dev_bin):
    text = ANALYSIS.read_text(encoding="utf-8")
    for old, new in BOUNDS:
        c.expect(text.count(old) == 1, f"bounded dry run: the planted analysis has the line to bound: {old}")
        text = text.replace(old, new)
    ns = {"__file__": str(ANALYSIS)}
    exec(compile(text.replace("import stats\n", ""), "planted-e06", "exec"), ns)  # make_cases() of the bounded copy
    cases = json.dumps(ns["make_cases"](), indent=1, sort_keys=True) + "\n"
    files = {"scripts/experiments/e06/analysis.py": text, "scripts/experiments/e06/cases.json": cases}
    for b in ("main-01", "main-02"):
        files[f"{SONGS}/{b}.mgl"] = None
    # E06 is recorded in the repository's frozen.json before the MG-708 margin rule; recorded entries are never
    # re-judged, so the planted root records it the same way (as research.r6_e02 does). The planted validated-methods
    # list names the entry's two methods.
    files[freeze.FROZEN] = json.dumps({"schema": freeze.SCHEMA, "runner_version": freeze.RUNNER_VERSION,
                                       "entries": {"E06": freeze.read_frozen(EP.REPO)["entries"]["E06"]},
                                       "claim_table_rules": {"path": freeze.RULES, "sha256": None}})
    files["scripts/experiments/validated_methods.json"] = json.dumps(
        {"schema": "midigenesis.r6.validated_methods.v1",
         "methods": {m: {"status": "validated", "evidence": "planted for the dry run"} for m in ("exact_binomial", "wilson_ci")}})
    print("dry run inputs:", ", ".join(f"{SONGS}/{b}.mgl" for b in ("main-01", "main-02")))
    with EP.EntryRoot("E06", files) as p:
        r, res = p.run(dev_bin=dev_bin)
        rows = json.loads((p.out / "cases-result.json").read_text(encoding="utf-8")) if (p.out / "cases-result.json").is_file() else []
        c.expect(res is not None and res.get("outcome") in ("support", "null", "contrary") and
                 all(x["status"] == "observed" for x in rows) and len(rows) == 4,
                 f"bounded dry run: 4 pairs observed: {res and res.get('outcome')} {res and res.get('reason')} "
                 f"{[x['status'] for x in rows]} {r.stdout[-400:]} {r.stderr[-400:]}")
        c.expect(all(x["committed"] and x["concurrent_present"] and x["own_present"] and x["locked_intact"] for x in rows),
                 f"bounded dry run: adjacent and disjoint proposals commit, nothing lost, locks intact: {rows}")
        att = p.attempts()
        tools = [x["tool"] for x in att if x.get("kind") == "mcp"]
        c.expect("song.propose" in tools and "song.promote" in tools and
                 all(x.get("grants") == ["--grant-propose", "--grant-merge", "main"] for x in att if x.get("kind") == "mcp"),
                 f"bounded dry run: MCP calls logged with the launch grants: {tools}")
        c.expect(any(x.get("kind") == "call" and x["args"][:2] == ["lock", "add"] for x in att),
                 "bounded dry run: the person's lock step logged")


if __name__ == "__main__":
    sys.exit(main())
