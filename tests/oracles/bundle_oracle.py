"""Independent oracle for exported production bundles (MG-100, MG-101, MG-103, MG-104).
Uses only the Python standard library: `wave` for WAV and a self-contained SMF parser written separately from
the C++ reader. Verifies format, tempo, track synchronization, note lifecycle and manifest hashes."""
import hashlib
import json
import struct
import sys
import wave
from pathlib import Path


def vlq(b, p):
    v = 0
    for _ in range(4):
        c = b[p]; p += 1
        v = (v << 7) | (c & 0x7F)
        if not c & 0x80:
            return v, p
    raise ValueError("vlq too long")


def parse_smf(data):
    assert data[:4] == b"MThd", "no MThd"
    hlen, fmt, ntrk, div = struct.unpack(">IHHH", data[4:14])
    p = 8 + hlen
    tracks = []
    for _ in range(ntrk):
        assert data[p:p + 4] == b"MTrk", "no MTrk"
        (ln,) = struct.unpack(">I", data[p + 4:p + 8])
        q, end, t, run = p + 8, p + 8 + ln, 0, 0
        ev = {"tempo": [], "on": 0, "off": 0, "eot": None, "open": {}, "stuck": 0}
        while q < end:
            d, q = vlq(data, q); t += d
            s = data[q]
            if s == 0xFF:
                typ = data[q + 1]; l, q2 = vlq(data, q + 2); payload = data[q2:q2 + l]; q = q2 + l
                if typ == 0x51: ev["tempo"].append((t, int.from_bytes(payload, "big")))
                if typ == 0x2F: ev["eot"] = t
                run = 0; continue
            if s in (0xF0, 0xF7):
                l, q2 = vlq(data, q + 1); q = q2 + l; run = 0; continue
            if s & 0x80: run = s; q += 1
            kind, n = run & 0xF0, (1 if (run & 0xF0) in (0xC0, 0xD0) else 2)
            a = data[q:q + n]; q += n
            key = (run & 0x0F, a[0]) if n == 2 else None
            if kind == 0x90 and a[1] > 0:
                ev["on"] += 1; ev["open"][key] = ev["open"].get(key, 0) + 1
            elif kind == 0x80 or (kind == 0x90 and a[1] == 0):
                ev["off"] += 1; ev["open"][key] = ev["open"].get(key, 0) - 1
        ev["stuck"] = sum(v for v in ev["open"].values() if v > 0)
        tracks.append(ev)
        p = end
    return fmt, div, tracks


def main(bundle):
    b = Path(bundle)
    manifest = json.loads((b / "manifest.json").read_text(encoding="utf-8"))
    for f, h in manifest["files"].items():
        assert hashlib.sha256((b / f).read_bytes()).hexdigest() == h, f"hash mismatch {f}"
    fmt, div, tracks = parse_smf((b / "full_composition.mid").read_bytes())
    assert fmt == 1, "not type 1"
    assert div == manifest["ppq"], "division mismatch"
    tempo = tracks[0]["tempo"]
    assert tempo and tempo[0][0] == 0, "missing initial tempo"
    bpm = 60_000_000 / tempo[0][1]
    assert abs(bpm - manifest["tempoBpm"]) < 0.01, f"tempo {bpm}"
    ends = {t["eot"] for t in tracks}
    assert len(ends) == 1, f"tracks not synchronized: {ends}"
    for i, t in enumerate(tracks):
        assert t["on"] == t["off"], f"track {i} on/off mismatch"
        assert t["stuck"] == 0, f"track {i} stuck notes"
    assert sum(t["on"] for t in tracks) == manifest["noteCount"], "note count mismatch"
    for f in (b / "tracks").glob("*.mid"):
        fmt2, div2, t2 = parse_smf(f.read_bytes())
        assert fmt2 == 1 and div2 == div and t2[0]["tempo"][0][1] == tempo[0][1], f"per-track file {f.name} not synchronized"
    with wave.open(str(b / "preview.wav"), "rb") as w:
        assert w.getsampwidth() == 2 and w.getnchannels() == 2 and w.getframerate() == manifest["audio"]["sampleRate"]
        secs = w.getnframes() / w.getframerate()
        assert abs(secs - manifest["audio"]["seconds"]) < 0.001, f"wav duration {secs}"
    print(f"bundle oracle OK: {len(tracks)} tracks, {manifest['noteCount']} notes, {bpm:.2f} BPM, wav {secs:.3f}s")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1]))
