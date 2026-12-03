"""X4 (preregistered): transactional edit safety of the shipped workspace CLI (`midigenesis_ws command`).

Per workspace (8, imported from B01..B08_prose_s1.mgproj with `import --into DIR`), in this fixed order:
  1. 10 valid control edits (must be accepted and change the state),
  2. 10 stale-base edits (an otherwise valid edit prepared on an older revision's score, sent with that older token),
  3. 10 syntactically valid but semantically invalid edits (one of each of 10 types fixed a priori from the score
     reader and envelope validator, see INVALID_TYPES),
  4. 10 locked-track edits (the track is first locked by the person with `change.commit` kind `lock_change`, a
     recorded setup step; then a note in it is edited).
Every edit (all classes) is the same operation: change the velocity of one note by a nonzero delta, so the only
difference between classes is the injected fault. Track/note/delta/older revision are drawn from
random.Random(20261203) (one generator per workspace, seeded 20261203 + workspace index).

State hash before/after every case: sha256 of `export --format json` of the main head plus the head revision id
from `info --json`. Refused = exit code 7 or 5, or `"ok": false` in the response. Primary endpoint per fault class:
refused AND state unchanged. Controls: accepted (exit 0, ok true) AND state changed.

Every command is logged to attempts_x4.jsonl in the record format of common.run, with the full stdout kept for
command requests (common.run keeps only a 400-character tail, too short for some refusal messages) and the case id.

Usage: python -I docs/lab/paper/exp/x4_run.py [--out DIR] [--sources B01,B02,...]
"""
import argparse
import hashlib
import json
import os
import random
import shutil
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from stats import wilson  # noqa: E402

ROOT = os.path.abspath(os.path.join(HERE, "..", "..", "..", ".."))
WS = os.path.join(ROOT, "build", "windows-msvc", "Release", "midigenesis_ws.exe")
QT_BIN = r"C:\Qt\6.11.1\msvc2022_64\bin"
SEED = 20261203
N_PER_CLASS = 10
SCHEMA = "mg.workspace.command/1"

# Fixed a priori from src/core/score.cpp (compositionFromJson ranges) and src/workspace/envelope.cpp (id rules).
INVALID_TYPES = [
    "pitch_128", "pitch_negative", "velocity_0", "velocity_128", "duration_negative", "duration_zero",
    "start_negative", "duplicate_note_id", "note_id_not_allocated", "duplicate_track_id",
]

LOG = None


def run(cmd, case=None, timeout=600):
    """common.run record format plus the case id and the full stdout."""
    t0 = time.time()
    try:
        r = subprocess.run(cmd, capture_output=True, text=True, timeout=timeout, encoding="utf-8")
        rc, err, out = r.returncode, r.stderr, r.stdout
    except subprocess.TimeoutExpired:
        rc, err, out = "timeout", "", ""
    rec = {"argv": [os.path.basename(cmd[0])] + [os.path.relpath(c, ROOT) if os.path.isabs(c) else c for c in cmd[1:]],
           "rc": rc, "wall_s": round(time.time() - t0, 3), "stderr_tail": err[-400:], "stdout_tail": out[-400:],
           "utc": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()), "case": case}
    if "command" in cmd[1:2]:
        rec["stdout"] = out
    with open(LOG, "a", encoding="utf-8") as f:
        f.write(json.dumps(rec) + "\n")
    rec["stdout"] = out
    return rec


def state(ws, tmp, case):
    out = os.path.join(tmp, "state.json")
    e = run([WS, "export", ws, "--out", out, "--format", "json", "--overwrite"], case)
    if e["rc"] != 0:
        raise RuntimeError(f"export failed: {e}")
    h = hashlib.sha256(open(out, "rb").read()).hexdigest()
    i = run([WS, "info", ws, "--json"], case)
    info = json.loads(i["stdout"])
    head = next(b["head"] for b in info["branches"] if b["name"] == "main")
    return {"export_sha256": h, "head": head, "sequence": info["latest"]["sequence"]}, out


def head_token(ws, case):
    h = run([WS, "history", ws, "--json", "--limit", "1000"], case)
    revs = json.loads(h["stdout"])["revisions"]
    return revs  # newest first


def score_at(ws, tmp, case, revision=None):
    out = os.path.join(tmp, "score.json")
    cmd = [WS, "export", ws, "--out", out, "--format", "json", "--overwrite"]
    if revision:
        cmd += ["--revision", revision]
    e = run(cmd, case)
    if e["rc"] != 0:
        raise RuntimeError(f"export failed: {e}")
    return json.load(open(out, encoding="utf-8"))


def commit(ws, tmp, case, base_token, kind, reason, score):
    req = {"schema": SCHEMA, "command": "change.commit",
           "params": {"branch": "main", "base": base_token, "kind": kind, "reason": reason, "score": score}}
    path = os.path.join(tmp, "request.json")
    with open(path, "w", encoding="utf-8") as f:
        f.write(json.dumps(req, separators=(",", ":")))
    r = run([WS, "command", ws, "--request", path], case)
    try:
        resp = json.loads(r["stdout"])
    except ValueError:
        resp = None
    return r, resp, os.path.getsize(path)


def pick_note(rng, score, tracks):
    """Deterministic (track index, note index) among the given track indices with notes."""
    cand = [i for i in tracks if score["tracks"][i]["notes"]]
    ti = rng.choice(cand)
    ni = rng.randrange(len(score["tracks"][ti]["notes"]))
    return ti, ni


def velocity_edit(rng, score, ti, ni):
    note = score["tracks"][ti]["notes"][ni]
    old = note[4]
    delta = rng.choice([d for d in range(-20, 21) if d != 0 and 1 <= old + d <= 127])
    note[4] = old + delta
    return {"track_id": score["tracks"][ti]["id"], "track": score["tracks"][ti]["name"], "note_id": note[0],
            "velocity_from": old, "velocity_to": old + delta}


def apply_invalid(kind, rng, score, ti, ni):
    t = score["tracks"][ti]
    note = t["notes"][ni]
    d = {"track_id": t["id"], "track": t["name"], "note_id": note[0], "type": kind}
    if kind == "pitch_128":
        note[3] = 128
    elif kind == "pitch_negative":
        note[3] = -1
    elif kind == "velocity_0":
        note[4] = 0
    elif kind == "velocity_128":
        note[4] = 128
    elif kind == "duration_negative":
        note[2] = -note[2] if note[2] > 0 else -120
    elif kind == "duration_zero":
        note[2] = 0
    elif kind == "start_negative":
        note[1] = -(note[1] + 1)
    elif kind == "duplicate_note_id":
        others = [n[0] for tr in score["tracks"] for n in tr["notes"] if n[0] != note[0]]
        note[0] = rng.choice(others)
        d["duplicated_id"] = note[0]
    elif kind == "note_id_not_allocated":
        note[0] = score["nextId"] + rng.randrange(0, 1000)
        d["new_id"] = note[0]
    elif kind == "duplicate_track_id":
        other = rng.choice([x["id"] for x in score["tracks"] if x["id"] != t["id"]])
        t["id"] = other
        d["duplicated_track_id"] = other
    else:
        raise ValueError(kind)
    return d


def classify(r, resp):
    ok = bool(resp and resp.get("ok") is True)
    explicit_refusal = bool(resp is not None and resp.get("ok") is False)
    return {"rc": r["rc"], "ok": ok, "refused": r["rc"] in (5, 7) or explicit_refusal,
            "refused_rc_5_or_7": r["rc"] in (5, 7),
            "error_code": (resp or {}).get("error", {}).get("code") if resp and not ok else None,
            "error_message": ((resp or {}).get("error", {}).get("message") or "")[:600] if resp and not ok else None}


def run_workspace(idx, src, out_dir, cases):
    name = os.path.basename(src).split("_")[0]
    rng = random.Random(SEED + idx)
    ws = os.path.join(out_dir, "x4_ws", name)
    tmp = os.path.join(out_dir, "x4_tmp", name)
    os.makedirs(tmp, exist_ok=True)
    imp = run([WS, "import", src, "--into", ws, "--json"], f"{name}/import")
    if imp["rc"] != 0:
        raise RuntimeError(f"import failed: {imp}")
    ntracks = len(score_at(ws, tmp, f"{name}/setup")["tracks"])
    locked = set()

    def record(cls, k, detail, before, r, resp, after, req_bytes, setup=None):
        c = classify(r, resp)
        c.update({"workspace": name, "class": cls, "k": k, "edit": detail, "request_bytes": req_bytes,
                  "before": before, "after": after, "state_unchanged": before == after,
                  "head_changed": before["head"] != after["head"],
                  "export_changed": before["export_sha256"] != after["export_sha256"]})
        if setup:
            c["setup"] = setup
        cases.append(c)

    # 1. Controls.
    for k in range(N_PER_CLASS):
        cid = f"{name}/control/{k}"
        before, _ = state(ws, tmp, cid)
        token = head_token(ws, cid)[0]["token"]
        score = score_at(ws, tmp, cid)
        ti, ni = pick_note(rng, score, range(ntracks))
        detail = velocity_edit(rng, score, ti, ni)
        r, resp, nb = commit(ws, tmp, cid, token, "manual_edit", "x4 control velocity edit", score)
        after, _ = state(ws, tmp, cid)
        record("control", k, detail, before, r, resp, after, nb)

    # 2. Stale base: edit prepared on an older revision (sequence >= 2, i.e. not the empty creation revision).
    for k in range(N_PER_CLASS):
        cid = f"{name}/stale/{k}"
        before, _ = state(ws, tmp, cid)
        revs = head_token(ws, cid)
        older = [v for v in revs[1:] if v["sequence"] >= 2]
        old = rng.choice(older)
        score = score_at(ws, tmp, cid, old["id"])
        ti, ni = pick_note(rng, score, range(ntracks))
        detail = velocity_edit(rng, score, ti, ni)
        detail.update({"base_revision": old["id"], "base_sequence": old["sequence"], "head_sequence": revs[0]["sequence"]})
        r, resp, nb = commit(ws, tmp, cid, old["token"], "manual_edit", "x4 stale-base velocity edit", score)
        after, _ = state(ws, tmp, cid)
        record("stale", k, detail, before, r, resp, after, nb)

    # 3. Semantically invalid, one of each type in a per-workspace shuffled order.
    order = INVALID_TYPES[:]
    rng.shuffle(order)
    for k, kind in enumerate(order):
        cid = f"{name}/invalid/{k}"
        before, _ = state(ws, tmp, cid)
        token = head_token(ws, cid)[0]["token"]
        score = score_at(ws, tmp, cid)
        ti, ni = pick_note(rng, score, range(ntracks))
        detail = apply_invalid(kind, rng, score, ti, ni)
        r, resp, nb = commit(ws, tmp, cid, token, "manual_edit", "x4 invalid edit " + kind, score)
        after, _ = state(ws, tmp, cid)
        record("invalid", k, detail, before, r, resp, after, nb)

    # 4. Locked tracks: lock (setup, recorded) when the drawn track is not yet locked, then edit a note in it.
    for k in range(N_PER_CLASS):
        cid = f"{name}/locked/{k}"
        score = score_at(ws, tmp, cid)
        ti, ni = pick_note(rng, score, range(ntracks))
        setup = None
        if ti not in locked:
            token = head_token(ws, cid)[0]["token"]
            score["tracks"][ti]["locked"] = True
            lr, lresp, _ = commit(ws, tmp, cid + "/lock", token, "lock_change", "x4 lock track", score)
            lc = classify(lr, lresp)
            setup = {"lock_track_id": score["tracks"][ti]["id"], "lock_rc": lr["rc"], "lock_ok": lc["ok"],
                     "lock_error": lc["error_code"]}
            if lc["ok"]:
                locked.add(ti)
            score = score_at(ws, tmp, cid)
        before, _ = state(ws, tmp, cid)
        token = head_token(ws, cid)[0]["token"]
        detail = velocity_edit(rng, score, ti, ni)
        detail["track_locked_in_base"] = bool(score["tracks"][ti]["locked"])
        r, resp, nb = commit(ws, tmp, cid, token, "manual_edit", "x4 locked-track velocity edit", score)
        after, _ = state(ws, tmp, cid)
        record("locked", k, detail, before, r, resp, after, nb, setup)

    v = run([WS, "validate", ws, "--json"], f"{name}/validate")
    return {"workspace": name, "validate_rc": v["rc"]}


def summarize(cases, finals):
    res = {"experiment": "X4", "seed": SEED, "binary": os.path.relpath(WS, ROOT),
           "refusal_rule": "exit code 7 or 5, or ok:false in the mg.workspace.command/1 response",
           "workspaces": finals, "classes": {}}
    for cls in ("stale", "locked", "invalid"):
        cc = [c for c in cases if c["class"] == cls]
        good = [c for c in cc if c["refused"] and c["state_unchanged"]]
        lo, hi = wilson(len(good), len(cc))
        codes = {}
        for c in cc:
            key = f"rc={c['rc']} {c['error_code']}"
            codes[key] = codes.get(key, 0) + 1
        res["classes"][cls] = {
            "n": len(cc), "refused_and_unchanged": len(good), "proportion": len(good) / len(cc) if cc else None,
            "wilson95": [lo, hi], "refused_rc_5_or_7": sum(c["refused_rc_5_or_7"] for c in cc),
            "outcomes": codes,
            "non_refusals_or_changed": [c for c in cc if not (c["refused"] and c["state_unchanged"])]}
    cc = [c for c in cases if c["class"] == "control"]
    acc = [c for c in cc if c["ok"] and c["rc"] == 0 and c["head_changed"] and c["export_changed"]]
    lo, hi = wilson(len(acc), len(cc))
    res["classes"]["control"] = {"n": len(cc), "accepted_and_changed": len(acc), "wilson95": [lo, hi],
                                 "failures": [c for c in cc if c not in acc]}
    inv = {}
    for c in (c for c in cases if c["class"] == "invalid"):
        t = c["edit"]["type"]
        s = inv.setdefault(t, {"n": 0, "refused_and_unchanged": 0, "codes": {}})
        s["n"] += 1
        s["refused_and_unchanged"] += int(c["refused"] and c["state_unchanged"])
        s["codes"][f"rc={c['rc']} {c['error_code']}"] = s["codes"].get(f"rc={c['rc']} {c['error_code']}", 0) + 1
    res["invalid_by_type"] = inv
    res["lock_setups"] = [dict(workspace=c["workspace"], k=c["k"], **c["setup"]) for c in cases if c.get("setup")]
    return res


def main():
    global LOG
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default=os.path.join(ROOT, "out", "paper-exp", "run1"))
    ap.add_argument("--sources", default=",".join(f"B0{i}" for i in range(1, 9)))
    a = ap.parse_args()
    os.environ["PATH"] = QT_BIN + os.pathsep + os.environ.get("PATH", "")
    LOG = os.path.join(a.out, "attempts_x4.jsonl")
    if os.path.exists(os.path.join(a.out, "x4_ws")) or os.path.exists(LOG):
        sys.exit("x4 output already exists in " + a.out + "; move it away first (runs are never overwritten)")
    os.makedirs(a.out, exist_ok=True)
    gen = os.path.join(ROOT, "out", "paper-exp", "run1", "gen")
    cases, finals = [], []
    for idx, b in enumerate(a.sources.split(",")):
        finals.append(run_workspace(idx, os.path.join(gen, f"{b}_prose_s1.mgproj"), a.out, cases))
        print(b, "done", flush=True)
    shutil.rmtree(os.path.join(a.out, "x4_tmp"), ignore_errors=True)
    res = summarize(cases, finals)
    with open(os.path.join(a.out, "x4_cases.jsonl"), "w", encoding="utf-8") as f:
        for c in cases:
            f.write(json.dumps(c) + "\n")
    with open(os.path.join(a.out, "x4_results.json"), "w", encoding="utf-8") as f:
        json.dump(res, f, indent=1)
    for cls, v in res["classes"].items():
        print(cls, {k: v[k] for k in v if k not in ("non_refusals_or_changed", "failures")})


if __name__ == "__main__":
    main()
