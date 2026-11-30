"""MG-127 acceptance oracle for the end-to-end reference song (standard library only).

Usage: python -I tests/oracles/reference_song_check.py <bundle-dir>

Checks the exported bundle against the fixture specification in autocreator.md: 128 BPM, D minor,
4/4, 160 bars = 16 intro + 32 build + 32 theme + 16 breakdown + 48 climax + 16 outro, seven
instrument roles, motif recurrence, evolving energy, 300 s at constant tempo. Tempo and meter are
read from the raw MIDI bytes; duration from the WAV via the `wave` module. A human listening
review is NOT part of this check and stays pending.
"""
import json
import struct
import sys
import wave
from pathlib import Path

EXPECTED_SECTIONS = [("intro", 16), ("build", 32), ("theme", 32), ("breakdown", 16), ("climax", 48), ("outro", 16)]
EXPECTED_ROLES = {"drums", "bass", "piano", "lead", "strings", "pad", "arpeggio"}


def vlq(data, i):
    v = 0
    while True:
        b = data[i]
        i += 1
        v = (v << 7) | (b & 0x7F)
        if not b & 0x80:
            return v, i


def first_track_meta(path):
    data = Path(path).read_bytes()
    assert data[:4] == b"MThd", "not an SMF"
    hlen = struct.unpack(">I", data[4:8])[0]
    fmt, ntrks, div = struct.unpack(">HHH", data[8:14])
    i = 8 + hlen
    assert data[i:i + 4] == b"MTrk"
    tlen = struct.unpack(">I", data[i + 4:i + 8])[0]
    i += 8
    end = i + tlen
    tempos, meters, tick, status = [], [], 0, 0
    while i < end:
        d, i = vlq(data, i)
        tick += d
        b = data[i]
        if b == 0xFF:
            typ = data[i + 1]
            ln, j = vlq(data, i + 2)
            payload = data[j:j + ln]
            if typ == 0x51:
                tempos.append((tick, int.from_bytes(payload, "big")))
            elif typ == 0x58:
                meters.append((tick, payload[0], 2 ** payload[1]))
            i = j + ln
        elif b in (0xF0, 0xF7):
            ln, j = vlq(data, i + 1)
            i = j + ln
        else:
            if b & 0x80:
                status = b
                i += 1
            i += 1 if (status & 0xF0) in (0xC0, 0xD0) else 2
    return fmt, ntrks, div, tempos, meters


def main():
    b = Path(sys.argv[1])
    problems = []

    def check(cond, msg):
        if not cond:
            problems.append(msg)

    fmt, ntrks, div, tempos, meters = first_track_meta(b / "full_composition.mid")
    check(fmt == 1, f"SMF format {fmt} != 1")
    check(tempos and tempos[0][1] == 468750 and len({t for _, t in tempos}) == 1, f"tempo map {tempos} is not constant 128 BPM")
    check(meters and meters[0][1:] == (4, 4), f"meter {meters} is not 4/4")
    comp = json.loads((b / "composition.json").read_text(encoding="utf-8"))
    struc = json.loads((b / "musical_structure.json").read_text(encoding="utf-8"))
    check(comp["key"] == {"scale": "minor", "tonic": 2}, f"key {comp['key']} is not D minor")
    secs = [(s["label"], s["bars"]) for s in struc["sections"]]
    check(secs == EXPECTED_SECTIONS, f"sections {secs}")
    check(struc["bars"] == 160 and sum(n for _, n in secs) == 160, "bar count is not 160")
    check(abs(struc["seconds"] - 160 * 4 * 60 / 128) < 1e-9, f"duration {struc['seconds']} != 300 s")
    roles = [t["role"] for t in comp["tracks"]]
    check(set(roles) == EXPECTED_ROLES and len(roles) == 7, f"roles {roles}")
    check(all(len(t["notes"]) > 0 for t in comp["tracks"]), "a role has no notes")
    energies = [s["energy"] for s in struc["sections"]]
    check(max(energies) == energies[4] and energies[0] < energies[2] and energies[3] < energies[2] and energies[5] < energies[4],
          f"energy arc does not evolve as specified: {energies}")
    q = json.loads((b / "quality_report.json").read_text(encoding="utf-8"))
    check(q["hardGatePassed"] is True, "hard gate failed")
    metric = {m.get("id") or m.get("name"): m for m in q["metrics"]}
    for k in ("melody.motif_recurrence", "longform.theme_recurrence"):
        v = metric.get(k, {}).get("value")
        check(v is not None and v > 0, f"{k} = {v}")
    check(bool(comp.get("motifs")), "no motif recorded")
    with wave.open(str(b / "preview.wav"), "rb") as w:
        secs_wav = w.getnframes() / w.getframerate()
        check(w.getnchannels() == 2 and w.getsampwidth() == 2, "WAV is not 16-bit stereo")
    check(300.0 <= secs_wav <= 302.0, f"WAV duration {secs_wav:.3f} s not 300 s + release tail")
    report = {"bundle": str(b), "tempo_us_per_quarter": tempos[0][1] if tempos else None, "meter": meters[0][1:] if meters else None,
              "sections": secs, "roles": roles, "wav_seconds": round(secs_wav, 3),
              "motif_recurrence": metric.get("melody.motif_recurrence", {}).get("value"),
              "composite": q.get("composite", {}).get("score"), "listening_review": "pending (no human review performed)",
              "problems": problems}
    print(json.dumps(report, indent=2))
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
