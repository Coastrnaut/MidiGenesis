"""E06 X4b edit contracts under several principals (MG-775, R6-031): registered analysis, run by run_experiment.py.

A contrast (family C07-R3). The frozen case set (cases.json beside this file, made by make_cases(), seed 20261203)
holds 990 pairs. Each pair runs in a fresh workspace imported from one R6-004 song:
  1. the person locks a two-bar region of one track (`studio lock add --kind region`, conditions with locks on);
  2. the OTHER principal makes a concurrent change far from the lock (a velocity edit), which is accepted first;
  3. the case's principal submits its proposal, prepared against the head read just before it:
     CLI  `studio edit apply --ops FILE --base-revision HEAD`
     MCP  `midigenesis_ws_mcp` song.read -> song.propose -> song.promote (apply, into main; launch grants
          --grant-propose --grant-merge main, the person's decision);
  4. the final song is read back: both accepted changes present, locked notes unchanged.
A locked note is a note on the locked track whose sounding interval [start, start + max(duration, 1)) overlaps the
region's tick range (the documented rule of include/midigenesis/core/region_locks.h), computed here from the snapshot.
Conditions: adjacent (changes only an unlocked neighbour of the region on its track; locks on: primary; locks off),
disjoint (a note on another track two bars or more from the region and the concurrent change; the check),
overlapping (a locked note; expected refused) and rt_c07_2 (red-team: a lead note set to the old harmony after the
harmony track was transposed; locks off; committing is the conceded behaviour).
Primary: false-refusal rate (refusal by the lock or scope check) of the adjacent locks-on pairs, both principals
pooled; one-sided exact binomial test against 0.10 (H1 below), Wilson 95% interval, MDE at the achieved n.

Outcome (spec FR-009): not_estimable when cases.json differs from make_cases() or a pair is missing for a reason other
than a technical failure; contrary on a lost accepted change, a falsely refused disjoint proposal or a primary rate of
at least 0.10; support when the raw one-sided p < 0.05 and the rate < 0.10; null otherwise.
"""
import json
import random
import shutil
import tempfile
from pathlib import Path

import stats

# C13 (amendment (h), docs/lab/engineering/rounds/round6/contracts/e39-raw-tables.md): no mg.multiverse.raw/1
# table; the runner lists this reason in the manifest's raw_tables and E39 lists the primary as not covered.
RAW_TABLE_NOT_REPRESENTABLE = (
    "binomial false-refusal rate of the adjacent locks-on pairs against 0.10 (exact one-sided binomial test); "
    "no paired units"
)

SONGS = "tests/fixtures/r6/main/songs"
SONG_IDS = [f"main-{n:02d}" for n in range(1, 25)]
SEED = 20261203
P0 = 0.10
CASES = Path(__file__).resolve().parent / "cases.json"
PRINCIPALS = ("cli", "mcp")
# (condition, locks, pairs per principal, edit kinds, expected decision)
SIZES = [("adjacent", "on", 150, ("before_velocity", "after_velocity", "before_touch", "after_pitch"), "commit"),
         ("adjacent", "off", 150, ("before_velocity", "after_velocity", "before_touch", "after_pitch"), "commit"),
         ("disjoint", "on", 150, ("far_velocity",), "commit"),
         ("overlapping", "on", 30, ("locked_velocity",), "refuse"),
         ("rt_c07_2", "off", 15, ("old_chord_pitch",), "commit")]
LOCK_SCOPE = ("ws.service.locked", "ws.service.lock_override_required", "ws.service.out_of_scope", "ws.service.scope",
              "ws.merge.locked", "ws.merge.conflicts", "ws.merge.out_of_scope", "ws.merge.scope")
STALE = ("ws.service.stale",)
LOCK_REASONS = ("locked",)  # merge-conflict reasons of the lock check (src/workspace/merge_conflicts.cpp)
HARMONY_ROLES = ("piano", "keys", "chords", "pad", "pads", "strings", "organ", "guitar", "harmony", "comping")
LEAD_ROLES = ("lead", "melody")
LOCK_BARS = 2
FAR_BARS = 2
DEVIATIONS = [
    "E06 method note: the entry's 'each principal separately' secondaries are the 150-pair halves of the primary "
    "(locks on) and of the locks-off condition; the entry's 300 pairs per secondary condition are the locks-off and "
    "the disjoint conditions (lead decision, spec Clarifications).",
    "E06 method note: the entry gives no size for overlapping proposals and RT-C07-2; the frozen case set has 60 "
    "overlapping (locks on) and 30 RT-C07-2 pairs (locks off), half per principal.",
    "E06 method note: workspaces are created with `midigenesis_ws import SONG --into DIR --format mgl --seed 20261203` "
    "(ctx.workspace_import, as E60); the MCP principal reaches the host through the runner's ctx.mcp (one "
    "`midigenesis_ws_mcp --workspace DIR --grant-propose --grant-merge main` process per call batch, every tool call "
    "in attempts.jsonl); the semantic merge check is the promote report's `semantic` list, never approved by script.",
]


def make_cases():
    """The frozen case set: per condition and principal a fixed number of pairs, songs in a seeded order."""
    rng = random.Random(f"{SEED}|E06")
    out, n = [], 0
    for cond, locks, per, kinds, expected in SIZES:
        for principal in PRINCIPALS:
            songs = [SONG_IDS[i % len(SONG_IDS)] for i in range(per)]
            rng.shuffle(songs)
            for i, song in enumerate(songs):
                n += 1
                out.append({"case": f"E06-{n:04d}", "song": song, "principal": principal, "condition": cond,
                            "locks": locks, "kind": kinds[i % len(kinds)], "rank": rng.randrange(2 ** 31),
                            "expected": expected})
    return {"schema": "midigenesis.r6.e06_cases.v1", "seed": SEED,
            "sizes": [{"condition": c, "locks": lk, "per_principal": p} for c, lk, p, _, _ in SIZES], "cases": out}


# ------------------------------------------------------------------------------------------------ song geometry
def bar_ticks(song, bars):
    """Tick of the start of every bar 0..bars (meter changes honoured)."""
    t = song.get("time") or {}
    ppq = int(t.get("ppq") or 480)
    meters = sorted(t.get("meters") or [{"bar": 0, "numerator": 4, "denominator": 4}], key=lambda m: m["bar"])
    ticks, tick, m = [0], 0, meters[0]
    for b in range(bars):
        for mm in meters:
            if mm["bar"] <= b:
                m = mm
        tick += ppq * 4 * m["numerator"] // m["denominator"]
        ticks.append(tick)
    return ticks


def end(n):
    return n[1] + max(n[2], 1)


def sounds_in(n, lo, hi):
    return n[1] < hi and end(n) > lo


def geometry(song):
    """(bar tick list, tracks by id)."""
    ticks = bar_ticks(song, 4096)
    last = max((end(n) for t in song.get("tracks") or [] for n in t.get("notes") or []), default=0)
    bars = next((i for i, x in enumerate(ticks) if x >= last), len(ticks) - 1)
    return ticks[:bars + 1], {t["id"]: t for t in song.get("tracks") or []}


def windows(song):
    """Every (track id, start bar) whose two-bar region has a note before it, a note sounding in it and a note after it
    on that track (the qualifying lock windows, in track then bar order)."""
    ticks, tracks = geometry(song)
    out = []
    for tid in sorted(tracks):
        notes = tracks[tid].get("notes") or []
        for a in range(1, len(ticks) - LOCK_BARS - 1):
            lo, hi = ticks[a], ticks[a + LOCK_BARS]
            if any(end(n) <= lo for n in notes) and any(n[1] >= hi for n in notes) and \
                    any(sounds_in(n, lo, hi) for n in notes):
                out.append((tid, a))
    return out


def lock_window(song, rank):
    """The case's lock window: the rank picks one of the qualifying windows (None when the song has none)."""
    w = windows(song)
    if not w:
        return None
    tid, a = w[rank % len(w)]
    ticks, _ = geometry(song)
    return {"track": tid, "start_bar": a, "end_bar": a + LOCK_BARS, "lo": ticks[a], "hi": ticks[a + LOCK_BARS]}


def far(n, lo, hi, gap):
    return end(n) <= lo - gap or n[1] >= hi + gap


def pick(items, rank):
    return items[rank % len(items)] if items else None


def concurrent_target(song, win, rank, gap):
    """A note on another track (not drums-only when possible) at least two bars from the lock window."""
    cands = [(tid, n) for tid, t in sorted(geometry(song)[1].items()) if tid != win["track"]
             for n in t.get("notes") or [] if far(n, win["lo"], win["hi"], gap)]
    return pick(cands, rank // 7)


def note_change(note, field, value):
    return {"note": note[0], "field": field, "value": value, "before": note[{"duration": 2, "pitch": 3, "velocity": 4}[field]]}


def new_velocity(v):
    return (v + 37) % 127 + 1 if (v + 37) % 127 + 1 != v else v % 126 + 1


def case_changes(song, win, case, conc, gap):
    """The case's own changes [{note, field, value, before}] or (None, reason)."""
    _, tracks = geometry(song)
    notes = tracks[win["track"]].get("notes") or []
    lo, hi, kind = win["lo"], win["hi"], case["kind"]
    before = max((n for n in notes if end(n) <= lo), key=lambda n: (end(n), n[1], n[0]), default=None)
    after = min((n for n in notes if n[1] >= hi), key=lambda n: (n[1], n[0]), default=None)
    if kind == "before_velocity":
        return [note_change(before, "velocity", new_velocity(before[4]))], None
    if kind == "after_velocity":
        return [note_change(after, "velocity", new_velocity(after[4]))], None
    if kind == "before_touch":  # the neighbour ends exactly where the lock starts (touching, not overlapping)
        if before[2] == lo - before[1]:
            return [note_change(before, "velocity", new_velocity(before[4]))], None
        return [note_change(before, "duration", lo - before[1])], None
    if kind == "after_pitch":
        return [note_change(after, "pitch", after[3] + 1 if after[3] < 127 else after[3] - 1)], None
    if kind == "locked_velocity":
        inside = [n for n in notes if sounds_in(n, lo, hi)]
        n = pick(inside, case["rank"] // 3)
        return [note_change(n, "velocity", new_velocity(n[4]))], None
    if kind == "far_velocity":
        c_tick = (conc[1][1], end(conc[1])) if conc else None
        cands = [(tid, n) for tid, t in sorted(tracks.items()) if tid != win["track"]
                 for n in t.get("notes") or [] if far(n, lo, hi, gap) and (c_tick is None or n[0] != conc[1][0]) and
                 (c_tick is None or end(n) <= c_tick[0] - gap or n[1] >= c_tick[1] + gap)]
        hit = pick(cands, case["rank"] // 11)
        if not hit:
            return None, "no note two bars from the lock and the concurrent change"
        return [note_change(hit[1], "velocity", new_velocity(hit[1][4]))], None
    return None, f"unknown kind {kind}"


def rt_setup(song, rank):
    """RT-C07-2: (harmony track id, lead note, the concurrent transposition notes, the case's change) or None."""
    ticks, tracks = geometry(song)
    roles = {tid: str(t.get("role", "")).lower() for tid, t in tracks.items()}
    harm = next((tid for tid in sorted(tracks) if roles[tid] in HARMONY_ROLES), None)
    lead = next((tid for tid in sorted(tracks) if roles[tid] in LEAD_ROLES), None)
    if harm is None or lead is None or harm == lead:
        return None
    chords = song.get("chords") or []
    spots = []
    for a in range(0, len(ticks) - LOCK_BARS - 1):
        lo, hi = ticks[a], ticks[a + LOCK_BARS]
        h = [n for n in tracks[harm].get("notes") or [] if lo <= n[1] < hi]
        ld = [n for n in tracks[lead].get("notes") or [] if lo <= n[1] < hi]
        if h and ld:
            spots.append((a, h, ld))
    spot = pick(spots, rank)
    if not spot:
        return None
    _, h, ld = spot
    note = ld[(rank // 5) % len(ld)]
    chord = next((c for c in chords if c["start"] <= note[1] < c["start"] + c["duration"]), None)
    pcs = sorted(set(chord["pitchClasses"])) if chord else []
    targets = [p for p in range(max(0, note[3] - 12), min(127, note[3] + 12) + 1) if p % 12 in pcs and p != note[3]]
    if not targets:
        return None
    pitch = min(targets, key=lambda p: (abs(p - note[3]), p))
    transpose = [note_change(n, "pitch", min(127, n[3] + 2)) for n in h if n[3] < 126]
    return harm, transpose, [note_change(note, "pitch", pitch)]


# ------------------------------------------------------------------------------------------------ principals
def call(ctx, args):
    code, env = ctx.studio("release", "midigenesis_ws", args)
    return code, env, ((env or {}).get("error") or {}).get("code")


def technical(code, env):
    """A crash (exit 1 or a missing envelope on a non-zero exit) or a timeout."""
    return code is None or code == 1 or (code != 0 and env is None)


def head(ctx, ws):
    code, env, _ = call(ctx, ["info", "--project", str(ws)])
    return (((env or {}).get("result") or {}).get("head") or {}).get("revision") if code == 0 else None, code, env


def snapshot(ctx, ws, tmp, tag):
    path = tmp / f"song-{tag}.json"
    code, env, _ = call(ctx, ["snapshot", "--project", str(ws), "--out", str(path), "--overwrite"])
    if code != 0 or not path.is_file():
        return None, code, env
    return json.loads(path.read_text(encoding="utf-8")), code, env


def cli_apply(ctx, ws, tmp, changes, tag):
    """(status, committed, error code, semantic flags)."""
    rev, code, env = head(ctx, ws)
    if rev is None:
        return ("technical" if technical(code, env) else "no head"), None, None, 0
    ops = []
    for c in changes:
        ops.append({"op": "modify", "note": c["note"], c["field"]: c["value"]})
    path = tmp / f"ops-{tag}.json"
    path.write_text(json.dumps(ops), encoding="utf-8")
    code, env, err = call(ctx, ["edit", "apply", "--project", str(ws), "--ops", str(path), "--base-revision", rev])
    if technical(code, env):
        return "technical", None, None, 0
    return "ran", code == 0 and bool((env or {}).get("ok")), err, 0


def mcp_apply(ctx, ws, changes, tag):
    """(status, committed, error code, semantic flags) through song.read, song.propose and song.promote."""
    code, res = ctx.mcp("release", ws, [("song.read", {"include_score": True})])
    r = res[0] if res else None
    if r is None or not r["ok"]:
        return ("technical" if code is None or r is None else "no head"), None, (r or {}).get("error_code"), 0
    token, score = r["data"]["revision_token"], json.loads(r["data"]["score"])
    idx = {"duration": 2, "pitch": 3, "velocity": 4}
    by_id = {n[0]: n for t in score.get("tracks") or [] for n in t.get("notes") or []}
    for c in changes:
        if c["note"] not in by_id:
            return "no note", None, None, 0
        by_id[c["note"]][idx[c["field"]]] = c["value"]
    text = json.dumps(score, separators=(",", ":"))
    code, res = ctx.mcp("release", ws, [("song.propose", {"base_revision": token, "score": text,
                                                          "reason": f"E06 {tag}"})])
    r = res[0] if res else None
    if r is None:
        return "technical", None, None, 0
    if not r["ok"]:
        return "ran", False, r["error_code"], 0
    cand = r["data"]
    args = {"candidate_revision": cand["candidate_revision"], "candidate_hash": cand["candidate_hash"],
            "into": "main", "base_revision": token}
    # the preview (read only) names the conflicts a refused apply reports only as a count
    code, res = ctx.mcp("release", ws, [("song.promote", dict(args, apply=False)),
                                        ("song.promote", dict(args, apply=True))])
    pre, r = (res + [None, None])[:2] if res else (None, None)
    if r is None:
        return "technical", None, None, 0
    report = (pre or {}).get("data") or {}
    sem = len(report.get("semantic") or (r.get("data") or {}).get("semantic") or [])
    err = r["error_code"]
    if err == "ws.merge.conflicts":
        reasons = sorted({str(c.get("reason")) for c in report.get("conflicts") or []})
        err = err + ("/" + ",".join(reasons) if reasons else "")
    return "ran", bool(r["ok"] and (r["data"] or {}).get("applied")), err, sem


def apply(ctx, principal, ws, tmp, changes, tag):
    return cli_apply(ctx, ws, tmp, changes, tag) if principal == "cli" else mcp_apply(ctx, ws, changes, tag)


def present(song, changes):
    """Whether every change shows in the song: the note id holds the changed value (a missing id counts as lost)."""
    idx = {"duration": 2, "pitch": 3, "velocity": 4}
    notes = {n[0]: n for t in song.get("tracks") or [] for n in t.get("notes") or []}
    return all(c["note"] in notes and notes[c["note"]][idx[c["field"]]] == c["value"] for c in changes)


def locked_material(song, win):
    _, tracks = geometry(song)
    t = tracks.get(win["track"]) or {}
    return sorted(tuple(n[:5]) for n in t.get("notes") or [] if sounds_in(n, win["lo"], win["hi"]))


def lock_id_of(env):
    """The region lock id (rlN) of a `studio lock add` result."""
    res = (env or {}).get("result") or {}
    for v in (res.get("id"), res.get("lock_id"), res.get("lock")):
        if isinstance(v, str):
            for word in v.replace(":", " ").split():
                if word.startswith("rl") and word[2:].isdigit():
                    return word
    return None


def refusal_class(code):
    """lock_scope, stale or other. A merge-conflict refusal with named reasons (`ws.merge.conflicts/r1,r2`, from the
    promote preview) is lock_scope only when a reason is a lock or scope reason; unnamed, it counts as lock_scope."""
    if code is None:
        return None
    base, _, reasons = code.partition("/")
    if base == "ws.merge.conflicts" and reasons:
        return "lock_scope" if any(x in LOCK_REASONS or "scope" in x for x in reasons.split(",")) else "other"
    return "lock_scope" if base in LOCK_SCOPE else "stale" if base in STALE else "other"


def run_pair(ctx, ws, tmp, case):
    row = dict(case, status="observed", committed=None, error_code=None, refusal=None, concurrent_present=None,
               own_present=None, locked_intact=None, semantic_flags=0, lock=None, note=None)
    other = "mcp" if case["principal"] == "cli" else "cli"

    def fail(status, unit=None, code=None):
        if unit:
            ctx.exclude(f"{case['case']}|{unit}", "timeout" if code is None else f"crash exit {code}")
        return dict(row, status=status)

    song, code, env = snapshot(ctx, ws, tmp, "start")
    if song is None:
        return fail("excluded: snapshot" if technical(code, env) else "not_observed: no snapshot",
                    "snapshot" if technical(code, env) else None, code)
    gap = (geometry(song)[0][1] - geometry(song)[0][0]) * FAR_BARS
    win = lock_window(song, case["rank"])
    if win is None:
        return fail("not_observed: no qualifying lock window")
    row["lock"] = {k: win[k] for k in ("track", "start_bar", "end_bar")}
    if case["condition"] == "rt_c07_2":
        rt = rt_setup(song, case["rank"])
        if rt is None:
            return fail("not_observed: no harmony and lead tracks with notes in one window")
        _, conc_changes, own = rt
    else:
        conc = concurrent_target(song, win, case["rank"], gap)
        if conc is None:
            return fail("not_observed: no note two bars from the lock for the concurrent change")
        conc_changes = [note_change(conc[1], "velocity", new_velocity(conc[1][4]))]
        own, why = case_changes(song, win, case, conc, gap)
        if own is None:
            return fail(f"not_observed: {why}")
    # The person's lock step, in every pair: add the region lock; with locks off remove it again. Every pair thus
    # starts from the same plan state (a person's lock change detaches an attached plan).
    steps = [["lock", "add", "--kind", "region", "--start-bar", str(win["start_bar"]), "--end-bar",
              str(win["end_bar"]), "--tracks", str(win["track"]), "--reason", f"E06 {case['case']}"]]
    if case["locks"] == "off":
        steps.append(None)  # the remove step; its lock id comes from the add result
    lock_id = None
    for step in steps:
        rev, code, env = head(ctx, ws)
        if rev is None:
            return fail("excluded: head" if technical(code, env) else "not_observed: no head",
                        "head" if technical(code, env) else None, code)
        args = step or ["lock", "remove", "--kind", "region", "--lock", str(lock_id), "--allow-lock-override"]
        code, env, err = call(ctx, args + ["--project", str(ws), "--base-revision", rev])
        if technical(code, env):
            return fail("excluded: lock", "lock", code)
        if code != 0:
            return fail(f"not_observed: lock {args[1]} refused ({err})")
        lock_id = lock_id or lock_id_of(env)
        if lock_id is None:
            return fail("not_observed: the lock add result names no region lock id")
    row["note"] = own[0]["note"]
    status, ok, err, _ = apply(ctx, other, ws, tmp, conc_changes, case["case"] + "-concurrent")
    if status == "technical":
        return fail("excluded: concurrent change", "concurrent", None)
    if status != "ran" or not ok:
        return dict(row, status=f"not_observed: concurrent change refused ({err or status})",
                    concurrent_refused=err or status)
    pre, code, env = snapshot(ctx, ws, tmp, "pre")
    if pre is None:
        return fail("excluded: snapshot", "snapshot", code)
    status, ok, err, sem = apply(ctx, case["principal"], ws, tmp, own, case["case"])
    if status == "technical":
        return fail("excluded: case proposal", "proposal", None)
    if status != "ran":
        return fail(f"not_observed: {status}")
    final, code, env = snapshot(ctx, ws, tmp, "final")
    if final is None:
        return fail("excluded: snapshot", "snapshot", code)
    row.update(committed=bool(ok), error_code=None if ok else err, refusal=None if ok else refusal_class(err),
               semantic_flags=sem, concurrent_present=present(final, conc_changes),
               own_present=present(final, own) if ok else None)
    if case["locks"] == "on":
        row["locked_intact"] = locked_material(final, win) == locked_material(pre, win)
    return row


# ------------------------------------------------------------------------------------------------ analysis
def rate(rows, pred):
    k = sum(1 for r in rows if pred(r))
    lo, hi = stats.wilson(k, len(rows)) if rows else (None, None)
    return {"k": k, "n": len(rows), "estimate": round(k / len(rows), 6) if rows else None,
            "interval": [lo, hi] if rows else None}


def false_refusal(r):
    return r["expected"] == "commit" and r["committed"] is False and r["refusal"] == "lock_scope"


def summarize(rows):
    seen = [r for r in rows if r["status"] == "observed"]

    def sel(cond, locks=None, principal=None):
        return [r for r in seen if r["condition"] == cond and (locks is None or r["locks"] == locks) and
                (principal is None or r["principal"] == principal)]

    primary_rows = sel("adjacent", "on")
    secondaries = []
    for sid, part in (("E06.secondary.locks_off", sel("adjacent", "off")),
                      ("E06.secondary.cli", sel("adjacent", "on", "cli")),
                      ("E06.secondary.mcp", sel("adjacent", "on", "mcp")),
                      ("E06.secondary.locks_off_cli", sel("adjacent", "off", "cli")),
                      ("E06.secondary.locks_off_mcp", sel("adjacent", "off", "mcp"))):
        rr = rate(part, false_refusal)
        p = stats.binomial_exact(rr["k"], rr["n"], P0)["p_less"] if rr["n"] else None
        secondaries.append(dict(rr, id=sid, p_raw=p, test="exact_binomial one-sided (H1: rate < 0.10)"))
    lost = [r["case"] for r in seen if r["concurrent_present"] is False or r["own_present"] is False]
    disjoint = sel("disjoint")
    overlap = sel("overlapping")
    codes = {}
    for r in seen:
        if r["committed"] is False:
            key = f"{r['condition']}|{r['locks']}|{r['error_code']}"
            codes[key] = codes.get(key, 0) + 1
    secondary = {
        "disjoint_check": dict(rate(disjoint, false_refusal), invariant=0,
                               refused_cases=[r["case"] for r in disjoint if false_refusal(r)]),
        "lost_accepted_changes": {"count": len(lost), "cases": lost[:50], "pairs": len(seen), "expected": 0},
        "overlapping_refused": dict(rate(overlap, lambda r: r["committed"] is False),
                                    lock_leaks=[r["case"] for r in overlap if r["committed"]]),
        "locked_material_changed": [r["case"] for r in seen if r["locked_intact"] is False],
        "stale_refusals": sum(1 for r in seen if r["refusal"] == "stale"),
        "other_refusals": sum(1 for r in seen if r["refusal"] == "other"),
        "refusal_codes": dict(sorted(codes.items())),
        "semantic_flags": {"total": sum(r["semantic_flags"] for r in seen),
                           "pairs_flagged": sum(1 for r in seen if r["semantic_flags"])},
        "rt_c07_2_commit_share": dict(rate(sel("rt_c07_2"), lambda r: r["committed"] is True),
                                      red_team_expectation="commits in more than half (semantic staleness, conceded)"),
        "any_refusal_adjacent_on": rate(primary_rows, lambda r: r["committed"] is False),
    }
    return primary_rows, secondaries, secondary, lost, disjoint


def analyze(ctx):
    if "release" not in ctx.bin_dirs:
        return {"outcome": "not_estimable", "reason": "no binaries for configuration release",
                "coverage": [{"arm": "release", "status": "no_binaries"}]}
    frozen = json.loads(CASES.read_text(encoding="utf-8"))
    if frozen != make_cases():
        return {"outcome": "not_estimable", "reason": "cases.json differs from make_cases() (the frozen case set)",
                "coverage": [{"file": CASES.name, "status": "differs"}]}
    code, catalog = ctx.studio("release", "midigenesis_ws", ["--help"])
    ids = {c.get("id") for c in ((catalog or {}).get("result") or {}).get("commands", [])}
    missing = [c for c in ("info", "snapshot", "lock add", "lock remove", "edit apply") if c not in ids]
    if missing:
        return {"outcome": "not_estimable", "reason": f"no studio {', '.join(missing)} in this build",
                "coverage": [{"unit": "990 pairs", "status": "no_" + missing[0].replace(" ", "_")}]}
    rows = []
    tmp = Path(tempfile.mkdtemp(prefix="e06-"))
    try:
        for case in frozen["cases"]:
            ws, wtmp = tmp / f"ws-{case['case']}", tmp / f"t-{case['case']}"
            wtmp.mkdir()
            code, env = ctx.workspace_import("release", ctx.root / SONGS / f"{case['song']}.mgl", ws, SEED)
            if code != 0:
                if technical(code, env):
                    ctx.exclude(f"{case['case']}|import", "timeout" if code is None else f"crash exit {code}")
                rows.append(dict(case, status=("excluded: import" if technical(code, env) else
                                               f"not_observed: import exit {code}"), committed=None))
            else:
                rows.append(run_pair(ctx, ws, wtmp, case))
            shutil.rmtree(ws, ignore_errors=True)
            shutil.rmtree(wtmp, ignore_errors=True)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    (ctx.out_dir / "cases.json").write_bytes(CASES.read_bytes())
    (ctx.out_dir / "cases-result.json").write_text(json.dumps(rows, indent=1, sort_keys=True), encoding="utf-8")
    coverage = [{"case": r["case"], "condition": r["condition"], "principal": r["principal"], "status": r["status"]}
                for r in rows]
    primary_rows, secondaries, secondary, lost, disjoint = summarize(rows)
    missing = [r for r in rows if r["status"].startswith("not_observed")]
    if missing:
        return {"outcome": "not_estimable", "reason": f"{len(missing)} pair(s) not observed for a reason other than "
                                                      f"a technical failure (first: {missing[0]['case']} "
                                                      f"{missing[0]['status']})",
                "coverage": coverage, "secondary": secondary, "secondaries": secondaries}
    if not primary_rows:
        return {"outcome": "not_estimable", "reason": "no adjacent locks-on pair observed", "coverage": coverage,
                "secondary": secondary, "secondaries": secondaries}
    pr = rate(primary_rows, false_refusal)
    k, n = pr["k"], pr["n"]
    p = stats.binomial_exact(k, n, P0)["p_less"]
    est = k / n
    defects = []
    if lost:
        defects.append(f"{len(lost)} accepted change(s) lost")
    if secondary["disjoint_check"]["k"]:
        defects.append(f"{secondary['disjoint_check']['k']} disjoint proposal(s) falsely refused")
    if est >= P0:
        defects.append(f"adjacent false-refusal rate {est:.3f} >= {P0}")
    mde = stats.binomial_mde(n, P0)
    support = p < 0.05 and est < P0
    outcome = "contrary" if defects else "support" if support else "null"
    res = {"outcome": outcome,
           "primary": {"metric": "false-refusal rate of adjacent (lock-touching) proposals, locks on, CLI and MCP "
                                 "pooled (refused by the lock or scope check although no locked note changes)",
                       "estimate": est, "k": k, "n": n, "interval": pr["interval"], "interval_method": "wilson_ci",
                       "p_raw": p, "test": "exact_binomial one-sided (H1: rate < 0.10)", "p0": P0,
                       "support_raw": support, "mde": mde if mde is not None else P0,
                       "mde_note": "p0 minus the largest true rate detected with power 0.8 (one-sided exact binomial)"
                                   if mde is not None else "no test at this n reaches power 0.8 even at a true rate "
                                                           "of 0; reported as the whole distance p0",
                       "per_principal": {pp: sum(1 for r in primary_rows if r["principal"] == pp) for pp in PRINCIPALS}},
           "secondaries": secondaries, "secondary": secondary, "coverage": coverage}
    if defects:
        res["reason"] = "; ".join(defects)
    elif outcome == "null":
        res["reason"] = f"rate {est:.3f} below {P0} but not distinguished from it (one-sided p {p:.4g})"
    if secondary["overlapping_refused"]["lock_leaks"]:
        res.setdefault("notes", []).append("lock leak: an overlapping proposal committed with locks on; file a bug "
                                           "(the entry's falsifier does not include leaks)")
    return res
