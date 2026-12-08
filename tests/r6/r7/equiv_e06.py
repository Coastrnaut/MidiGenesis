"""research.r7_equiv_e06 (MG-931, Round 7 M9): the E06 step list plus `mg_evidence entry analyze --entry E06` against
the old analysis (the oracle export of scripts/experiments/e06 at the pre-migration revision, MG_R7_ORACLE).

Both sides run in this process through the repository runner's own Context, on the same planted root and run folder
path, one after the other (equiv_m6.py's Hook, run_side and refusal helpers). Studio, workspace-import and MCP host
calls go to a planted studio (P: the old test's toy song, region locks and planted refusals, losses, crashes,
timeouts and named merge conflicts) or to the slot's real binaries (S: development songs and synthetic plans under the
main-NN names on a planted root). The old side is bounded to the same cases as the new side's test-mode CASE_IDS by
its case loop only (never SIZES or cases.json). Compared: the result (exact, then `mg_evidence equiv compare --class
S`), cases.json and cases-result.json byte for byte, exclusions, technical failures, MCP attempt lines and the call log
(the new side's declared `lab lock-cases` call removed). Also: describe census, the source check of the step list,
condition 9 on real captures (tests/evidence/entries/m9/real, sha256 manifest), the pinned behaviours (lock-cases
equals cases.json, pair plans equal the old geometry, both principals, refusal classes), the MG-909 refusals, missing
required keys (exit 5) and overrides. Offline only, never registered, never the holdout.

`--planted-failure` plants one differing result field in the first comparison: the run must then fail
(research.r7_equiv_e06_failing_verdict, WILL_FAIL). `--capture` rewrites the real captures from an S run.
"""
import copy
import hashlib
import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import equiv_m6 as M6  # noqa: E402

EP, RX = M6.EP, M6.RX
REAL = EP.REPO / "tests" / "evidence" / "entries" / "m9" / "real"
E06 = "scripts/experiments/e06/analysis.py"
CASES_REL = "scripts/experiments/e06/cases.json"
NEEDED = ("info", "snapshot", "lock add", "lock remove", "edit apply")
BAR = 1920
BANNED = ("bar_ticks", "geometry", "windows", "lock_window", "concurrent_target", "case_changes", "rt_setup", "present",
          "locked_material", "lock_id_of", "refusal_class", "summarize", "rate", "false_refusal", "make_cases",
          "new_velocity", "note_change")
KEYS = {  # condition 9: the keys e06.cpp reads (required or optional), per real capture
    "help": [("result", "commands", 0, "id")],
    "info": [("result", "head", "revision")],
    "snapshot": [("result", "output", "sha256")],
    "song": [("time", "ppq"), ("time", "meters", 0, "bar"), ("time", "meters", 0, "numerator"),
             ("time", "meters", 0, "denominator"), ("tracks", 0, "id"), ("tracks", 0, "role"), ("tracks", 0, "notes"),
             ("chords", 0, "start"), ("chords", 0, "duration"), ("chords", 0, "pitchClasses")],
    "lock_add": [("result", "lock")],
    "edit_apply": [("ok",)],
    "edit_apply_refused": [("error", "code")],
    "mcp_read": [("answers", 0, "ok"), ("answers", 0, "data", "revision_token"), ("answers", 0, "data", "score")],
    "mcp_propose": [("answers", 0, "ok"), ("answers", 0, "data", "candidate_revision"),
                    ("answers", 0, "data", "candidate_hash")],
    # `semantic` is optional (old default []): src/workspace/merge_action.cpp:44-48 emits it for merges, never promote
    "mcp_promote": [("answers", 0, "ok"), ("answers", 1, "ok"), ("answers", 1, "data", "applied"),
                    ("answers", 0, "data", "conflicts")],
}
# P cases: every condition and both principals (E06-0001..0150 adjacent on cli, 0151..0300 on mcp, 0301..0600 off,
# 0601..0900 disjoint, 0901..0960 overlapping, 0961..0990 RT-C07-2)
P_IDS = ["E06-0001", "E06-0002", "E06-0005", "E06-0151", "E06-0152", "E06-0155", "E06-0301", "E06-0451", "E06-0601",
         "E06-0751", "E06-0901", "E06-0931", "E06-0961", "E06-0976"]
S_IDS = ["E06-0001", "E06-0151", "E06-0301", "E06-0451", "E06-0601", "E06-0751", "E06-0901", "E06-0976"]  # at most 8


def toy_song():
    """The old test's toy song: 16 bars of 4/4 at ppq 480, drums, bass, piano and lead, one note per beat."""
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


CODES = ("ws.merge.conflicts", "ws.service.stale", "ws.service.locked", "ws.other.refused")


class Sim:
    """A planted studio CLI and MCP host: one toy song per workspace, region locks, planted refusals and failures."""

    def __init__(self, cases, ids, mode="ok", catalog=NEEDED, crash=None, cases_doc=None):
        self.cases, self.mode, self.catalog, self.crash = cases, mode, catalog, crash or {}
        self.cases_doc = cases_doc or cases
        self.cond = {x["case"]: x["condition"] for x in cases["cases"]}
        self.first_disjoint = min((int(i[4:]) for i in ids if self.cond[i] == "disjoint"), default=None)
        self.ws = {}

    @staticmethod
    def locked(w, tid, n):
        return any(tid == lk["track"] and n[1] < lk["hi"] and n[1] + max(n[2], 1) > lk["lo"] for lk in w["locks"])

    def commit(self, w, new_song, tag):
        old = {n[0]: (t["id"], n) for t in w["song"]["tracks"] for n in t["notes"]}
        changed = [(t["id"], n) for t in new_song["tracks"] for n in t["notes"] if old[n[0]][1][:5] != n[:5]]
        if any(self.locked(w, old[n[0]][0], old[n[0]][1]) or self.locked(w, tid, n) for tid, n in changed):
            return "ws.service.locked"
        own = tag.startswith("E06-") and "-concurrent" not in tag
        no = int(tag.split("-")[1]) if own else None
        if own and self.mode == "fifth" and w["cond"] == "adjacent" and no % 5 == 0:
            return "ws.service.locked"
        if own and self.mode == "disjoint" and w["cond"] == "disjoint" and no == self.first_disjoint:
            return "ws.service.out_of_scope"
        if own and self.mode == "codes" and w["cond"] in ("adjacent", "disjoint"):
            return CODES[no % len(CODES)]
        prev = copy.deepcopy(w["song"])
        w["song"], w["rev"] = new_song, w["rev"] + 1
        if own and self.mode == "lose" and w["first"] is not None:
            nid, vals = w["first"]
            for t in w["song"]["tracks"]:
                for n in t["notes"]:
                    if n[0] == nid:
                        n[:5] = vals
        if not own and "-concurrent" in tag:
            for _, n in changed[:1]:
                w["first"] = (n[0], next(x for t in prev["tracks"] for x in t["notes"] if x[0] == n[0])[:5])
        return None

    def reply(self, kind, args, timeout):
        if kind == "import":
            into = args[args.index("--into") + 1]
            Path(into).mkdir(parents=True, exist_ok=True)
            self.ws[into] = {"song": toy_song(), "locks": [], "rev": 1, "first": None, "cond": None, "case": None}
            return (4, M6.env_err("studio.validation.mgl")) if self.crash.get("import") == into[-8:] else \
                (0, M6.env_ok({"project": into}))
        if args == ["--help"]:
            return 0, M6.help_env(self.catalog)
        if args[:2] == ["lab", "lock-cases"]:
            return 0, M6.env_ok({"schema": "mg.lock_cases/1", "mode": "e06", "count": len(self.cases_doc["cases"]),
                                 "cases_sha256": "0" * 64, "cases": self.cases_doc})
        opts = {args[i]: args[i + 1] for i in range(len(args) - 1) if str(args[i]).startswith("--")}
        w = self.ws[opts["--project"]]
        if args[0] == "info":
            return 0, M6.env_ok({"head": {"revision": f"rev-{w['rev']}"}})
        if args[0] == "snapshot":
            tag = Path(opts["--out"]).stem[5:]
            if self.crash.get("snapshot") == (w["case"], tag):
                return 3221225477, None
            data = json.dumps(w["song"]).encode("utf-8")
            Path(opts["--out"]).write_bytes(data)
            return 0, M6.env_ok({"output": {"format": "json", "bytes": len(data), "written": True,
                                            "sha256": hashlib.sha256(data).hexdigest()}})
        if opts.get("--base-revision") != f"rev-{w['rev']}":
            return 7, M6.env_err("ws.service.stale")
        if args[:2] == ["lock", "add"]:
            case = opts["--reason"].split()[1]
            w["cond"], w["case"] = self.cond[case], case
            if self.crash.get("lock") == case:
                return 3221225477, None
            w["locks"].append({"id": f"rl{len(w['locks']) + 1}", "track": int(opts["--tracks"]),
                               "lo": int(opts["--start-bar"]) * BAR, "hi": int(opts["--end-bar"]) * BAR})
            w["rev"] += 1
            return 0, M6.env_ok({"lock": f"region lock {w['locks'][-1]['id']}: bars"})
        if args[:2] == ["lock", "remove"]:
            w["locks"] = [lk for lk in w["locks"] if lk["id"] != opts["--lock"]]
            w["rev"] += 1
            return 0, M6.env_ok()
        if args[:2] == ["edit", "apply"]:
            ops = json.loads(Path(opts["--ops"]).read_text(encoding="utf-8"))
            song = copy.deepcopy(w["song"])
            for op in ops:
                for t in song["tracks"]:
                    for n in t["notes"]:
                        if n[0] == op["note"]:
                            for f, i in {"duration": 2, "pitch": 3, "velocity": 4}.items():
                                if f in op:
                                    n[i] = op[f]
            err = self.commit(w, song, Path(opts["--ops"]).stem[4:])
            return (7, M6.env_err(err)) if err else (0, M6.env_ok())
        raise AssertionError(args)

    def mcp(self, workspace, tool, a):
        w = self.ws[workspace]
        if tool == "song.read":
            # as the real host emits it: sorted keys, compact separators (tests/evidence/entries/m9/real/mcp_read.json)
            score = json.dumps(w["song"], sort_keys=True, separators=(",", ":"))
            return {"ok": True, "data": {"revision_token": f"rev-{w['rev']}", "score": score}}
        if tool == "song.propose":
            w["cand"] = (json.loads(a["score"]), a["reason"].split()[1], a["base_revision"])
            return {"ok": True, "data": {"candidate_revision": "c", "candidate_hash": "h"}}
        song, tag, base = w["cand"]
        no = int(tag.split("-")[1]) if tag.startswith("E06-") and "-concurrent" not in tag else None
        reasons = ["locked", "range"] if no is not None and no % 8 < 4 else ["plan_not_merged"]
        if not a["apply"]:
            conflicts = [{"reason": r} for r in reasons] if self.mode == "codes" else []
            return {"ok": True, "data": {"applied": False, "conflicts": conflicts, "semantic": []}}
        err = "ws.service.stale" if base != f"rev-{w['rev']}" else self.commit(w, song, tag)
        return {"ok": err is None, "data": {"applied": True, "semantic": ["s"] if no and no % 3 == 0 else []}
                if err is None else None, "error_code": err}


class Hook(M6.Hook):
    """equiv_m6's Hook plus the MCP host: one JSON-RPC answer line per tools/call, or a planted timeout."""

    def __init__(self, reply, sim=None):
        super().__init__(reply)
        self.sim = sim

    def run(self, cmd, input=None, capture_output=True, timeout=None, env=None, cwd=None, **kw):
        if Path(cmd[0]).stem != "midigenesis_ws_mcp" or self.sim is None:
            return super().run(cmd, input=input, capture_output=capture_output, timeout=timeout, env=env, cwd=cwd)
        ws = str(cmd[cmd.index("--workspace") + 1])
        lines = []
        for msg in map(json.loads, filter(None, input.decode("utf-8").splitlines())):
            if msg.get("method") != "tools/call":
                continue
            name, a = msg["params"]["name"], msg["params"]["arguments"]
            if self.sim.crash.get("mcp") == (self.sim.ws[ws]["case"], name):
                raise subprocess.TimeoutExpired(cmd, timeout)
            r = self.sim.mcp(ws, name, a)
            res = ({"content": [{"type": "text", "text": ""}], "structuredContent": r["data"], "isError": False}
                   if r["ok"] else {"content": [{"type": "text", "text": f"{r['error_code']}: refused"}], "isError": True})
            lines.append(json.dumps({"jsonrpc": "2.0", "id": msg["id"], "result": res}))
        return subprocess.CompletedProcess(cmd, 0, ("\n".join(lines) + "\n").encode("utf-8"), b"")


# ------------------------------------------------------------------------------------------------- the two sides
def bounded(c, oracle_text, root, ids):
    """The oracle with its case loop bounded to `ids` and CASES read from the planted root (load path only)."""
    return M6.bound(c, oracle_text, [
        ('CASES = Path(__file__).resolve().parent / "cases.json"', f'CASES = Path({str(root / CASES_REL)!r})'),
        ('        for case in frozen["cases"]:', f'        for case in [x for x in frozen["cases"] if x["case"] in {ids!r}]:')],
        "E06")


def make_root(work, ids, cases_text=None, songs=None):
    root = M6.make_root(work, "E06", songs or {}, overrides={"CASE_IDS": ids})
    p = root / CASES_REL
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_bytes(cases_text if cases_text is not None else (EP.REPO / CASES_REL).read_bytes())
    return root


def sides(c, dev_bin, oracle_text, oracle_path, root, work, ids, sim_factory):
    saved = M6.Hook
    out = {}
    try:
        for label in ("old", "new"):
            sim = sim_factory() if sim_factory else None
            M6.Hook = lambda reply, _s=sim: Hook(reply, _s)  # noqa: E731
            text = bounded(c, oracle_text, root, ids) if label == "old" else (EP.REPO / E06).read_text(encoding="utf-8")
            mod = M6.module(text, f"e06_{label}", oracle_path if label == "old" else EP.REPO / E06)
            out[label] = M6.run_side(dev_bin, "E06", mod, root, work, label, sim.reply if sim else None)
    finally:
        M6.Hook = saved
    return out["old"], out["new"]


def listing(side, drop_lock_cases):
    rows = RX.read_listing(side.out / RX.RECORDED_INDEX) if (side.out / RX.RECORDED_INDEX).is_file() else []
    return [x for x in rows if not (drop_lock_cases and x["argv"][2:4] == ["lab", "lock-cases"])]


def compare(c, dev_bin, label, old, new, recorded_bytes=True):
    if old.err or new.err:
        c.expect(bool(old.err) and bool(new.err), f"{label}: both sides raise: old {old.err} new {new.err}")
        return
    ro, rn = old.res, dict(new.res)
    c.expect("overrides" in rn and "overrides" not in ro, f"{label}: overrides in the new result only")
    rn.pop("overrides", None)
    if M6.PLANT["on"]:
        M6.PLANT["on"] = False
        rn = dict(rn, outcome="planted_difference")
        c.expect(ro == rn, f"{label}: result identical (planted failing verdict): {M6.first_difference(ro, rn)}")
        raise SystemExit(c.done())
    print(f"{label}: outcome {ro.get('outcome')}")
    c.expect(json.dumps(ro, sort_keys=True) == json.dumps(rn, sort_keys=True),
             f"{label}: result identical ({ro.get('outcome')} / {rn.get('outcome')}): {M6.first_difference(ro, rn)}")
    for side, res in (("old", ro), ("new", rn)):
        (d := old.folder.parent / f"cmp-{side}").mkdir(parents=True, exist_ok=True)
        (d / "result.json").write_text(json.dumps(res, sort_keys=True), encoding="utf-8")
    code, env = M6.tool(dev_bin, "equiv", "compare", old.folder.parent / "cmp-old", old.folder.parent / "cmp-new",
                        "--class", "S", "--exclude", "overrides")
    res = (env or {}).get("result") or {}
    c.expect(code == 0 and res.get("verdict") == "identical", f"{label}: equiv compare identical: exit {code} "
                                                              f"{json.dumps(res)[:400]}")
    for name in ("cases.json", "cases-result.json"):
        a, b = old.out / name, new.out / name
        c.expect(a.is_file() == b.is_file() and (not a.is_file() or a.read_bytes() == b.read_bytes()),
                 f"{label}: {name} byte-identical")
    for kind in ("exclusion", "technical_failure", "mcp"):
        drop = () if recorded_bytes or kind != "mcp" else ("answer_sha256",)  # S: real revisions differ per run
        a, b = ([{k: v for k, v in x.items() if k not in drop} for x in s.attempts(kind)] for s in (old, new))
        c.expect(a == b, f"{label}: same {kind} records ({len(a)}): {[x for x in a if x not in b][:2]} "
                         f"{[x for x in b if x not in a][:2]}")
    lo, ln = listing(old, False), listing(new, True)
    if not recorded_bytes:  # S: real workspace revision ids are fresh per run, so --base-revision values are blanked
        lo, ln = ([dict(x, argv=[("<rev>" if i and x["argv"][i - 1] == "--base-revision" else v)
                                 for i, v in enumerate(x["argv"])]) for x in rows] for rows in (lo, ln))
    c.expect(RX.call_log_difference(lo, ln) is None and [x["exit"] for x in lo] == [x["exit"] for x in ln],
             f"{label}: call log identical apart from the declared lab lock-cases call ({len(lo)} calls): "
             f"{RX.call_log_difference(lo, ln)}")
    c.expect(len(listing(new, False)) == len(ln) + 1 and listing(new, False)[0]["argv"][2:4] == ["lab", "lock-cases"],
             f"{label}: the new side's only extra call is the first, lab lock-cases")
    if recorded_bytes:
        def first_diff(a, b):
            i = next((k for k in range(min(len(a), len(b))) if a[k] != b[k]), min(len(a), len(b)))
            return a[max(0, i - 60):i + 60], b[max(0, i - 60):i + 60]
        diff = [(x["call"], x["argv"][2:], *first_diff((old.out / x["path"]).read_bytes(), (new.out / y["path"]).read_bytes()))
                for x, y in zip(lo, ln) if (old.out / x["path"]).read_bytes() != (new.out / y["path"]).read_bytes()]
        c.expect(not diff, f"{label}: recorded replies identical ({len(diff)} differ; first {diff[:1]})")


# --------------------------------------------------------------------------------------------------- P scenarios
def p_cases(c, dev_bin, oracle_text, oracle_path, work):
    cases = json.loads((EP.REPO / CASES_REL).read_text(encoding="utf-8"))
    adj = [f"E06-{n:04d}" for n in list(range(1, 16)) + list(range(151, 166))]  # 30 adjacent locks-on pairs
    scenarios = [
        ("all-commit", P_IDS, {}),
        ("all-commit-n30", adj, {}),
        ("fifth-refused", adj, {"mode": "fifth"}),
        ("lost-concurrent", P_IDS, {"mode": "lose"}),
        ("disjoint-refused", P_IDS, {"mode": "disjoint"}),
        ("refusal-codes", P_IDS, {"mode": "codes"}),
        ("missing-command", P_IDS, {"catalog": ("info", "snapshot")}),
        ("lock-crash", P_IDS, {"crash": {"lock": "E06-0002"}}),
        ("snapshot-crash", P_IDS, {"crash": {"snapshot": ("E06-0151", "pre")}}),
        ("mcp-timeout", P_IDS, {"crash": {"mcp": ("E06-0151", "song.promote")}}),
        ("import-refused", P_IDS, {"crash": {"import": "E06-0301"}}),
        ("tampered", P_IDS, {"tamper": True}),
    ]
    first = None
    for name, ids, kw in scenarios:
        w = work / name
        tamper = kw.pop("tamper", False)
        text = None
        if tamper:
            d = copy.deepcopy(cases)
            d["cases"][0]["kind"] = "after_pitch" if d["cases"][0]["kind"] != "after_pitch" else "before_velocity"
            text = json.dumps(d).encode("utf-8")
        root = make_root(w, ids, text)
        old, new = sides(c, dev_bin, oracle_text, oracle_path, root, w, ids, lambda: Sim(cases, ids, **kw))
        compare(c, dev_bin, f"P E06 {name}", old, new)
        if name == "all-commit":
            first = new
            rows = json.loads((new.out / "cases-result.json").read_text(encoding="utf-8"))
            c.expect(len(rows) == len(ids) and all(r["status"] == "observed" for r in rows),
                     f"P all-commit: {len(ids)} pairs observed")
            tools = [x["tool"] for x in new.attempts("mcp")]
            c.expect(tools.count("song.propose") >= 6 and "song.read" in tools and tools.count("song.promote") >= 12 and
                     any(x["argv"][2:4] == ["edit", "apply"] for x in listing(new, True)) and
                     any(x["argv"][2:4] == ["lock", "remove"] for x in listing(new, True)),
                     "pinned: both principals exercised (CLI edit apply, MCP read/propose/promote preview and apply), "
                     "locks-off pairs add and remove the lock")
        if name == "refusal-codes":
            rows = json.loads((new.out / "cases-result.json").read_text(encoding="utf-8"))
            got = {r["error_code"]: r["refusal"] for r in rows if r.get("error_code")}
            c.expect({"lock_scope", "stale", "other"} <= set(got.values()) and
                     any(k.startswith("ws.merge.conflicts/") for k in got),
                     f"pinned: refusal classes lock_scope, stale, other and named merge-conflict reasons: {got}")
    return first


# ------------------------------------------------------------------------------------- pinned geometry (plan step)
def planted_run(d, song, cases, case):
    """A run folder holding one pair's start snapshot (a listed call with output.sha256) and the case set call."""
    d.mkdir(parents=True)
    data = json.dumps(song).encode("utf-8")
    (d / "steps" / case).mkdir(parents=True)
    (d / "steps" / case / "song-start.json").write_bytes(data)
    (d / "recorded").mkdir()
    lines = []
    for call, env in ((1, M6.env_ok({"cases": cases})), (2, M6.env_ok({"output": {"sha256": hashlib.sha256(data)
                                                                                  .hexdigest()}}))):
        b = json.dumps(env).encode("utf-8")
        (d / f"recorded/call-{call:04d}.json").write_bytes(b)
        lines.append(json.dumps({"run_id": "r1", "call": call, "seq": call, "path": f"recorded/call-{call:04d}.json",
                                 "sha256": hashlib.sha256(b).hexdigest(), "program": "midigenesis_ws",
                                 "config": "release", "argv": ["midigenesis_ws", "studio", "x"], "exit": 0}))
    (d / RX.RECORDED_INDEX).write_text("\n".join(lines) + "\n", encoding="utf-8")
    steps = {"schema": "mg.entry.steps/1", "run_id": "r1", "entry": "E06", "root": str(EP.REPO), "cases_call": 1,
             "current": case, "pairs": [{"case": case, "import": {"exit": 0, "envelope": True},
                                         "calls": [{"step": "snapshot_start", "call": 2,
                                                    "file": f"steps/{case}/song-start.json"}]}]}
    (d / "steps.json").write_text(json.dumps(steps), encoding="utf-8")


def old_plan(oracle, song, case):
    g = oracle.geometry(song)[0]
    gap = (g[1] - g[0]) * oracle.FAR_BARS
    win = oracle.lock_window(song, case["rank"])
    if win is None:
        return {"status": "not_observed: no qualifying lock window"}
    if case["condition"] == "rt_c07_2":
        rt = oracle.rt_setup(song, case["rank"])
        if rt is None:
            return {"status": "not_observed: no harmony and lead tracks with notes in one window"}
        _, conc, own = rt
    else:
        target = oracle.concurrent_target(song, win, case["rank"], gap)
        if target is None:
            return {"status": "not_observed: no note two bars from the lock for the concurrent change"}
        conc = [oracle.note_change(target[1], "velocity", oracle.new_velocity(target[1][4]))]
        own, why = oracle.case_changes(song, win, case, target, gap)
        if own is None:
            return {"status": f"not_observed: {why}"}
    return {"status": "planned", "lock": win, "concurrent_changes": conc, "own_changes": own}


def pinned_geometry(c, dev_bin, oracle, songs, work):
    """Pinned: for every 9th frozen case (and every RT-C07-2 and overlapping case) on each song, the plan step equals
    the old geometry (lock window, concurrent target, own change, RT-C07-2 setup, not_observed reasons)."""
    cases = json.loads((EP.REPO / CASES_REL).read_text(encoding="utf-8"))
    picked = [x for i, x in enumerate(cases["cases"]) if i % 9 == 0 or x["condition"] in ("rt_c07_2", "overlapping")]
    bad, n = [], 0
    for sname, song in songs.items():
        for case in picked[:: 1 if sname == "toy" else 4]:
            d = work / sname / case["case"]
            planted_run(d, song, cases, case["case"])
            code, e = M6.tool(dev_bin, "entry", "step", "--entry", "E06", "--step", "plan", "--run", d, "--mode", "dry")
            got = ((e or {}).get("result") or {}).get("result") or {}
            want = json.loads(json.dumps(old_plan(oracle, song, case)))
            keep = {k: got.get(k) for k in want}
            if "lock" in want:
                keep["lock"] = got.get("lock")
            n += 1
            if code != 0 or keep != want:
                bad.append(f"{sname} {case['case']}: exit {code} {M6.first_difference(want, keep)}")
    c.expect(n > 100 and not bad, f"pinned: {n} pair plans equal the old geometry: {bad[:3]}")


# --------------------------------------------------------------------------------------------------- S and captures
def s_real(c, dev_bin, oracle_text, oracle_path, work, capture):
    root = make_root(work, S_IDS, songs=M6.dev_songs())
    old, new = sides(c, dev_bin, oracle_text, oracle_path, root, work, S_IDS, None)
    compare(c, dev_bin, "S E06 real studio and MCP host (8 pairs, development and synthetic songs)", old, new,
            recorded_bytes=False)
    rows = json.loads((new.out / "cases-result.json").read_text(encoding="utf-8")) if new.res else []
    c.expect(len(rows) == len(S_IDS), f"S: {len(rows)} pair rows")
    lst = listing(new, False)
    lc = json.loads((new.out / lst[0]["path"]).read_bytes()) if lst else {}
    c.expect(lst and lst[0]["argv"][2:4] == ["lab", "lock-cases"] and
             lc.get("result", {}).get("cases") == json.loads((EP.REPO / CASES_REL).read_text(encoding="utf-8")) and
             len(lc["result"].get("cases_sha256", "")) == 64,
             "pinned: the real `lab lock-cases --mode e06` case set equals the committed cases.json")
    if capture:
        write_captures(new, lst)
    songs = {}
    for p in sorted(new.out.glob("steps/*/song-start.json"))[:2]:
        songs[p.parent.name] = json.loads(p.read_bytes())
    return new, songs


def write_captures(side, lst):
    REAL.mkdir(parents=True, exist_ok=True)
    out = {}
    by = {}
    steps = json.loads((side.out / "steps.json").read_text(encoding="utf-8"))
    for p in steps["pairs"]:
        for x in p["calls"]:
            by.setdefault(x["step"] + ("_refused" if x.get("call") and lst[x["call"] - 1]["exit"] not in (0,) else ""),
                          x)
    names = {"head": "info", "snapshot_start": "snapshot", "lock_add": "lock_add", "edit_apply": "edit_apply",
             "edit_apply_refused": "edit_apply_refused"}
    for step, name in names.items():
        if step in by:
            out[name] = (side.out / lst[by[step]["call"] - 1]["path"]).read_bytes()
    out["help"] = (side.out / next(x["path"] for x in lst if x["argv"][2:3] == ["--help"])).read_bytes()
    out["song"] = (side.out / by["snapshot_start"]["file"]).read_bytes()
    for step in ("mcp_read", "mcp_propose", "mcp_promote"):
        if step in by:
            out[step] = (side.out / by[step]["file"]).read_bytes()
    manifest = {"files": {}}
    for name, data in sorted(out.items()):
        (REAL / f"{name}.json").write_bytes(data)
        manifest["files"][f"{name}.json"] = hashlib.sha256(data).hexdigest()
    (REAL / "manifest.json").write_text(json.dumps(manifest, indent=1, sort_keys=True) + "\n", encoding="utf-8")


def captures(c):
    manifest = json.loads((REAL / "manifest.json").read_text(encoding="utf-8"))
    c.expect(all(hashlib.sha256((REAL / n).read_bytes()).hexdigest() == h for n, h in manifest["files"].items()),
             "real: capture manifest")
    for name, paths in KEYS.items():
        if f"{name}.json" not in manifest["files"]:
            c.expect(name == "edit_apply_refused", f"condition 9: a real {name} capture")
            continue
        doc = json.loads((REAL / f"{name}.json").read_bytes())
        for path in paths:
            v = doc
            for k in path:
                v = v[k] if isinstance(v, (dict, list)) and (isinstance(k, int) and len(v) > k or k in v) else KeyError
            c.expect(v is not KeyError, f"condition 9: {'.'.join(map(str, path))} in the real {name} capture")
    read = json.loads((REAL / "mcp_read.json").read_bytes())["answers"][0]["data"]["score"]
    c.expect(json.dumps(json.loads(read), separators=(",", ":")) == json.dumps(json.loads(read), separators=(",", ":"),
                                                                                sort_keys=True),
             "the real song.read score has sorted keys (the C++ proposal text keeps the old key order)")


# ------------------------------------------------------------------------------------------------------- main
def census(c, dev_bin, oracle):
    k = M6.census(c, dev_bin, "E06", oracle, ("SONGS", "SONG_IDS", "SEED", "P0", "PRINCIPALS", "SIZES", "LOCK_SCOPE",
                                              "STALE", "LOCK_REASONS", "HARMONY_ROLES", "LEAD_ROLES", "LOCK_BARS",
                                              "FAR_BARS", "RAW_TABLE_NOT_REPRESENTABLE", "DEVIATIONS"),
                  {"CASES": CASES_REL, "CASE_IDS": None}, overridable=("CASE_IDS",))
    c.expect(k["NEEDED"] == list(NEEDED), "describe E06: NEEDED equals the old catalog list")
    c.expect(oracle.make_cases() == json.loads((EP.REPO / CASES_REL).read_text(encoding="utf-8")),
             "pinned: the oracle's make_cases() equals the committed cases.json")


def main(argv=None) -> int:
    import argparse
    ap = argparse.ArgumentParser()
    ap.add_argument("--planted-failure", action="store_true")
    ap.add_argument("--capture", action="store_true")
    a, rest = ap.parse_known_args(argv)
    b = EP.args(rest)
    M6.PLANT["on"] = a.planted_failure
    c = EP.Checks("r7_equiv_e06")
    oracle_path = Path(os.environ["MG_R7_ORACLE"]) / E06
    oracle_text = oracle_path.read_text(encoding="utf-8")
    sys.path.insert(0, str(oracle_path.parent.parent))
    oracle = M6.module(oracle_text, "e06_oracle", oracle_path)
    step_list = (EP.REPO / E06).read_text(encoding="utf-8")
    M6.BANNED["E06"] = BANNED
    c.expect(M6.source_problems(step_list, "E06") == [], f"source: step list checks {M6.source_problems(step_list, 'E06')}")
    planted = M6.source_problems(step_list + "\ndef windows(song):\n    return 0\n", "E06")
    c.expect("def windows" in planted, f"source: a planted geometry function is found {planted}")
    if not a.capture:
        captures(c)
    if not b.dev_bin:
        print("no binaries: source and capture checks only")
        return c.done()
    with tempfile.TemporaryDirectory(prefix="r7-e06-") as tmp:
        work = Path(tmp)
        census(c, b.dev_bin, oracle)
        first = p_cases(c, b.dev_bin, oracle_text, oracle_path, work / "p")
        if first is not None:
            M6.common_p(c, b.dev_bin, "E06", first, {"CASE_IDS": P_IDS}, call=4)
            M6.missing_key(c, b.dev_bin, "E06", first, 2, ("result", "commands"), {"CASE_IDS": P_IDS})
            M6.missing_key(c, b.dev_bin, "E06", first, 3, ("result", "output", "sha256"), {"CASE_IDS": P_IDS})
            tamper_step_file(c, b.dev_bin, first)
        _, songs = s_real(c, b.dev_bin, oracle_text, oracle_path, work / "s", a.capture)
        pinned_geometry(c, b.dev_bin, oracle, dict(songs, toy=toy_song()), work / "g")
        runner_path(c, b.dev_bin, work)
    c.expect(not M6.PLANT["on"], "the planted failing verdict was used")
    return c.done()


def tamper_step_file(c, dev_bin, side):
    """A snapshot file or MCP answer file changed after the run: a technical-failure record (recorded.hash_mismatch)
    and the pair excluded; an MCP answer file removed: recorded.missing."""
    for reason, mutate in (("recorded.hash_mismatch", lambda d: next(d.glob("steps/E06-0151/song-pre.json"))
                            .write_bytes(b"{}")),
                           ("recorded.missing", lambda d: next(d.glob("steps/E06-0151/mcp_read-own.json")).unlink())):
        d = M6.copy_run(side, "step-" + reason.replace(".", "-"))
        mutate(d)
        code, e = M6.analyze_run(dev_bin, d, "E06", {"CASE_IDS": P_IDS})
        tf = ((e or {}).get("result") or {}).get("technical_failures") or []
        ex = ((e or {}).get("result") or {}).get("exclusions") or []
        c.expect(code == 0 and any(t["reason"] == reason for t in tf) and
                 any(x["unit"] == "E06-0151|recorded" for x in ex),
                 f"P E06: a step file {reason} -> technical failure record and the pair excluded: {code} {str(e)[:300]}")


def runner_path(c, dev_bin, work):
    """The repository's runner on a planted root with the real entry and two test-mode cases (dry run)."""
    files = {"scripts/experiments/validated_methods.json": None, CASES_REL: None,
             "scripts/experiments/e06/test-overrides.json": json.dumps({"CASE_IDS": ["E06-0001", "E06-0151"]})}
    for name, text in M6.dev_songs().items():
        files[f"{M6.SONG_DIR}/{name}.mgl"] = text
    with EP.EntryRoot("E06", files, recorded=True) as p:
        r, res = p.run(dev_bin=dev_bin, timeout=900)
        man = json.loads((p.out / "manifest.json").read_text(encoding="utf-8")) if (p.out / "manifest.json").is_file() \
            else {}
        c.expect(res is not None and res.get("outcome") in RX.OUTCOMES and res.get("outcome") != "not_run" and
                 res.get("overrides") == {"CASE_IDS": ["E06-0001", "E06-0151"]} and man.get("overrides"),
                 f"runner E06: the step list runs end to end in dry mode with the overrides recorded: {str(res)[:300]} "
                 f"{r.stderr[-600:]}")


if __name__ == "__main__":
    sys.exit(main())
