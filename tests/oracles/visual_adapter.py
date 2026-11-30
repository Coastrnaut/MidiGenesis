"""Sample adapter and independent oracle for the MidiGenesis visual interchange (MG-130) and audiovisual
export (MG-131). Standard library only; written separately from the C++ exporter.

  visual_adapter.py fixture <visual_events.json>   validate a checked-in interchange fixture
  visual_adapter.py av <export_dir>                 validate an audiovisual export (manifest, WAV, MIDI, alignment)

The adapter consumes the interchange the way a visualizer bridge would: it builds a 30 fps frame plan
(section index, beat phase, energy) from the beat and section lists. It is a sample consumer only; it does
not drive VisualCore, projectM or any video encoder.
"""
import hashlib
import json
import math
import struct
import sys
import wave
from pathlib import Path

SCHEMA = "midigenesis.visual-events"
SUPPORTED_VERSION = 1
FPS = 30
EPS = 1e-9


class Refused(Exception):
    pass


def load(doc):
    """Adapter entry point: refuse anything but schema v1."""
    if not isinstance(doc, dict) or doc.get("schema") != SCHEMA:
        raise Refused("unknown schema")
    v = doc.get("version")
    if type(v) is not int or v != SUPPORTED_VERSION:
        raise Refused(f"unsupported version {v!r}")
    for k in ("tempoMap", "meters", "beats", "sections", "tracks"):
        if not isinstance(doc.get(k), list):
            raise Refused(f"missing {k}")
    return doc


def tick_to_seconds(tempo_map, ppq, tick):
    """Independent tick->seconds from the (tick, microsPerQuarter) tempo list."""
    secs, prev_tick, us = 0.0, 0, 500000
    for t in tempo_map:
        if t["tick"] > tick:
            break
        secs += (t["tick"] - prev_tick) * us / ppq / 1e6
        prev_tick, us = t["tick"], t["microsPerQuarter"]
    return secs + (tick - prev_tick) * us / ppq / 1e6


def check_times(doc):
    ppq, tm = doc["ppq"], doc["tempoMap"]
    dur = doc["durationSeconds"]

    def same(tick, secs, what):
        exp = tick_to_seconds(tm, ppq, tick)
        assert abs(exp - secs) < 1e-6, f"{what}: tick {tick} -> {secs}, expected {exp}"

    same(doc["endTick"], dur, "duration")
    last = -1.0
    for b in doc["beats"]:
        same(b["tick"], b["seconds"], "beat")
        assert b["seconds"] > last, "beats not increasing"
        last = b["seconds"]
        assert 0.0 <= b["energy"] <= 1.0, "energy out of range"
        assert b["downbeat"] == (b["beatInBar"] == 0)
    if doc["beats"]:
        assert max(b["energy"] for b in doc["beats"]) in (0.0, 1.0), "energy not normalized"
    for s in doc["sections"]:
        same(s["startTick"], s["startSeconds"], "section start")
        same(s["endTick"], s["endSeconds"], "section end")
        assert s["endSeconds"] <= dur + EPS
    onsets = 0
    for t in doc["tracks"]:
        for o in t["onsets"]:
            same(o["tick"], o["seconds"], "onset")
            assert 0 <= o["pitch"] <= 127 and 0 <= o["velocity"] <= 127
            assert -EPS <= o["seconds"] <= dur + EPS
            onsets += 1
    # Recompute energy independently: per-beat sum of velocity/127 over audible tracks, normalized.
    beats = doc["beats"]
    raw = [0.0] * len(beats)
    ticks = [b["tick"] for b in beats]
    for t in doc["tracks"]:
        if t["muted"]:
            continue
        for o in t["onsets"]:
            i = max((k for k, bt in enumerate(ticks) if bt <= o["tick"]), default=None)
            if i is not None:
                raw[i] += o["velocity"] / 127.0
    m = max(raw, default=0.0)
    for b, r in zip(beats, raw):
        exp = r / m if m > 0 else 0.0
        assert abs(exp - b["energy"]) < 1e-9, f"energy mismatch at beat {b['index']}: {b['energy']} vs {exp}"
    return onsets


def frame_plan(doc):
    """What a visualizer bridge would consume: one record per video frame (no video is produced)."""
    frames = int(math.ceil(doc["durationSeconds"] * FPS))
    beats, sections, plan = doc["beats"], doc["sections"], []
    bi = si = 0
    for f in range(frames):
        t = f / FPS
        while bi + 1 < len(beats) and beats[bi + 1]["seconds"] <= t:
            bi += 1
        while si + 1 < len(sections) and sections[si + 1]["startSeconds"] <= t:
            si += 1
        if beats:
            b = beats[bi]
            nxt = beats[bi + 1]["seconds"] if bi + 1 < len(beats) else doc["durationSeconds"]
            phase = (t - b["seconds"]) / (nxt - b["seconds"]) if nxt > b["seconds"] else 0.0
            energy = b["energy"]
        else:
            phase, energy = 0.0, 0.0
        plan.append((f, si, min(max(phase, 0.0), 1.0), energy))
    return plan


def smf_tempos(data):
    """Minimal SMF scan for tempo meta events (track chunks walked independently of the C++ reader)."""
    assert data[:4] == b"MThd"
    hlen, _fmt, ntrk, div = struct.unpack(">IHHH", data[4:14])
    p, tempos = 8 + hlen, []
    for _ in range(ntrk):
        assert data[p:p + 4] == b"MTrk"
        (ln,) = struct.unpack(">I", data[p + 4:p + 8])
        q, end, t, run = p + 8, p + 8 + ln, 0, 0

        def vlq(q):
            v = 0
            for _ in range(4):
                c = data[q]; q += 1
                v = (v << 7) | (c & 0x7F)
                if not c & 0x80:
                    return v, q
            raise ValueError("vlq")

        while q < end:
            d, q = vlq(q); t += d
            s = data[q]
            if s == 0xFF:
                typ = data[q + 1]; ln2, q2 = vlq(q + 2)
                if typ == 0x51:
                    tempos.append((t, int.from_bytes(data[q2:q2 + ln2], "big")))
                q = q2 + ln2; run = 0; continue
            if s in (0xF0, 0xF7):
                ln2, q2 = vlq(q + 1); q = q2 + ln2; run = 0; continue
            if s & 0x80:
                run = s; q += 1
            q += 1 if (run & 0xF0) in (0xC0, 0xD0) else 2
        p = end
    return div, sorted(set(tempos))


def check_fixture(path):
    doc = load(json.loads(Path(path).read_text(encoding="utf-8")))
    onsets = check_times(doc)
    plan = frame_plan(doc)
    assert plan and plan[-1][1] == len(doc["sections"]) - 1, "frame plan does not reach last section"
    for bad in ({**doc, "version": 2}, {**doc, "version": "1"}, {**doc, "schema": "x"}):
        try:
            load(bad)
        except Refused:
            continue
        raise AssertionError("adapter accepted an unsupported document")
    print(f"fixture ok: v{doc['version']} beats={len(doc['beats'])} sections={len(doc['sections'])} onsets={onsets} frames@{FPS}={len(plan)}")


def check_av(directory):
    d = Path(directory)
    man = json.loads((d / "av_manifest.json").read_text(encoding="utf-8"))
    assert man["schema"] == "midigenesis.av-manifest" and man["version"] == 1
    for f, h in man["files"].items():
        assert hashlib.sha256((d / f).read_bytes()).hexdigest() == h, f"hash mismatch {f}"
    present = sorted(p.name for p in d.iterdir())
    assert present == sorted(list(man["files"]) + ["av_manifest.json"]), f"unexpected files {present}"
    assert man["video"]["encoded"] is False
    assert man["integrations"]["visualcore"] == "not_performed" and man["integrations"]["projectm"] == "not_performed"
    doc = load(json.loads((d / man["visual"]["file"]).read_text(encoding="utf-8")))
    onsets = check_times(doc)
    div, tempos = smf_tempos((d / man["midi"]["file"]).read_bytes())
    assert div == doc["ppq"], "ppq mismatch between MIDI and interchange"
    assert tempos == [(t["tick"], t["microsPerQuarter"]) for t in doc["tempoMap"]], "tempo map differs from MIDI"
    with wave.open(str(d / man["audio"]["file"]), "rb") as w:
        rate, ch, frames = w.getframerate(), w.getnchannels(), w.getnframes()
        assert rate == man["audio"]["sampleRate"] and ch == 2 and w.getsampwidth() == 2 and frames == man["audio"]["frames"]
        pcm = w.readframes(frames)
    assert frames / rate >= doc["durationSeconds"], "audio shorter than composition"
    pts = man["alignment"]["points"]
    for p in pts:
        exp = tick_to_seconds(doc["tempoMap"], doc["ppq"], p["tick"])
        assert abs(exp - p["seconds"]) < 1e-6, f"alignment seconds {p}"
        assert p["sample"] == math.floor(p["seconds"] * rate + 0.5), f"alignment sample {p}"
        assert 0 <= p["sample"] < frames
    starts = [s["startTick"] for s in doc["sections"]]
    assert [p["tick"] for p in pts if p["kind"] == "section_start"] == starts, "section starts missing from alignment"
    first = [p for p in pts if p["kind"] == "first_onset"]
    audible = [o["tick"] for t in doc["tracks"] if not t["muted"] for o in t["onsets"]]
    if audible:
        assert first and first[0]["tick"] == min(audible), "first onset wrong"
        s0 = first[0]["sample"]
        # Independent audio check on the 16-bit file: silence strictly before the declared onset sample,
        # sound within 10 ms after it.
        nz = next((i for i in range(frames) if pcm[i * 4:i * 4 + 4] != b"\x00\x00\x00\x00"), None)
        assert nz is not None and nz >= s0, f"audio starts before declared onset ({nz} < {s0})"
        assert nz - s0 <= rate // 100, f"audio starts {nz - s0} samples after declared onset"
        assert abs(man["alignment"]["firstNonSilentFrame"] - s0) <= 1, "float-domain onset beyond 1 sample"
    assert man["alignment"]["maxErrorSamples"] <= man["alignment"]["toleranceSamples"] == 1
    plan = frame_plan(doc)
    print(f"av ok: wav {rate} Hz {frames} frames, {len(pts)} alignment points, onsets={onsets}, frames@{FPS}={len(plan)}")


def main(argv):
    if len(argv) != 3 or argv[1] not in ("fixture", "av"):
        print(__doc__)
        return 2
    try:
        (check_fixture if argv[1] == "fixture" else check_av)(argv[2])
    except (AssertionError, Refused, KeyError, ValueError, OSError) as e:
        print(f"FAIL: {type(e).__name__}: {e}")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
