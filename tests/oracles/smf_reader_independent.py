#!/usr/bin/env python3
"""MG-295 independent Standard MIDI File reader and production-export oracle (standard library only).

MG-861 (R6-286): no CTest runs this file as an oracle any more; the oracle is the C++ target mg_oracle_smf
(tests/oracles/fileformat). It stays only as the module imported by the scripts/daw report comparers until MG-862
ports them.

Written from the published SMF 1.0 file structure (header chunk "MThd" with format/ntrks/division, track chunks
"MTrk", variable-length delta times, running status, meta events FF type len data, SysEx F0/F7 len data). It does
not import, call or copy the product reader (src/midi/smf.cpp) or any other repository parser.

Usage:
  python -I smf_reader_independent.py EXPORT_DIR [--project FILE.mgproj] [--lanes LANES.json]
      Checks every value in EXPORT_DIR/stems.json against this reader's own derivation from the MIDI files (and,
      with --project/--lanes, re-derives keyswitch, articulation-controller and lane events exactly).
      Prints "production ok: files=.. notes=.. keyswitches=.. lane_events=.. mismatches=0" and exits 0, or lists
      every mismatch and exits 1.
  python -I smf_reader_independent.py --dump FILE.mid
"""
import hashlib
import json
import sys
from pathlib import Path


class SmfError(ValueError):
    pass


# ---------------------------------------------------------------- reader
def _u16(b, i):
    return (b[i] << 8) | b[i + 1]


def _u32(b, i):
    return (b[i] << 24) | (b[i + 1] << 16) | (b[i + 2] << 8) | b[i + 3]


def read_vlq(b, i, end):
    value = 0
    for n in range(4):
        if i >= end:
            raise SmfError("truncated variable-length quantity")
        c = b[i]
        i += 1
        value = (value << 7) | (c & 0x7F)
        if not c & 0x80:
            return value, i
    raise SmfError("variable-length quantity longer than 4 bytes")


DATA_LEN = {0x80: 2, 0x90: 2, 0xA0: 2, 0xB0: 2, 0xC0: 1, 0xD0: 1, 0xE0: 2}


def parse_track(b, start, end):
    """Returns list of events: dict(tick, kind, ...). kind in note_on/note_off/cc/program/pressure/poly/bend/meta/sysex."""
    events = []
    i, tick, running = start, 0, None
    while i < end:
        delta, i = read_vlq(b, i, end)
        tick += delta
        if i >= end:
            raise SmfError("event without status")
        status = b[i]
        if status & 0x80:
            i += 1
        else:
            if running is None:
                raise SmfError("running status without a previous channel status")
            status = running
        if status == 0xFF:
            if i >= end:
                raise SmfError("truncated meta event")
            mtype = b[i]
            n, i = read_vlq(b, i + 1, end)
            if i + n > end:
                raise SmfError("meta event overruns track")
            events.append({"tick": tick, "kind": "meta", "type": mtype, "data": bytes(b[i:i + n])})
            i += n
            running = None
            if mtype == 0x2F:
                if i != end:
                    raise SmfError("data after End Of Track")
                return events
            continue
        if status in (0xF0, 0xF7):
            n, i = read_vlq(b, i, end)
            if i + n > end:
                raise SmfError("SysEx overruns track")
            events.append({"tick": tick, "kind": "sysex", "data": bytes(b[i:i + n])})
            i += n
            running = None
            continue
        hi = status & 0xF0
        if hi not in DATA_LEN:
            raise SmfError("unsupported status byte 0x%02X" % status)
        need = DATA_LEN[hi]
        if i + need > end:
            raise SmfError("truncated channel message")
        d = b[i:i + need]
        if any(x & 0x80 for x in d):
            raise SmfError("data byte with high bit set")
        i += need
        running = status
        ch = status & 0x0F
        if hi == 0x90 and d[1] > 0:
            events.append({"tick": tick, "kind": "note_on", "ch": ch, "key": d[0], "vel": d[1]})
        elif hi in (0x80, 0x90):
            events.append({"tick": tick, "kind": "note_off", "ch": ch, "key": d[0]})
        elif hi == 0xB0:
            events.append({"tick": tick, "kind": "cc", "ch": ch, "num": d[0], "value": d[1]})
        elif hi == 0xC0:
            events.append({"tick": tick, "kind": "program", "ch": ch, "value": d[0]})
        elif hi == 0xD0:
            events.append({"tick": tick, "kind": "pressure", "ch": ch, "value": d[0]})
        elif hi == 0xA0:
            events.append({"tick": tick, "kind": "poly", "ch": ch, "key": d[0], "value": d[1]})
        else:
            events.append({"tick": tick, "kind": "bend", "ch": ch, "value": ((d[1] << 7) | d[0]) - 8192})
    raise SmfError("track without End Of Track")


def parse_smf(b):
    if len(b) < 14 or b[0:4] != b"MThd":
        raise SmfError("missing MThd header")
    hlen = _u32(b, 4)
    if hlen < 6 or 8 + hlen > len(b):
        raise SmfError("bad header length")
    fmt, ntrks, division = _u16(b, 8), _u16(b, 10), _u16(b, 12)
    if fmt not in (0, 1, 2):
        raise SmfError("unknown format %d" % fmt)
    if division & 0x8000:
        raise SmfError("SMPTE division not supported by this oracle")
    i = 8 + hlen
    tracks, chunks = [], []
    while i < len(b):
        if i + 8 > len(b):
            raise SmfError("truncated chunk header")
        cid, clen = b[i:i + 4], _u32(b, i + 4)
        if i + 8 + clen > len(b):
            raise SmfError("chunk overruns file")
        if cid == b"MTrk":
            tracks.append(parse_track(b, i + 8, i + 8 + clen))
            chunks.append(bytes(b[i + 8:i + 8 + clen]))
        i += 8 + clen
    if len(tracks) != ntrks:
        raise SmfError("header declares %d tracks, found %d" % (ntrks, len(tracks)))
    return {"format": fmt, "division": division, "tracks": tracks, "chunks": chunks}


def note_spans(events):
    """(on, off, key, vel) with FIFO pairing per (channel, key)."""
    open_, spans = {}, []
    for e in events:
        if e["kind"] == "note_on":
            open_.setdefault((e["ch"], e["key"]), []).append(e)
        elif e["kind"] == "note_off":
            q = open_.get((e["ch"], e["key"]))
            if not q:
                raise SmfError("note-off without note-on at tick %d" % e["tick"])
            on = q.pop(0)
            spans.append((on["tick"], e["tick"], e["key"], on["vel"]))
    if any(open_.values()):
        raise SmfError("note-on without note-off")
    return sorted(spans)


# ---------------------------------------------------------------- time
def tempo_list(conductor):
    out = []
    for e in conductor:
        if e["kind"] == "meta" and e["type"] == 0x51:
            d = e["data"]
            out.append((e["tick"], (d[0] << 16) | (d[1] << 8) | d[2]))
    return out or [(0, 500000)]


def meter_list(conductor):
    return [(e["tick"], e["data"][0], 1 << e["data"][1]) for e in conductor if e["kind"] == "meta" and e["type"] == 0x58] or [(0, 4, 4)]


def seconds_at(tick, tempos, ppq):
    sec, prev_t, prev_us = 0.0, 0, 500000
    for t, us in tempos:
        if t > tick:
            break
        sec += (t - prev_t) * prev_us / ppq / 1e6
        prev_t, prev_us = t, us
    return sec + (tick - prev_t) * prev_us / ppq / 1e6


def bar_to_tick(bar0, meters, ppq):
    """0-based bar index -> tick, from meter changes that sit on bar boundaries."""
    tick, bar, cur = 0, 0, (0, 4, 4)
    ms = sorted(meters)
    k = 0
    while bar < bar0:
        while k < len(ms) and ms[k][0] <= tick:
            cur = ms[k]
            k += 1
        tick += cur[1] * ppq * 4 // cur[2]
        bar += 1
    return tick


# ---------------------------------------------------------------- expectations
ARTS = ["normal", "staccato", "legato", "accent", "tenuto", "marcato"]
RESERVED = {0, 32, 6, 38, 96, 97, 98, 99, 100, 101} | set(range(120, 128))


def round_half_away(num, den):
    q, r = divmod(abs(num), den)
    if 2 * r >= den:
        q += 1
    return q if num >= 0 else -q


def expected_articulation(notes, amap):
    """notes: [(start, pitch, art_index)]. Returns (keyswitch spans, cc events, clamped, mixed)."""
    lead, length, vel = amap["lead_ticks"], amap["length_ticks"], amap["velocity"]
    entries = amap["entries"]
    chords = {}
    for s, p, a in notes:
        chords.setdefault(s, []).append((p, a))
    ks, ccs, clamped, mixed, state, last_end = [], [], 0, 0, None, {}
    for start in sorted(chords):
        group = sorted(chords[start])
        art = group[0][1]
        if any(a != art for _, a in group):
            mixed += 1
        if state is not None and art == state:
            continue
        state = art
        m = entries.get(ARTS[art], {"mode": "none"})
        if m["mode"] == "keyswitch":
            p = m["pitch"]
            if start == 0:
                on, off = 0, length
                clamped += 1
            else:
                on = max(0, start - lead, last_end.get(p, 0))
                off = start
                if on != start - lead:
                    clamped += 1
            last_end[p] = off
            ks.append((on, off, p, vel))
        elif m["mode"] == "cc":
            ccs.append((start, m["controller"], m["value"]))
    return sorted(ks), ccs, clamped, mixed


def lane_events(lane, ppq, meters):
    pts = []
    for p in lane["points"]:
        t = p["tick"] if "tick" in p else bar_to_tick(p["bar"] - 1, meters, ppq)
        pts.append((t, p["value"]))
    res = lane.get("resolution_ticks", max(1, ppq // 8))
    out = []

    def push(t, v):
        if not out or out[-1][1] != v:
            out.append((t, v))
    if lane.get("interpolation", "step") == "linear":
        for (t0, v0), (t1, v1) in zip(pts, pts[1:]):
            t = t0
            while t < t1:
                push(t, v0 + round_half_away((v1 - v0) * (t - t0), t1 - t0))
                t += res
        push(*pts[-1])
    else:
        for t, v in pts:
            push(t, v)
    return out


def resolve_same_key_overlaps(notes):
    """SMF export version 2 rule, derived here from its written definition (not from the C++ writer):
    within one track, notes are taken in (start, pitch, id) order; when a note starts while the previous note of the
    same pitch still sounds, that previous note ends one tick before the restart (but keeps at least one tick); if the
    restart is not after that new end (unison doubles), the restarting note starts one tick after it and keeps its
    own end (at least one tick). notes: iterable of (id, start, duration, pitch, velocity).
    Returns a list of (start, end, pitch, velocity)."""
    work = [[n[0], n[1], n[1] + n[2], n[3], n[4]] for n in sorted(notes, key=lambda n: (n[1], n[3], n[0]))]
    last = {}
    for n in work:
        p = last.get(n[3])
        if p is not None and n[1] < p[2]:
            p[2] = max(p[1] + 1, min(p[2], n[1] - 1))
            if n[1] <= p[2]:
                n[1] = p[2] + 1
                n[2] = max(n[2], n[1] + 1)
        last[n[3]] = n
    return [(n[1], n[2], n[3], n[4]) for n in work]


def load_project(path):
    text = Path(path).read_text(encoding="utf-8")
    header, _, body = text.partition("\n")
    body = body[:-1] if body.endswith("\n") else body
    h = json.loads(header)
    if hashlib.sha256(body.encode("utf-8")).hexdigest() != h.get("contentSha256"):
        raise SmfError("project content hash mismatch")
    return json.loads(body)


# ---------------------------------------------------------------- oracle
def check_export(folder, project=None, lanes_doc=None):
    folder = Path(folder)
    meta = json.loads((folder / "stems.json").read_text(encoding="utf-8"))
    bad = []

    def expect(what, got, want):
        if got != want:
            bad.append("%s: got %r want %r" % (what, got, want))

    expect("format", meta.get("format"), "mg.stems")
    version = meta.get("version")
    if version not in (1, 2):
        bad.append("version: got %r want 1 or 2" % version)
    # version 2 (SMF export version 2): same-key overlaps resolved, stems name the conductor track after the part
    v2 = version == 2
    if v2:
        # SMF export version 3 (chore RP-178: modal key signature, bank select order, no invented key/tempo) keeps the
        # stems format version 2; both SMF export versions are accepted.
        if meta.get("smf_export_version") not in (2, 3):
            bad.append("smf_export_version: got %r want 2 or 3" % meta.get("smf_export_version"))
    ppq = meta["ppq"]
    song_bytes = (folder / meta["song"]["file"]).read_bytes()
    expect("song.sha256", hashlib.sha256(song_bytes).hexdigest(), meta["song"]["sha256"])
    expect("song.bytes", len(song_bytes), meta["song"]["bytes"])
    song = parse_smf(song_bytes)
    expect("song.format", song["format"], 1)
    expect("song.division", song["division"], ppq)
    expect("song.tracks", len(song["tracks"]), meta["song"]["tracks"])
    cond = song["tracks"][0]
    tempos, meters = tempo_list(cond), meter_list(cond)
    expect("tempos", [(t["tick"], t["us_per_quarter"]) for t in meta["tempos"]], tempos)
    expect("meters", [(m["tick"], m["numerator"], m["denominator"]) for m in meta["meters"]], meters)
    end = cond[-1]["tick"]
    expect("end_tick", meta["end_tick"], end)
    if abs(meta["duration_seconds"] - seconds_at(end, tempos, ppq)) > 1e-6:
        bad.append("duration_seconds mismatch")
    amap = meta["options"]["articulation_map"]
    ks_pitches = {e["pitch"] for e in amap["entries"].values() if e["mode"] == "keyswitch"}
    lanes_by_track = {}
    if lanes_doc is not None:
        for lane in lanes_doc["lanes"]:
            lanes_by_track.setdefault(lane["track"], []).append(lane)
    files = notes_total = ks_total = lane_total = 0
    for s in meta["stems"]:
        idx = s["index"]
        tag = "stem %d" % idx
        ptrack = project["tracks"][idx - 1] if project else None
        if s["file"] is None:
            if ptrack is not None:
                reason = "empty" if not ptrack["notes"] and not ptrack["controls"] else ("muted" if ptrack["muted"] else None)
                expect(tag + ".excluded", s["excluded"], reason)
            continue
        files += 1
        data = (folder / s["file"]).read_bytes()
        expect(tag + ".sha256", hashlib.sha256(data).hexdigest(), s["sha256"])
        expect(tag + ".bytes", len(data), s["bytes"])
        stem = parse_smf(data)
        expect(tag + ".tracks", len(stem["tracks"]), 2)
        if v2:
            # same tempo/meter/key/marker events as the song's conductor; only the track name is the part's name
            strip = lambda evs: [e for e in evs if not (e["kind"] == "meta" and e["type"] == 0x03)]
            expect(tag + ".conductor_events", strip(stem["tracks"][0]) == strip(cond), True)
            names = [e["data"].decode("latin-1") for e in stem["tracks"][0] if e["kind"] == "meta" and e["type"] == 0x03]
            part = [e["data"].decode("latin-1") for e in song["tracks"][idx] if e["kind"] == "meta" and e["type"] == 0x03]
            expect(tag + ".first_track_name", names[:1], part[:1])
        else:
            expect(tag + ".conductor_chunk", stem["chunks"][0] == song["chunks"][0], True)
        expect(tag + ".track_chunk", stem["chunks"][1] == song["chunks"][idx], True)
        trk = stem["tracks"][1]
        expect(tag + ".eot", trk[-1]["tick"], end)
        chan = [e for e in trk if e["kind"] not in ("meta", "sysex")]
        expect(tag + ".channel", sorted({e["ch"] for e in chan}), [s["channel"] - 1])
        spans = note_spans(trk)
        if v2:
            active, overl = {}, 0
            for e in trk:
                k = (e.get("ch"), e.get("key"))
                if e["kind"] == "note_on":
                    overl += 1 if active.get(k) else 0
                    active[k] = active.get(k, 0) + 1
                elif e["kind"] == "note_off" and active.get(k):
                    active[k] -= 1
            expect(tag + ".same_key_overlaps", overl, 0)
        apply_map = s["articulation"] == "applied"
        musical = [x for x in spans if not (apply_map and x[2] in ks_pitches)]
        keys = [x for x in spans if apply_map and x[2] in ks_pitches]
        expect(tag + ".note_count", s["note_count"], len(musical))
        expect(tag + ".keyswitch_count", s["keyswitch_count"], len(keys))
        expect(tag + ".pitch_min", s["pitch_min"], min((x[2] for x in musical), default=None))
        expect(tag + ".pitch_max", s["pitch_max"], max((x[2] for x in musical), default=None))
        expect(tag + ".first_tick", s["first_tick"], min((e["tick"] for e in chan), default=None))
        expect(tag + ".last_tick", s["last_tick"], max((e["tick"] for e in chan), default=None))
        if abs(s["duration_seconds"] - seconds_at(end, tempos, ppq)) > 1e-6:
            bad.append(tag + ".duration_seconds mismatch")
        progs = [e for e in chan if e["kind"] == "program" and e["tick"] == 0]
        if progs:
            expect(tag + ".program", s["program"], progs[0]["value"])
        notes_total += len(musical)
        ks_total += len(keys)
        if ptrack is not None:
            pnotes = [(n[1], n[3], n[5]) for n in ptrack["notes"]]
            # Overlapping notes of equal pitch cannot be paired unambiguously from a MIDI stream, so onsets and
            # releases are compared as separate multisets.
            if v2:
                # version 2 writes no same-key overlaps, so notes pair exactly with the resolved project notes
                want = sorted(resolve_same_key_overlaps([(n[0], n[1], n[2], n[3], max(1, min(127, n[4]))) for n in ptrack["notes"]]))
                expect(tag + ".project_notes_v2", want, sorted(musical))
            else:
                expect(tag + ".project_onsets", sorted((n[1], n[3], n[4]) for n in ptrack["notes"]), sorted((x[0], x[2], x[3]) for x in musical))
                expect(tag + ".project_releases", sorted((n[1] + n[2], n[3]) for n in ptrack["notes"]), sorted((x[1], x[2]) for x in musical))
            if apply_map:
                want_ks, want_cc, clamped, mixed = expected_articulation(pnotes, amap)
                expect(tag + ".keyswitches", keys, want_ks)
                expect(tag + ".keyswitch_clamped", s["keyswitch_clamped"], clamped)
                expect(tag + ".mixed_chords", s["mixed_chords"], mixed)
                got_cc = [(e["tick"], e["num"], e["value"]) for e in chan if e["kind"] == "cc"]
                for ev in want_cc:
                    if ev not in got_cc:
                        bad.append("%s: articulation controller %r missing" % (tag, ev))
                expect(tag + ".articulation_events", s["articulation_events"], len(want_cc))
            else:
                expect(tag + ".keyswitches_absent", keys, [])
        lanes_meta = {l["target"]: l["events"] for l in s["lanes"]}
        for key in (idx, (ptrack or {}).get("name")):
            for lane in lanes_by_track.get(key, []):
                want = lane_events(lane, ppq, meters)
                tgt = lane["target"]
                expect("%s.lane %s events" % (tag, tgt), lanes_meta.get(tgt), len(want))
                if tgt.startswith("cc:"):
                    num = int(tgt[3:])
                    got = [(e["tick"], e["value"]) for e in chan if e["kind"] == "cc" and e["num"] == num]
                elif tgt == "pitch_bend":
                    got = [(e["tick"], e["value"]) for e in chan if e["kind"] == "bend"]
                else:
                    got = [(e["tick"], e["value"]) for e in chan if e["kind"] == "pressure"]
                for ev in want:
                    if ev not in got:
                        bad.append("%s: lane %s event %r missing" % (tag, tgt, ev))
                lane_total += len(want)
        if any(v > 0 for v in lanes_meta.values()) and lanes_doc is None:
            lane_total += sum(lanes_meta.values())
    return bad, files, notes_total, ks_total, lane_total


def main(argv):
    if len(argv) == 3 and argv[1] == "--dump":
        smf = parse_smf(Path(argv[2]).read_bytes())
        print(json.dumps({"format": smf["format"], "division": smf["division"],
                          "tracks": [[{k: (v.hex() if isinstance(v, bytes) else v) for k, v in e.items()} for e in t] for t in smf["tracks"]]}, indent=1))
        return 0
    if len(argv) < 2:
        print(__doc__)
        return 2
    folder, project, lanes = argv[1], None, None
    rest = argv[2:]
    while rest:
        flag, value, rest = rest[0], rest[1] if len(rest) > 1 else None, rest[2:]
        if value is None:
            print("missing value for " + flag)
            return 2
        if flag == "--project":
            project = load_project(value)
        elif flag == "--lanes":
            lanes = json.loads(Path(value).read_text(encoding="utf-8"))
        else:
            print("unknown flag " + flag)
            return 2
    try:
        bad, files, notes, ks, lane = check_export(folder, project, lanes)
    except (SmfError, KeyError, OSError, ValueError) as e:
        print("production FAILED: %s" % e)
        return 1
    for b in bad:
        print("MISMATCH " + b)
    print("production %s: files=%d notes=%d keyswitches=%d lane_events=%d mismatches=%d"
          % ("ok" if not bad else "FAILED", files + 1, notes, ks, lane, len(bad)))
    return 0 if not bad else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
