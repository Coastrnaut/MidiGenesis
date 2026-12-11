"""Protocol O analysis: F (frozen M3) vs O (optimised v2) and O vs O-min (tools off). MIDI lane, exploratory.

Pre-specified in midi-frozen-vs-optimised-draft.md (sections 2 and 5, amendments O1-O8) and rulings-2026-12-10.md
sections 33, 34 (G1-G5, O-a..O-h, O-g form guard), 36 (Newcombe method 10), 39, 42, 43 and 47.
Field layout: tests/tools/real_validation.cpp cmdAiSong at 65bcd68d7 (base a5e6992e2), read with git show.

Usage:  python -I -B o_analysis.py --f-root <M3 folder> --o-root <O folder> --md out.md --json out.json
        [--f-songs-root DIR] [--o-songs-root DIR] [--rc FILE] [--reasons FILE] [--order FILE]
        [--f-pattern "{brief}-s{seed}"] [--o-pattern "p{pair:02d}_{brief}_s{seed}_{arm}"]

A cell is (arm, pair). Attempt n >= 2 of a cell is "<folder>-a<n>"; the cell's outcome is its last attempt that reached
the model (wire_log_totals input + output tokens > 0; G2, section 43 item 7).
"""
import argparse
import hashlib
import json
import math
import os
import statistics

LABEL_O = "optimised build v2 65bcd68d7, MIDI lane exploratory comparison O; not RC1, not evidence of record"
LABEL_OMIN = "exploratory tools-off pilot on development briefs; not RC1, not confirmatory"  # O6 item 4, rulings 42
Z90 = 1.644854
ORDER_SHA256_LF = "6411c6e30ae2a589acdca21ddb7609fff3afe7d20145829d157364fcb1e7ef80"  # rulings 43, b30 section 3
PLAN_MAX = 8192  # section 43 item 2: the plan limit stays as in M3's command
COMMON = {"max_tokens": PLAN_MAX, "effort": "high"}
PRESET = {"role_max_tokens": 4096, "session_output_tokens": 65536, "aisong_repairs": 5}  # section 43 item 1
ARM_SETTINGS = {"F": dict(COMMON, role_tools=None, aisong_repairs=None),
                "O": dict(COMMON, **PRESET, role_tool_turns=32, role_tools=None),
                "Omin": dict(COMMON, **PRESET, role_tool_turns=0, role_tools="off")}  # O6, rulings 39 and 47
DURATION_S = 180  # --duration 180 (section 5); length tolerance +-20% (O-g ruling 2)
BILLING = ("credit balance is too low", "reached your specified api usage limits")
TRANSPORT_KINDS = ("overloaded", "server_error", "timeout", "network", "rate_limited")
PLAN_STOP_CODES = ("provider.max_tokens", "response.truncated")  # O1: the 8192 plan stop carries either code (b6)
PC = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}

# Stated form per brief, file order of m-batch-briefs-v1.txt (sha256 76e4d18c...6994), from agents-1210b/b12 with the
# O-g rulings: (id, key, tempo, metre, section count low, high or None for "or more").
BRIEFS = [
    ("lofi-1", "F major", 74, "4/4", 5, 5), ("pop-1", "C major", 112, "4/4", 8, 9),
    ("house-1", "A minor", 122, "4/4", 5, 5), ("ambient-1", "D major", 64, "4/4", 3, 3),
    ("funk-1", "E minor", 104, "4/4", 5, 5), ("jazz-1", "B-flat major", 80, "4/4", 3, 4),
    ("cinematic-1", "C minor", 90, "4/4", 4, 4), ("synthwave-1", "F-sharp minor", 100, "4/4", 5, 5),
    ("rock-1", "G major", 120, "4/4", 7, 7), ("dnb-1", "E-flat minor", 174, "4/4", 5, 5),
    ("reggae-1", "A major", 76, "4/4", 5, 5), ("folk-1", "D major", 96, "3/4", 8, 8),
    ("techno-1", "G minor", 128, "4/4", 5, 5), ("rnb-1", "E-flat major", 86, "4/4", 8, 8),
    ("latin-1", "A minor", 98, "4/4", 5, 6), ("trap-1", "C-sharp minor", 140, "4/4", 5, 5),
    ("waltz-1", "A-flat major", 84, "3/4", 4, 4), ("chiptune-1", "C major", 150, "4/4", 4, None),
    ("gospel-1", "B-flat major", 92, "4/4", 4, 5), ("idm-1", "D minor", 92, "4/4", 4, 4),
]


def pairs():
    """Pairs 1-40: brief file order, seed 4 then seed 5 (O-f)."""
    return [{"pair": 2 * i + k + 1, "brief": b[0], "seed": 4 + k, "form": b} for i, b in enumerate(BRIEFS) for k in (0, 1)]


def order_rows():
    """The 80 order rows position|pair|brief|seed|arm: odd pairs run O first, even pairs O-min first (O5, O-f)."""
    rows = []
    for p in pairs():
        arms = ["O", "Omin"] if p["pair"] % 2 else ["Omin", "O"]
        for a in arms:
            rows.append(f"{len(rows) + 1}|{p['pair']}|{p['brief']}|{p['seed']}|{a}")
    return rows


def key_of(text):
    """'B-flat major' or 'Bb major' -> (pitch class, scale)."""
    name, scale = text.rsplit(" ", 1)
    pc = PC[name[0].upper()] + (-1 if name[1:] in ("-flat", "b") else 1 if name[1:] in ("-sharp", "#") else 0)
    return pc % 12, scale


# ---------------- Standard MIDI file facts (form guard) ----------------

def varlen(b, i):
    v = 0
    while True:
        c = b[i]
        i += 1
        v = (v << 7) | (c & 0x7F)
        if c < 0x80:
            return v, i


def midi_facts(path):
    """First tempo (BPM), metre and key at tick 0, and the last note end in seconds (tempo map applied)."""
    b = open(path, "rb").read()
    if b[:4] != b"MThd":
        raise ValueError("not a MIDI file")
    ntrk, ppq = int.from_bytes(b[10:12], "big"), int.from_bytes(b[12:14], "big")
    i, tempos, metre, key, keytext, last = 14, [], None, None, None, 0
    for _ in range(ntrk):
        end = i + 8 + int.from_bytes(b[i + 4:i + 8], "big")
        i, tick, status = i + 8, 0, 0
        while i < end:
            dt, i = varlen(b, i)
            tick += dt
            if b[i] & 0x80:
                status, i = b[i], i + 1
            if status == 0xFF:
                kind, (n, i) = b[i], varlen(b, i + 1)
                data, i = b[i:i + n], i + n
                if kind == 0x51:
                    tempos.append((tick, int.from_bytes(data, "big")))
                elif kind == 0x58 and tick == 0 and metre is None:
                    metre = f"{data[0]}/{2 ** data[1]}"
                elif kind == 0x59 and tick == 0 and key is None:
                    major_pc = (int.from_bytes(data[:1], "big", signed=True) * 7) % 12
                    key = ((major_pc + 9) % 12, "minor") if data[1] else (major_pc, "major")
                elif kind == 0x01 and tick == 0 and data.startswith(b"mg:key "):
                    keytext = key_of(data[7:].decode("ascii"))
            elif status in (0xF0, 0xF7):
                n, i = varlen(b, i)
                i += n
            else:
                hi = status & 0xF0
                d = b[i:i + (1 if hi in (0xC0, 0xD0) else 2)]
                i += len(d)
                if hi == 0x80 or (hi == 0x90 and d[1] == 0):
                    last = max(last, tick)
        i = end
    tempos = sorted(tempos) or [(0, 500000)]
    if tempos[0][0] > 0:
        tempos.insert(0, (0, 500000))  # no tempo at tick 0: 120 qpm
    secs, prev_tick, prev_us = 0.0, 0, tempos[0][1]
    for t, us in tempos[1:] + [(None, None)]:
        stop = last if t is None or t > last else t
        secs += (stop - prev_tick) * prev_us / ppq / 1e6
        if t is None or t > last:
            break
        prev_tick, prev_us = t, us
    return {"bpm": 60e6 / tempos[0][1], "metre": metre or "4/4", "key": list(keytext or key or (0, "major")),
            "seconds": secs}


def form_guard(form, sections, facts):
    """O-g: sections by count in the stated range; length 144-216 s to the last note end; key, tempo, metre exact."""
    _, key, bpm, metre, lo, hi = form
    if facts is None:
        return {"measured": False}
    r = {"measured": True, "sections": sections, "sections_within": sections is not None and lo <= sections and
         (hi is None or sections <= hi), "seconds": round(facts["seconds"], 3),
         "length_within": 0.8 * DURATION_S <= facts["seconds"] <= 1.2 * DURATION_S,
         "key_match": tuple(facts["key"]) == key_of(key), "tempo_match": abs(facts["bpm"] - bpm) < 0.01,
         "metre_match": facts["metre"] == metre}
    r["all_within"] = all(r[k] for k in ("sections_within", "length_within", "key_match", "tempo_match", "metre_match"))
    return r


# ---------------- Reading one cell ----------------

def read_json(path):
    with open(path, encoding="utf-8") as f:
        return json.load(f)


def read_wire(path):
    if not os.path.exists(path):
        return []
    with open(path, encoding="utf-8") as f:
        return [json.loads(x) for x in f if x.strip()]


def tokens_of(res):
    t = res.get("wire_log_totals", {})
    return t.get("input_tokens", 0) + t.get("output_tokens", 0)


def attempts(root, folder):
    out = []
    for n in range(1, 10):
        name = folder if n == 1 else f"{folder}-a{n}"
        d = os.path.join(root, name)
        if os.path.isdir(d):
            rp = os.path.join(d, "result.json")
            out.append((name, read_json(rp) if os.path.exists(rp) else None, read_wire(os.path.join(d, "wire.jsonl"))))
    return out


def booked_not_billed(wire):
    """Worst case of dispatches refused before any token (booked, not billed; G5, section 31(c))."""
    res = {w["id"]: w for w in wire if w.get("event") == "result"}
    return sum(w.get("worst_usd", 0.0) for w in wire if w.get("event") == "dispatch" and w["id"] in res
               and res[w["id"]].get("charged_usd", 0) == 0
               and res[w["id"]].get("input_tokens", 0) + res[w["id"]].get("output_tokens", 0) == 0)


def derived_rc(res, folder):
    """rc as cmdAiSong returns it: 0 needs the final block, a session not failed, no wire halt and no preset change;
    a failed keep-copy verify gives 4."""
    if "final" not in res or res.get("generation", {}).get("status") == "failed" or res.get("wire", {}).get("halted") \
            or res.get("preset_changed_during_run"):
        return 3
    kc = os.path.join(folder, "keep-copy.json")
    if os.path.exists(kc) and not read_json(kc).get("verified", False):
        return 4
    return 0


def indexed_mid(songs_root, res, brief, seed):
    """O-d: the song's .mid is listed in its run's index.csv and its sha256 re-checks. Returns (ok, path, note)."""
    folder = res.get("final", {}).get("songs_folder")
    if not folder or songs_root is None:
        return False, None, "no songs folder"
    index = os.path.join(songs_root, folder, "index.csv")
    if not os.path.exists(index):
        return False, None, "no index.csv"
    with open(index, encoding="utf-8") as f:
        head, *rows = [ln.rstrip("\n").split(",") for ln in f if ln.strip()]
    rows = [dict(zip(head, r)) for r in rows]
    hits = [r for r in rows if r.get("kind") == "midi" and r.get("unit") == brief and r.get("seed") == str(seed)]
    if len(hits) != 1:
        return False, None, f"{len(hits)} index rows for {brief} seed {seed}"
    path = os.path.join(songs_root, folder, hits[0]["file"])
    if not os.path.exists(path):
        return False, None, "indexed .mid missing"
    if hashlib.sha256(open(path, "rb").read()).hexdigest() != hits[0].get("sha256"):
        return False, path, "sha256 mismatch"
    return True, path, ""


def config_problem(arm, p, res):
    bad = [f"{k}={res.get(k)} (want {v})" for k, v in ARM_SETTINGS[arm].items() if res.get(k) != v]
    if "seed" in res and res["seed"] != p["seed"]:
        bad.append(f"seed={res['seed']} (want {p['seed']})")
    bid = res.get("brief", {}).get("id")
    if (bid is not None or arm != "F") and bid != p["brief"]:
        bad.append(f"brief.id={bid} (want {p['brief']})")
    dur = res.get("brief", {}).get("duration_seconds")
    if dur is not None and dur != DURATION_S:
        bad.append(f"brief.duration_seconds={dur} (want {DURATION_S})")
    return "; ".join(bad)


def song_fields(res, wire):
    """Process fields of one analysable attempt (section 5 secondaries, O3 item 3)."""
    g, plan = res.get("generation", {}), res.get("plan", {})
    codes = [e.rsplit(": ", 1)[-1].strip() for e in g.get("tool_loop_failures", [])]
    passes = plan.get("passes", [])
    sent_for_repair = [c for ps in passes[:-1] for c in ps.get("reason_codes", [])]
    out_tokens = plan.get("provenance", {}).get("outputTokens")
    return {"plan_status": plan.get("status", ""), "plan_failure_code": plan.get("failure_code", ""),
            "plan_output_tokens": out_tokens, "repairs_used": res.get("repair_passes_used", 0),
            "plan_repair_turns": plan.get("provenance", {}).get("repairTurns", 0),
            "repair_reason_codes": sent_for_repair, "tool_calls": g.get("tool_calls", 0),
            "tool_loops": g.get("tool_loops", 0), "loop_limit": codes.count("tool.loop_limit"),
            "truncated": codes.count("response.truncated"), "budget_tokens": codes.count("budget.tokens"),
            "approval_refusals": g.get("proposals", {}).get("refused", 0),
            "sections": res.get("final", {}).get("sections"), "metrics": res.get("final", {}).get("metrics", {}).get("values", {}),
            "usd": res.get("wire_log_totals", {}).get("charged_usd", 0.0), "wall_ms": res.get("wall_ms", 0)}


def classify(res, wire, complete):
    """Why an analysable attempt is not complete (O1, O-b, G4). Operational classes leave the primary."""
    if complete:
        return "complete", False
    fails = [w for w in wire if w.get("event") == "result" and not w.get("ok", True)]
    msgs = " ".join(str(w.get("failure_message", "")).lower() for w in fails)
    plan = res.get("plan", {})
    if res.get("wire_log_totals", {}).get("refused_by_cap", 0) > 0:
        return "cap stop inside the song (G4: operational)", True
    if any(b in msgs for b in BILLING) or any(w.get("failure_kind") == "spend_limit" for w in fails):
        return "key refusal inside the song after tokens (G4: operational)", True
    if plan.get("status") == "refused":
        return "plan refused", False
    if plan.get("status") == "provider_failed" and plan.get("failure_code") in PLAN_STOP_CODES:
        return "plan provider max-tokens stop", False
    last = [w for w in fails if w.get("failure_code") != "response.truncated"][-1:]
    if last and last[0].get("failure_kind") in TRANSPORT_KINDS:
        return "transport failure after tokens", False
    return "not complete (other)", False


def analyse_cell(arm, p, root, pattern, songs_root, rcs, reasons):
    folder = pattern.format(pair=p["pair"], brief=p["brief"], seed=p["seed"], arm=arm)
    tries = attempts(root, folder) if root else []
    reached = [t for t in tries if t[1] is not None and tokens_of(t[1]) > 0]
    used = reached[-1] if reached else None
    c = {"arm": arm, "pair": p["pair"], "brief": p["brief"], "seed": p["seed"], "folder": folder,
         "attempts_found": [t[0] for t in tries], "used": used[0] if used else None,
         "booked_not_billed_usd": sum(booked_not_billed(t[2]) for t in tries if t is not used),
         "missing": None, "status": None, "operational": False, "rc": None, "rc_source": None, "rc_derived": None,
         "song": None, "form": None, "mid_note": ""}
    if not tries:
        c["missing"] = "no folder: " + reasons.get((arm, p["pair"]), "not run (reason not given)")
        return c
    if used is None:
        c["missing"] = "no attempt reached the model (0-token refusals only; O-c / section 43 item 7)"
        return c
    name, res, wire = used
    if problem := config_problem(arm, p, res):
        c["missing"] = "configuration does not match protocol O: " + problem
        return c
    c["rc_derived"] = derived_rc(res, os.path.join(root, name))
    c["rc"], c["rc_source"] = (rcs[name], "rc file") if name in rcs else (c["rc_derived"], "derived")
    ok_mid, mid, c["mid_note"] = indexed_mid(songs_root, res, p["brief"], p["seed"])
    committed = res.get("final", {}).get("committed") is True
    c["status"], c["operational"] = classify(res, wire, c["rc"] == 0 and committed and ok_mid)  # O-d
    if c["status"] == "not complete (other)":
        c["status"] += f": rc {c['rc']}, committed {committed}, indexed .mid {ok_mid} {c['mid_note']}".rstrip()
    c["song"] = song_fields(res, wire)
    if c["status"] == "complete":
        c["form"] = form_guard(p["form"], c["song"]["sections"], midi_facts(mid))
    return c


# ---------------- Newcombe 1998 paired interval (rulings 36) ----------------

def wilson(x, n, z):
    p, z2 = x / n, z * z
    mid, half = p + z2 / (2 * n), z * math.sqrt(p * (1 - p) / n + z2 / (4 * n * n))
    return (mid - half) / (1 + z2 / n), (mid + half) / (1 + z2 / n)


def newcombe(e, f, g, h, z=Z90, method=10):
    """(f - g)/n with Newcombe's method 10 (phi numerator max(eh - fg - n/2, 0) when eh > fg) or method 8 (plain phi);
    phi = 0 when a margin product is 0; negative phi used as computed. None when n = 0."""
    n = e + f + g + h
    if n == 0:
        return None
    p1, p2 = (e + f) / n, (e + g) / n
    (l1, u1), (l2, u2) = wilson(e + f, n, z), wilson(e + g, n, z)
    den, num = (e + f) * (g + h) * (e + g) * (f + h), e * h - f * g
    if method == 10 and num > 0:
        num = max(num - n / 2, 0)
    phi = num / math.sqrt(den) if den else 0.0
    delta = math.sqrt(max((p1 - l1) ** 2 - 2 * phi * (p1 - l1) * (u2 - p2) + (u2 - p2) ** 2, 0))
    eps = math.sqrt(max((u1 - p1) ** 2 - 2 * phi * (u1 - p1) * (p2 - l2) + (p2 - l2) ** 2, 0))
    return {"estimate": p1 - p2, "lower": p1 - p2 - delta, "upper": p1 - p2 + eps, "phi": phi, "n": n}


def table(rows):
    """rows: (first complete, second complete) -> e, f, g, h."""
    return [sum(a and b for a, b in rows), sum(a and not b for a, b in rows),
            sum(b and not a for a, b in rows), sum(not a and not b for a, b in rows)]


def contrast(first, second, cells):
    """Paired completion, first minus second, over pairs where both cells are analysable and not operational."""
    prim, s_transport, s_g4, missing = [], [], [], []
    for p in pairs():
        a, b = cells[(first, p["pair"])], cells[(second, p["pair"])]
        why = [f"{x['arm']}: {x['missing'] or x['status']}" for x in (a, b) if x["missing"] or x["operational"]]
        if not any(x["missing"] for x in (a, b)):  # G4 sensitivity: operational cells counted not complete
            s_g4.append((a["status"] == "complete", b["status"] == "complete"))
        if why:
            missing.append({"pair": p["pair"], "brief": p["brief"], "seed": p["seed"], "reasons": why})
            continue
        pr = (a["status"] == "complete", b["status"] == "complete")
        prim.append(pr)
        if "transport" not in a["status"] + b["status"]:  # O-b sensitivity: pairs with a transport end left out
            s_transport.append(pr)
    out = {"first": first, "second": second, "missing_pairs": missing}
    for name, rows in (("primary", prim), ("sens_without_transport_pairs", s_transport), ("sens_g4_as_not_complete", s_g4)):
        t = table(rows)
        out[name] = {"cells_efgh": t, "n": sum(t), "method10_90": newcombe(*t, method=10), "method8_90": newcombe(*t, method=8)}
    return out


def order_position(cells):
    """O-T7: completion of O and O-min by position within the pair (odd pairs O first), analysable cells only."""
    pos = {"first": [0, 0], "second": [0, 0]}
    for p in pairs():
        for arm in ("O", "Omin"):
            c = cells[(arm, p["pair"])]
            if c["missing"] or c["operational"]:
                continue
            k = "first" if (arm == "O") == (p["pair"] % 2 == 1) else "second"
            pos[k][0] += c["status"] == "complete"
            pos[k][1] += 1
    return pos


def per_arm(arm, cells):
    cs = [cells[(arm, p["pair"])] for p in pairs()]
    an = [c for c in cs if c["song"] is not None]
    done = [c for c in an if c["status"] == "complete"]
    s = [c["song"] for c in an]
    forms = [c["form"] for c in done if c["form"] and c["form"]["measured"]]
    toks = [x["plan_output_tokens"] for x in s if x["plan_output_tokens"] is not None]

    def m(xs):
        return statistics.mean(xs) if xs else None
    return {"arm": arm, "cells": len(cs), "attempt_folders": sum(len(c["attempts_found"]) for c in cs),
            "missing": sum(c["missing"] is not None for c in cs), "analysable": len(an),
            "operational": sum(c["operational"] for c in an), "complete": len(done),
            "plan_refused": sum(c["status"] == "plan refused" for c in an),
            "plan_max_tokens_stop": sum(c["status"] == "plan provider max-tokens stop" for c in an),
            "transport": sum(c["status"] == "transport failure after tokens" for c in an),
            "repairs_mean": m([x["repairs_used"] for x in s]), "repairs_max": max([x["repairs_used"] for x in s], default=None),
            "plan_repair_turns_mean": m([x["plan_repair_turns"] for x in s]),
            "tool_calls_mean": m([x["tool_calls"] for x in s]), "tool_calls_max": max([x["tool_calls"] for x in s], default=None),
            "plan_tokens_median": statistics.median(toks) if toks else None, "plan_tokens_max": max(toks, default=None),
            "plan_tokens_at_8192": sum(t >= PLAN_MAX for t in toks),
            "loop_limit": sum(x["loop_limit"] for x in s), "truncated": sum(x["truncated"] for x in s),
            "budget_tokens": sum(x["budget_tokens"] for x in s), "approval_refusals": sum(x["approval_refusals"] for x in s),
            "form_measured": len(forms), "form_all_within": sum(f["all_within"] for f in forms),
            "form_parts": {k: sum(f[k] for f in forms) for k in ("sections_within", "length_within", "key_match",
                                                                   "tempo_match", "metre_match")},
            "usd_mean": m([x["usd"] for x in s]), "usd_max": max([x["usd"] for x in s], default=None),
            "usd_sum": sum(x["usd"] for x in s), "booked_not_billed_usd": sum(c["booked_not_billed_usd"] for c in cs),
            "wall_s_mean": m([x["wall_ms"] / 1000 for x in s]),
            "rc_derived_used": sum(c["rc_source"] == "derived" for c in an),
            "rc_mismatch": [c["pair"] for c in an if c["rc_source"] == "rc file" and c["rc"] != c["rc_derived"]],
            "repair_reason_codes": sorted({k for x in s for k in x["repair_reason_codes"]})}


def f_failures_completed_by_o(cells):
    """O-T5: F not complete and O complete in the same pair, with O's process fields."""
    out = []
    for p in pairs():
        f, o = cells[("F", p["pair"])], cells[("O", p["pair"])]
        if f["song"] and o["song"] and f["status"] != "complete" and o["status"] == "complete":
            out.append({"pair": p["pair"], "brief": p["brief"], "seed": p["seed"], "f_status": f["status"],
                        "o_repairs": o["song"]["repairs_used"], "o_plan_tokens": o["song"]["plan_output_tokens"],
                        "o_tool_calls": o["song"]["tool_calls"]})
    return out


def metric_profile(cells):
    """O3 item 2 / O-T6: paired O - F differences of the studio metrics over complete pairs; descriptive only."""
    diffs = {}
    for p in pairs():
        f, o = cells[("F", p["pair"])], cells[("O", p["pair"])]
        if f["status"] == "complete" and o["status"] == "complete":
            for k in set(f["song"]["metrics"]) & set(o["song"]["metrics"]):
                diffs.setdefault(k, []).append(o["song"]["metrics"][k] - f["song"]["metrics"][k])
    return {"metrics_looked_at": len(diffs),
            "rows": [{"metric": k, "n_pairs": len(v), "median_o_minus_f": statistics.median(v)} for k, v in sorted(diffs.items())]}


def read_kv(path, n):
    out = {}
    if path:
        with open(path, encoding="utf-8") as f:
            for ln in f:
                if ln.strip() and not ln.startswith("#"):
                    out[tuple(ln.rstrip("\n").split("|", n)[:n])] = ln.rstrip("\n").split("|", n)[n]
    return out


def analyse(a):
    rcs = {k[0]: int(v) for k, v in read_kv(a.rc, 1).items()}
    reasons = {(k[0], int(k[1])): v for k, v in read_kv(a.reasons, 2).items()}
    cells = {}
    for p in pairs():
        cells[("F", p["pair"])] = analyse_cell("F", p, a.f_root, a.f_pattern, a.f_songs_root or a.f_root, rcs, reasons)
        for arm in ("O", "Omin"):
            cells[(arm, p["pair"])] = analyse_cell(arm, p, a.o_root, a.o_pattern, a.o_songs_root or a.o_root, rcs, reasons)
    gen = "\n".join(order_rows()) + "\n"
    order = {"generated_sha256": hashlib.sha256(gen.encode()).hexdigest(), "expected_sha256": ORDER_SHA256_LF}
    if a.order:
        raw = open(a.order, "rb").read().replace(b"\r\n", b"\n")
        data = b"".join(ln for ln in raw.splitlines(keepends=True) if not ln.startswith(b"#"))
        order["file_sha256_lf_data_rows"] = hashlib.sha256(data).hexdigest()
    return {"labels": {"O": LABEL_O, "Omin": LABEL_OMIN}, "order": order,
            "inputs": {"f_root": os.path.basename(os.path.normpath(a.f_root)), "o_root": os.path.basename(os.path.normpath(a.o_root)),
                       "f_pattern": a.f_pattern, "o_pattern": a.o_pattern},
            "cells": [cells[k] for k in sorted(cells, key=lambda k: (k[1], k[0]))],
            "f_vs_o": contrast("O", "F", cells), "o_vs_omin": contrast("O", "Omin", cells),
            "order_position": order_position(cells), "per_arm": [per_arm(x, cells) for x in ("F", "O", "Omin")],
            "f_failures_completed_by_o": f_failures_completed_by_o(cells), "metric_profile": metric_profile(cells)}


# ---------------- Markdown ----------------

def fmt(x, d=4):
    return "n/a" if x is None else ("yes" if x else "no") if isinstance(x, bool) else f"{x:.{d}f}" if isinstance(x, float) else str(x)


def ci(r):
    return "not estimable" if r is None else f"{r['estimate']:+.4f} ({r['lower']:.6f}, {r['upper']:.6f}), phi {r['phi']:.6f}"


def contrast_md(title, c, label):
    first, second = c["first"], c["second"]
    e, f, g, h = c["primary"]["cells_efgh"]
    L = [f"## {title}", "", f"Label: {label}", "",
         f"| | {second} complete | {second} not complete | Total |", "|---|---|---|---|",
         f"| {first} complete | {e} | {f} | {e + f} |", f"| {first} not complete | {g} | {h} | {g + h} |",
         f"| Total | {e + g} | {f + h} | {e + f + g + h} |", "",
         f"| Row | e, f, g, h | n | {first} minus {second}, 90% Newcombe method 10 | Method 8 (sensitivity) |", "|---|---|---|---|---|"]
    for k, name in (("primary", "Primary"), ("sens_without_transport_pairs", "O-b: pairs with a transport failure left out"),
                    ("sens_g4_as_not_complete", "G4: in-song cap or key refusals counted not complete")):
        r = c[k]
        L.append(f"| {name} | {', '.join(map(str, r['cells_efgh']))} | {r['n']} | {ci(r['method10_90'])} | {ci(r['method8_90'])} |")
    L += ["", "Missing pairs (not in the primary):" + (" none" if not c["missing_pairs"] else "")]
    L += [f"- pair {m['pair']} ({m['brief']} s{m['seed']}): " + "; ".join(m["reasons"]) for m in c["missing_pairs"]]
    return L + [""]


def markdown(r):
    L = ["# Protocol O analysis (MIDI lane, exploratory; not RC1, not evidence of record)", "",
         f"F root `{r['inputs']['f_root']}` ({r['inputs']['f_pattern']}); O root `{r['inputs']['o_root']}` "
         f"({r['inputs']['o_pattern']}). Order: generated sha256 {r['order']['generated_sha256']}, expected "
         f"{r['order']['expected_sha256']}, file {r['order'].get('file_sha256_lf_data_rows', 'not given')}.", ""]
    L += contrast_md("O-T1. F vs O (primary): paired completion, O minus F", r["f_vs_o"], r["labels"]["O"])
    L += contrast_md("O-T2. O vs O-min (separate exploratory contrast; never pooled with O-T1): O minus O-min",
                     r["o_vs_omin"], r["labels"]["Omin"])
    L += ["## O-T3. Cells not analysable or operational", "", "| Arm | Pair | Brief | Seed | Reason | Attempts found |",
          "|---|---|---|---|---|---|"]
    L += [f"| {c['arm']} | {c['pair']} | {c['brief']} | {c['seed']} | {c['missing'] or c['status']} | "
          f"{', '.join(c['attempts_found']) or 'none'} |" for c in r["cells"] if c["missing"] or c["operational"]]
    cols = [("cells", "Cells"), ("attempt_folders", "Attempt folders"), ("missing", "Missing"), ("analysable", "Analysable"),
            ("operational", "Operational (G4)"), ("complete", "Complete"), ("plan_refused", "Plan refused"),
            ("plan_max_tokens_stop", "Plan max-tokens stop"), ("transport", "Transport failure"),
            ("repairs_mean", "Extra repairs used mean (repair_passes_used)"), ("repairs_max", "Repairs max"),
            ("plan_repair_turns_mean", "Plan repair turns mean (provenance, all repairs)"), ("tool_calls_mean", "Tool calls mean"),
            ("tool_calls_max", "Tool calls max"), ("plan_tokens_median", "Plan output tokens median"),
            ("plan_tokens_max", "Plan output tokens max"), ("plan_tokens_at_8192", "Plan output tokens >= 8192"),
            ("loop_limit", "loop_limit"), ("truncated", "truncated"), ("budget_tokens", "budget.tokens"),
            ("approval_refusals", "Approval refusals"), ("form_measured", "Form measured (complete)"),
            ("form_all_within", "Form all within"), ("usd_mean", "Billed USD mean"), ("usd_max", "Billed USD max"),
            ("usd_sum", "Billed USD sum"), ("booked_not_billed_usd", "Booked not billed USD"),
            ("wall_s_mean", "Wall time mean (s)"), ("rc_derived_used", "rc derived (not in rc file)"),
            ("rc_mismatch", "rc file differs from derived (pairs)")]
    arms = r["per_arm"]
    L += ["", "## O-T4. Per arm process and guards (descriptive; no guard picks a winner, no metric is quality)", "",
          "| Field | F | O | O-min |", "|---|---|---|---|"]
    L += [f"| {name} | " + " | ".join(fmt(x[k], 2) for x in arms) + " |" for k, name in cols]
    L += ["| Form parts (sections / length / key / tempo / metre) | " +
          " | ".join(" / ".join(str(v) for v in x["form_parts"].values()) for x in arms) + " |",
          "| Validator pass | not recorded in aisong result.json at 65bcd68d7 | same | same |",
          "| Lock violations | not recorded in aisong result.json at 65bcd68d7 | same | same |",
          "", "Plan reason codes sent for repair, O: " + (", ".join(arms[1]["repair_reason_codes"]) or "none") +
          "; O-min: " + (", ".join(arms[2]["repair_reason_codes"]) or "none"),
          "", "## O-T5. F failures completed by O", "", "| Pair | Brief | Seed | F status | O repairs | O plan tokens | O tool calls |",
          "|---|---|---|---|---|---|---|"]
    L += [f"| {x['pair']} | {x['brief']} | {x['seed']} | {x['f_status']} | {x['o_repairs']} | {x['o_plan_tokens']} | "
          f"{x['o_tool_calls']} |" for x in r["f_failures_completed_by_o"]]
    mp = r["metric_profile"]
    L += ["", f"## O-T6. Metric profile, complete F/O pairs ({mp['metrics_looked_at']} metrics looked at; descriptive)", "",
          "| Metric | n pairs | Median O minus F |", "|---|---|---|"]
    L += [f"| {x['metric']} | {x['n_pairs']} | {fmt(x['median_o_minus_f'])} |" for x in mp["rows"]]
    pos = r["order_position"]
    L += ["", "## O-T7. O-min pilot: completion by position within the pair (descriptive)", "",
          f"First: {pos['first'][0]}/{pos['first'][1]}; second: {pos['second'][0]}/{pos['second'][1]}.", ""]
    return "\n".join(L) + "\n"


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    for k in ("f-root", "o-root", "md", "json"):
        ap.add_argument("--" + k, required=True)
    for k in ("f-songs-root", "o-songs-root", "rc", "reasons", "order"):
        ap.add_argument("--" + k)
    ap.add_argument("--f-pattern", default="{brief}-s{seed}")
    ap.add_argument("--o-pattern", default="p{pair:02d}_{brief}_s{seed}_{arm}")
    a = ap.parse_args()
    r = analyse(a)
    with open(a.json, "w", encoding="utf-8", newline="\n") as f:
        json.dump(r, f, indent=1, sort_keys=True)
        f.write("\n")
    with open(a.md, "w", encoding="utf-8", newline="\n") as f:
        f.write(markdown(r))
    p = r["f_vs_o"]["primary"]
    print(f"F vs O: cells {p['cells_efgh']} n {p['n']}; O vs O-min n {r['o_vs_omin']['primary']['n']}")


if __name__ == "__main__":
    main()
