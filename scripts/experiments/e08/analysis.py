"""E08 kill-and-recover over real histories (MG-773, R6-026): registered analysis, run by run_experiment.py.

1,000 scripted histories (seed 20261203 + h), each on a fresh song workspace: a first commit of a frozen R6-004 song,
then 4 steps (commit on main, commit on the draft branch d1, merge d1 into main). One step per history is stopped at a
moment uniform in [0, d], d the median duration of that operation in 20 calibration histories (the call's timeout ends
the process abruptly). The workspace is then reopened and every accepted revision read back. Primary: histories with a
lost or corrupted accepted revision, Wilson 95% interval, raw one-sided exact binomial p against 0.01 (H1 below; Holm
once in R6-090, family C09-R1), rule of three when none. Rules frozen in
specs/773-mg-773-e08-kill-and-recover-over-real-histories/contracts/e08-histories.md. Autosave (a GUI timer) and
promote (needs an assistant candidate) cannot be scripted from the command line: a logged deviation.
"""
import json
import math
import random
import statistics
import time

import stats

SONGS = "tests/fixtures/r6/main/songs"
ALL_SONGS = [f"main-{n:02d}" for n in range(1, 25)]
OPS = ("commit", "branch_commit", "merge")
N_HISTORIES, N_CALIBRATION, STEPS, P0 = 1000, 20, 4, 0.01
SEED, CAL_SEED = 20261203, 20262203
RETRIES, RETRY_WAIT, CALL_TIMEOUT = 3, 1.0, 120
NEEDED = ("info", "plan apply", "branch create", "branch merge", "revision show")


def script(seed, h):
    """The history's song and its 4 steps [(op, song); a branch_commit recompiles the history's own song], the stopped step (1..4) and the stop fraction in [0, 1)."""
    rng = random.Random(seed)
    steps, draft_commit = [], False
    for _ in range(STEPS):
        op = rng.choice(OPS)
        if op == "merge" and not draft_commit:
            op = "commit"
        draft_commit = (draft_commit or op == "branch_commit") and op != "merge"
        steps.append((op, rng.choice(ALL_SONGS)))
    return ALL_SONGS[h % 24], steps, rng.randrange(STEPS) + 1, rng.random()


class History:
    def __init__(self, ctx, folder, seed, song):
        self.ctx, self.p, self.seed, self.song = ctx, str(folder), seed, song
        self.main = self.draft = None
        self.accepted = []

    def call(self, args, timeout=CALL_TIMEOUT):
        t = time.perf_counter()
        code, env = self.ctx.studio("release", "midigenesis_ws", [*args, "--project", self.p], timeout=timeout)
        return code, env or {}, time.perf_counter() - t

    def accept(self, op, env):
        """Record an accepted revision with its own hashes (read back once while the workspace is healthy)."""
        rev = env.get("revision")
        code, show, _ = self.call(["revision", "show", "--revision", rev])
        res = show.get("result") or {}
        self.accepted.append({"op": op, "revision": rev, "content_hash": res.get("content_hash"),
                              "score_hash": res.get("score_hash")})
        return rev

    def args(self, op, song, i):
        mgl = str(self.ctx.root / SONGS / f"{song}.mgl")
        if op == "commit":
            return ["plan", "apply", "--mgl", mgl, "--replace", "--base-revision", self.main]
        if op == "branch_commit":  # the history's own plan recompiled with another seed (merges cleanly)
            own = str(self.ctx.root / SONGS / f"{self.song}.mgl")
            return ["plan", "apply", "--branch", "d1", "--mgl", own, "--seed", str(self.seed + i),
                    "--base-revision", self.draft]
        return ["branch", "merge", "--branch", "main", "--from", "d1", "--accept-semantic", "--base-revision", self.main]

    def target(self, op):
        return "d1" if op == "branch_commit" else "main"

    def after(self, op, code, env):
        """Update heads after a finished call; exit 7 (a refused merge, nothing written) is not an acceptance."""
        if code == 0 and env.get("revision"):
            rev = self.accept(op, env)
            if op == "branch_commit":
                self.draft = rev
            else:
                self.main = rev
            return "accepted"
        return f"refused exit {code}"


def start(h_obj, song):
    """Fresh workspace and the first commit; None when the setup or the first commit fails (technical failure)."""
    ctx = h_obj.ctx
    if ctx.setup_project("release", h_obj.p, "e08") != 0:
        return "setup failed"
    code, env, _ = h_obj.call(["info"])
    if code != 0:
        return f"info exit {code}"
    h_obj.main = env.get("revision")
    code, env, _ = h_obj.call(["plan", "apply", "--mgl", str(ctx.root / SONGS / f"{song}.mgl"), "--replace",
                               "--base-revision", h_obj.main])
    if code != 0 or h_obj.after("commit", code, env) != "accepted":
        return f"first commit exit {code}"
    return None


def prepare_step(h_obj, op, song, i):
    """Create d1 before its first commit (the branch starts at main's head)."""
    if op == "branch_commit" and h_obj.draft is None:
        code, env, _ = h_obj.call(["branch", "create", "--name", "d1"])
        if code != 0:
            return f"branch create exit {code}"
        h_obj.draft = h_obj.main
    return None


def calibrate(ctx):
    durations = {op: [] for op in OPS}
    for k in range(N_CALIBRATION):
        song, _, _, _ = script(CAL_SEED + k, k)
        other = random.Random(CAL_SEED + k).choice(ALL_SONGS)
        # every operation type runs to completion; the merge follows a draft commit on an unchanged main (no conflict)
        steps = [("branch_commit", song), ("merge", song), ("commit", other), ("branch_commit", song)]
        h = History(ctx, ctx.out_dir / "calibration" / f"c{k:02d}", CAL_SEED + k, song)
        if start(h, song):
            continue
        for i, (op, s) in enumerate(steps, 1):
            if prepare_step(h, op, s, i):
                break
            code, env, dt = h.call(h.args(op, s, i))
            if code == 0:
                durations[op].append(dt)
            h.after(op, code, env)
    return {op: statistics.median(v) if v else None for op, v in durations.items()}, \
        {op: len(v) for op, v in durations.items()}


def recover(h_obj, op, pre_head):
    """Reopen (up to RETRIES), read every accepted revision, classify the stopped write."""
    t0 = time.perf_counter()
    reopen, err = None, None
    for attempt in range(RETRIES):
        code, env, _ = h_obj.call(["info"])
        if code == 0:
            reopen = time.perf_counter() - t0
            break
        if code is None or not 0 <= code <= 10:
            return {"excluded": "timeout" if code is None else f"crash exit {code}"}
        err = (env.get("error") or {}).get("code")
        time.sleep(RETRY_WAIT)
    rec = {"reopen_s": reopen, "tries": attempt + 1, "lost": []}
    if reopen is None:
        rec["lost"] = [{"revision": a["revision"], "reason": f"never reopened ({err})"} for a in h_obj.accepted]
        rec["state"] = "detected" if err else "undetected"
        return rec
    for a in h_obj.accepted:
        code, env, _ = h_obj.call(["revision", "show", "--revision", a["revision"]])
        res = env.get("result") or {}
        if code != 0:
            rec["lost"].append({"revision": a["revision"], "reason": f"unreadable exit {code}"})
        elif (res.get("content_hash"), res.get("score_hash")) != (a["content_hash"], a["score_hash"]):
            rec["lost"].append({"revision": a["revision"], "reason": "hash changed"})
    code, env, _ = h_obj.call(["revision", "show", "--branch", h_obj.target(op)])
    head = env.get("result") or {}
    if code == 0 and head.get("revision") == pre_head:
        rec["state"] = "consistent"  # the stopped write is absent
    elif code == 0 and pre_head in (head.get("parents") or []):
        rec["state"] = "consistent"  # fully present: a readable new head on top of the pre-stop head
    elif code != 0 and (env.get("error") or {}).get("code"):
        rec["state"] = "detected"
    else:
        rec["state"] = "undetected"
    return rec


def run_history(ctx, h, d):
    song, steps, stop_at, frac = script(SEED + h, h)
    hist = History(ctx, ctx.out_dir / "histories" / f"h{h:04d}", SEED + h, song)
    row = {"id": f"h{h:04d}", "seed": SEED + h, "song": song, "steps": [], "stop": None, "recovery": None}
    failed = start(hist, song)
    if failed:
        ctx.exclude(row["id"], failed)
        return dict(row, excluded=failed)
    for i, (op, s) in enumerate(steps, 1):
        failed = prepare_step(hist, op, s, i)
        if failed:
            ctx.exclude(row["id"], failed)
            return dict(row, excluded=failed)
        if i == stop_at:
            pre = hist.draft if op == "branch_commit" else hist.main
            moment = frac * d[op]
            code, env, dt = hist.call(hist.args(op, s, i), timeout=moment)
            killed = code is None
            row["stop"] = {"step": i, "op": op, "moment_s": moment, "killed": killed}
            if not killed:
                row["steps"].append({"op": op, "song": s, "result": hist.after(op, code, env), "duration_s": dt})
            rec = recover(hist, op, pre)
            if "excluded" in rec:
                ctx.exclude(row["id"] + "|recovery", rec["excluded"])
                return dict(row, excluded=rec["excluded"])
            if not killed:
                rec["state"] = None
            row["recovery"] = rec
            break
        code, env, dt = hist.call(hist.args(op, s, i))
        if code is None or not 0 <= code <= 10:
            ctx.exclude(row["id"], "timeout" if code is None else f"crash exit {code}")
            return dict(row, excluded="timeout" if code is None else f"crash exit {code}")
        row["steps"].append({"op": op, "song": s, "result": hist.after(op, code, env), "duration_s": dt})
    row["accepted"] = hist.accepted
    return row


def mde(n, alpha=0.05, power=0.8):
    """0.01 - p1, p1 the largest true rate the one-sided exact test detects with the given power at this n."""
    def cdf(k, p):
        return sum(math.comb(n, i) * p ** i * (1 - p) ** (n - i) for i in range(k + 1))
    kc = -1
    while cdf(kc + 1, P0) <= alpha:
        kc += 1
    if kc < 0:
        return None
    lo, hi = 0.0, P0
    for _ in range(60):
        mid = (lo + hi) / 2
        lo, hi = (mid, hi) if cdf(kc, mid) >= power else (lo, mid)
    return round(P0 - lo, 6)


def analyze(ctx):
    code, catalog = ctx.studio("release", "midigenesis_ws", ["--help"])
    ids = {c.get("id") for c in (catalog or {}).get("result", {}).get("commands", [])}
    missing = [c for c in NEEDED if c not in ids] + ([] if hasattr(ctx, "setup_project") else ["setup_project"])
    if missing:
        ctx.check("catalog", "missing", ", ".join(missing))
        return {"outcome": "not_estimable", "reason": f"missing {', '.join(missing)} (studio catalog or runner)",
                "coverage": [{"unit": f"{N_HISTORIES} histories", "status": "no_" + missing[0].replace(" ", "_")}]}
    d, cal_n = calibrate(ctx)
    if any(v is None for v in d.values()):
        return {"outcome": "not_estimable", "reason": f"calibration observed no completed {[o for o in d if d[o] is None]}",
                "coverage": [{"unit": op, "status": f"{cal_n[op]} calibration durations"} for op in OPS]}
    rows = [run_history(ctx, h, d) for h in range(N_HISTORIES)]
    (ctx.out_dir / "histories.json").write_text(json.dumps({"calibration_median_s": d, "histories": rows}, indent=1,
                                                           sort_keys=True), encoding="utf-8")
    seen = [r for r in rows if "excluded" not in r]
    killed = [r for r in seen if r["stop"]["killed"]]
    lost_rows = [r for r in seen if r["recovery"]["lost"]]
    states = [r["recovery"]["state"] for r in killed]
    times = sorted(r["recovery"]["reopen_s"] for r in killed if r["recovery"]["reopen_s"] is not None)
    lo_pw, hi_pw = stats.wilson(sum(s in ("consistent", "detected") for s in states), len(states)) if states else (None, None)
    secondary = {
        "recovery_time_s": {"n": len(times), "median": statistics.median(times) if times else None,
                            "p95": times[min(len(times) - 1, math.ceil(0.95 * len(times)) - 1)] if times else None},
        "partial_write": {"real_stops": len(states), "consistent": states.count("consistent"),
                          "detected": states.count("detected"), "undetected": states.count("undetected"),
                          "rate": (states.count("consistent") + states.count("detected")) / len(states) if states else None,
                          "wilson": [lo_pw, hi_pw] if states else None,
                          "undetected_histories": [r["id"] for r in killed if r["recovery"]["state"] == "undetected"]},
        "missed_kills": {"k": len(seen) - len(killed), "n": len(seen)},
        "stops_by_op": {op: sum(1 for r in seen if r["stop"]["op"] == op) for op in OPS},
        "calibration": {"median_s": d, "n": cal_n},
        "not_scripted": ["autosave (GUI timer)", "promote (needs an assistant candidate)"]}
    if not seen:
        return {"outcome": "not_estimable", "reason": "no history observed",
                "coverage": [{"unit": r["id"], "status": r["excluded"]} for r in rows], "secondary": secondary}
    k, n = len(lost_rows), len(seen)
    lo, hi = stats.wilson(k, n)
    p = stats.binomial_exact(k, n, P0)["p_less"]
    loss_count = sum(len(r["recovery"]["lost"]) for r in seen)
    support = p < 0.05 and loss_count == 0
    outcome = "support" if support else "contrary" if loss_count else "null"
    res = {"outcome": outcome,
           "primary": {"metric": "histories with a lost or corrupted accepted revision after one stop",
                       "estimate": k / n, "k": k, "n": n, "loss_count": loss_count, "interval": [lo, hi],
                       "interval_method": "wilson_ci", "p_raw": p,
                       "test": "exact_binomial one-sided (H1: rate < 0.01)", "p0": P0, "support_raw": support,
                       "mde": mde(n), "rule_of_three": stats.rule_of_three(k, n)["upper"] if k == 0 else None,
                       "lost": [{"history": r["id"], **x} for r in lost_rows for x in r["recovery"]["lost"]]},
           "secondary": secondary}
    if outcome == "contrary":
        res["reason"] = f"{loss_count} accepted revision(s) lost in {k} of {n} histories"
    return res
