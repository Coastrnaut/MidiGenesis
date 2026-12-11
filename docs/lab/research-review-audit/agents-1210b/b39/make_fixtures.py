"""Synthetic protocol O tree for testing o_analysis.py (no real run data; nothing here is an outcome).

Usage:  python -I -B make_fixtures.py --out <empty folder>

Writes <out>/F (M3-like, folder <brief>-s<seed>), <out>/F-songs, <out>/O (folders p<NN>_<brief>_s<seed>_<arm>[-a<n>],
songs under <out>/O itself), <out>/rc.txt, <out>/reasons.txt and <out>/order.txt (CRLF, one comment line).
Layout as cmdAiSong at 65bcd68d7: result.json, wire.jsonl, songs/<exp>/<run>/songs/index.csv and claude/<brief>_s<seed>.mid.

Planted (pair numbers 1-40; see plan()):
  F     5, 6 plan refused; 31-40 plan max-tokens stop (31, 32 with response.truncated); rest complete.
        Pair 10 is left out of rc.txt (rc derived).
  O     1 transport failure after tokens (overloaded); 2 plan refused; 3 committed but rc 4 in rc.txt (derived 0);
        36 rc 0 and committed but the .mid is not in index.csv; 37 role_tool_turns 31 (configuration); 38 cap stop
        inside the song; 39 attempt 1 a 0-token credit refusal (decoys), the song in -a2; 40 no folder, reason
        "credit: yielded to registered lines"; 31-35 two repairs each; rest complete.
        Form faults on complete O songs: 4 length 100 s, 7 tempo +1, 9 key a semitone up, 11 two sections.
  O-min 1-10 not complete (odd plan refused, even plan max-tokens stop); 39 no folder "cap priority for O";
        40 no folder "credit: yielded to registered lines"; rest complete; tool calls 0.
Expected F vs O (O minus F) primary e, f, g, h = 25, 8, 3, 1; O vs O-min = 25, 7, 1, 3.
"""
import argparse
import hashlib
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import o_analysis as oa  # noqa: E402  (brief table, pairs and order rows only)

USD = {"F": (1.0, 0.28), "O": (3.0, 0.5), "Omin": (1.5, 0.3)}
MAJOR_SF = [0, -5, 2, -3, 4, -1, 6, 1, -4, 3, -2, 5]


def plan(arm, n):
    """The planted kind of a cell."""
    if arm == "F":
        return "refused" if n in (5, 6) else "stop" if n >= 31 else "complete"
    if arm == "O":
        return {1: "transport", 2: "refused", 3: "complete", 36: "not_indexed", 37: "config", 38: "cap",
                39: "billing_then_complete", 40: "nofolder"}.get(n, "complete")
    if n <= 10:
        return "refused" if n % 2 else "stop"
    return {39: "nofolder", 40: "nofolder"}.get(n, "complete")


def vlq(v):
    out = [v & 0x7F]
    while v > 127:
        v >>= 7
        out.insert(0, (v & 0x7F) | 0x80)
    return bytes(out)


def smf(bpm, metre, key, sections, seconds):
    """Type-1 SMF: conductor (metre, tempo, key, one marker per section) and one track with a note ending at `seconds`."""
    ppq, us = 480, round(60e6 / bpm)
    num, den = map(int, metre.split("/"))
    pc, scale = oa.key_of(key)
    sf = MAJOR_SF[(pc + 3) % 12] if scale == "minor" else MAJOR_SF[pc]

    def meta(kind, data):
        return b"\x00\xff" + bytes([kind]) + vlq(len(data)) + data
    t0 = meta(0x58, bytes([num, den.bit_length() - 1, 24, 8])) + meta(0x51, us.to_bytes(3, "big"))
    t0 += meta(0x59, bytes([sf & 0xFF, 1 if scale == "minor" else 0]))
    t0 += b"".join(meta(0x06, f"S{i}".encode()) for i in range(sections)) + meta(0x2F, b"")
    end = round(seconds * 1e6 / us * ppq)
    t1 = b"\x00\x90\x3c\x64" + vlq(end) + b"\x80\x3c\x00" + b"\x00\xff\x2f\x00"
    chunk = lambda tag, d: tag + len(d).to_bytes(4, "big") + d  # noqa: E731
    return chunk(b"MThd", (1).to_bytes(2, "big") + (2).to_bytes(2, "big") + ppq.to_bytes(2, "big")) + \
        chunk(b"MTrk", t0) + chunk(b"MTrk", t1)


def write(folder, res, wire):
    os.makedirs(folder, exist_ok=True)
    with open(os.path.join(folder, "result.json"), "w", encoding="utf-8") as f:
        json.dump(res, f, indent=1)
    with open(os.path.join(folder, "wire.jsonl"), "w", encoding="utf-8") as f:
        f.writelines(json.dumps(w) + "\n" for w in wire)


def keep_song(songs_root, run, p, form_fault, indexed=True):
    """Writes the kept .mid and index.csv as SongKeeper does; returns final.songs_folder."""
    _, key, bpm, metre, lo, hi = p["form"]
    sections, seconds = (9 if p["brief"] == "pop-1" else 6 if hi is None else hi), 180.0
    if form_fault == "length":
        seconds = 100.0
    elif form_fault == "tempo":
        bpm += 1
    elif form_fault == "key":
        pc, scale = oa.key_of(key)
        key = ["C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"][(pc + 1) % 12] + " " + scale
    elif form_fault == "sections":
        sections = 2
    rel = f"aisong/{run}/songs"
    d = os.path.join(songs_root, rel)
    os.makedirs(os.path.join(d, "claude"), exist_ok=True)
    data = smf(bpm, metre, key, sections, seconds)
    name = f"claude/{p['brief']}_s{p['seed']}.mid"
    with open(os.path.join(d, name), "wb") as f:
        f.write(data)
    rows = "file,kind,experiment,arm,unit,seed,model,sha256,command\n"
    if indexed:
        rows += f"{name},midi,aisong,claude,{p['brief']},{p['seed']},claude-opus-5-5,{hashlib.sha256(data).hexdigest()},x\n"
    with open(os.path.join(d, "index.csv"), "w", encoding="utf-8", newline="\n") as f:
        f.write(rows)
    return rel, sections


def cell_files(arm, p, kind, songs_root, run):
    n = p["pair"]
    ok_usd, bad_usd = USD[arm]
    usd = ok_usd if kind in ("complete", "not_indexed", "billing_then_complete") else bad_usd
    settings = dict(oa.ARM_SETTINGS[arm], seed=p["seed"])
    settings = {k: v for k, v in settings.items() if v is not None}
    if kind == "config":
        settings["role_tool_turns"] = 31
    res = dict(settings, command="aisong", brief={"id": p["brief"], "duration_seconds": 180}, wall_ms=100000 + n,
               utc=f"2026-12-11T{n % 24:02d}:00:00Z")
    wire = [{"event": "dispatch", "id": "T#1", "max_tokens": 8192, "worst_usd": 0.4},
            {"event": "result", "id": "T#1", "ok": True, "input_tokens": 1000, "output_tokens": 500, "charged_usd": usd}]
    res["wire"] = {"halted": False}
    res["wire_log_totals"] = {"input_tokens": 1000, "output_tokens": 500, "charged_usd": usd, "refused_by_cap": 0}
    repairs = 2 if arm == "O" and 31 <= n <= 35 else 0
    tokens = {"F": 6000, "O": 9000 if repairs else 7000, "Omin": 6500}[arm]
    res["plan"] = {"status": "proposed", "real_path": "ok", "provenance": {"outputTokens": tokens}, "sections": 5}
    if arm != "F":
        res["repair_passes_used"] = repairs
        res["plan"]["repair_passes_used"] = repairs
        res["plan"]["passes"] = [{"turn": 1, "kind": "first", "reason_codes": ["mgl.section.count"] if repairs else []}] + \
            [{"turn": t + 2, "kind": "builtin_repair" if t == 0 else "extra_repair", "reason_codes": ["mgl.key.mismatch"]
              if t < repairs - 1 else []} for t in range(repairs)]
    if kind == "refused":
        res["plan"] = {"status": "refused", "real_path": "failed", "provenance": {"outputTokens": 1000}}
        return res, wire
    if kind == "stop":
        code = "response.truncated" if arm == "F" and n in (31, 32) else "provider.max_tokens"
        res["plan"] = {"status": "provider_failed", "real_path": "failed", "failure_code": code,
                       "provenance": {"outputTokens": 8192}}
        wire[1].update(ok=False, failure_code="response.truncated", failure_kind="malformed_response", output_tokens=8192)
        return res, wire
    tools = {"F": 10, "O": 20, "Omin": 0}[arm]
    fails = ["drums: tool.loop_limit"] if arm == "O" and n % 5 == 0 else []
    res["generation"] = {"status": "completed", "tool_calls": tools, "tool_loops": 0 if arm == "Omin" else 4,
                         "tool_loop_failures": fails, "proposals": {"approved": 3, "refused": 0}}
    if kind == "transport":
        wire.append({"event": "dispatch", "id": "T#2", "max_tokens": 4096, "worst_usd": 0.4})
        wire.append({"event": "result", "id": "T#2", "ok": False, "input_tokens": 0, "output_tokens": 0, "charged_usd": 0.0,
                     "failure_code": "provider.overloaded", "failure_kind": "overloaded", "http_status": 529})
        res["generation"]["status"] = "failed"
        res["wire"] = {"halted": True, "halt_reason": "provider.overloaded"}
        return res, wire
    if kind == "cap":
        wire.append({"event": "refused", "target": "T", "worst_usd": 9.9})
        res["wire_log_totals"]["refused_by_cap"] = 1
        res["wire"] = {"halted": True}
        return res, wire
    fault = {4: "length", 7: "tempo", 9: "key", 11: "sections"}.get(n) if arm == "O" else None
    folder, sections = keep_song(songs_root, run, p, fault, indexed=kind != "not_indexed")
    metrics = {"F": {"m.a": 1.0, "m.b": 2.0}, "O": {"m.a": 1.5, "m.b": 1.0, "m.c": 3.0}, "Omin": {"m.a": 0.5}}[arm]
    res["final"] = {"committed": True, "sections": sections, "song_kept": True, "songs_folder": folder,
                    "metrics": {"values": metrics}}
    return res, wire


def billing_refusal(arm, p):
    """A 0-token credit refusal attempt with decoy values that must never be read."""
    res = dict({k: v for k, v in oa.ARM_SETTINGS[arm].items() if v is not None}, seed=p["seed"], brief={"id": p["brief"]},
               plan={"status": "error", "real_path": "failed"}, final={"committed": True, "sections": 99},
               generation={"tool_calls": 999}, wire={"halted": True},
               wire_log_totals={"input_tokens": 0, "output_tokens": 0, "charged_usd": 0.0, "refused_by_cap": 0})
    wire = [{"event": "dispatch", "id": "T#1", "max_tokens": 8192, "worst_usd": 0.5},
            {"event": "result", "id": "T#1", "ok": False, "input_tokens": 0, "output_tokens": 0, "charged_usd": 0.0,
             "failure_kind": "spend_limit", "failure_message": "Your credit balance is too low to access the API"}]
    return res, wire


def build(out):
    rc, reasons = [], []
    for p in oa.pairs():
        n = p["pair"]
        for arm in ("F", "O", "Omin"):
            kind = plan(arm, n)
            root = os.path.join(out, "F" if arm == "F" else "O")
            songs = os.path.join(out, "F-songs") if arm == "F" else root
            pattern = "{brief}-s{seed}" if arm == "F" else "p{pair:02d}_{brief}_s{seed}_{arm}"
            folder = os.path.join(root, pattern.format(pair=n, brief=p["brief"], seed=p["seed"], arm=arm))
            if kind == "nofolder":
                why = "cap priority for O" if arm == "Omin" and n == 39 else "credit: yielded to registered lines"
                reasons.append(f"{arm}|{n}|{why}")
                continue
            if kind == "billing_then_complete":
                write(folder, *billing_refusal(arm, p))
                folder += "-a2"
            write(folder, *cell_files(arm, p, kind, songs, f"run-{arm}-{n:02d}"))
            if not (arm == "F" and n == 10):
                code = 4 if arm == "O" and n == 3 else 0 if kind in ("complete", "not_indexed", "billing_then_complete") else 3
                rc.append(f"{os.path.basename(folder)}|{code}")
    for name, lines in (("rc.txt", rc), ("reasons.txt", reasons)):
        with open(os.path.join(out, name), "w", encoding="utf-8", newline="\n") as f:
            f.write("# synthetic\n" + "\n".join(lines) + "\n")
    with open(os.path.join(out, "order.txt"), "w", encoding="utf-8", newline="") as f:
        f.write("# position|pair|brief_id|seed|arm\r\n" + "".join(r + "\r\n" for r in oa.order_rows()))


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", required=True)
    build(ap.parse_args().out)
    print("synthetic protocol O tree written")
