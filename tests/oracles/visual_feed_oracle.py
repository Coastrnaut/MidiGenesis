#!/usr/bin/env python3
"""MG-296 timestamp alignment oracle (independent of the product code; standard library only, run with -I).

  python -I tests/oracles/visual_feed_oracle.py PACKAGE_DIR

Re-derives every frame range and cue of PACKAGE_DIR/visual_feed.json from the WAV header of preview.wav and from
visual_events.json with exact integer/rational arithmetic, cross-checks the section cues against the MG-131
av_manifest.json alignment points, and re-hashes the referenced files. Tolerance: zero samples, zero frames.
Prints 'alignment ok: frames=F section_cues=S beat_cues=B mismatches=0' and exits 0, else lists mismatches, exit 1.
"""
import hashlib
import json
import struct
import sys
from decimal import ROUND_HALF_UP, Decimal
from fractions import Fraction
from pathlib import Path


def wav_header(path: Path):
    data = path.read_bytes()
    if data[:4] != b"RIFF" or data[8:12] != b"WAVE":
        raise ValueError("not a RIFF/WAVE file")
    pos, fmt, size = 12, None, None
    while pos + 8 <= len(data):
        cid, clen = data[pos:pos + 4], struct.unpack("<I", data[pos + 4:pos + 8])[0]
        body = data[pos + 8:pos + 8 + clen]
        if cid == b"fmt ":
            fmt = struct.unpack("<HHIIHH", body[:16])
        elif cid == b"data":
            size = clen
        pos += 8 + clen + (clen & 1)
    if fmt is None or size is None:
        raise ValueError("missing fmt or data chunk")
    _, channels, rate, _, align, bits = fmt
    return rate, channels, bits, size // align


def start(f: int, rate: int, fps: int) -> int:
    return (f * rate) // fps


def cue_sample(seconds: float, rate: int, samples: int) -> int:
    # round half away from zero of the exact binary value of seconds * rate (as the double product is computed)
    prod = Decimal(seconds * rate)
    s = int(prod.to_integral_value(rounding=ROUND_HALF_UP)) if prod >= 0 else -int((-prod).to_integral_value(rounding=ROUND_HALF_UP))
    return min(max(s, 0), samples - 1)


def main(argv):
    if len(argv) != 2:
        print(__doc__)
        return 2
    pkg = Path(argv[1])
    feed = json.loads((pkg / "visual_feed.json").read_text(encoding="utf-8"))
    events = json.loads((pkg / "visual_events.json").read_text(encoding="utf-8"))
    manifest = json.loads((pkg / "av_manifest.json").read_text(encoding="utf-8"))
    bad = []

    def expect(cond, msg):
        if not cond:
            bad.append(msg)

    expect(feed.get("schema") == "midigenesis.visual-feed" and feed.get("version") == 1, "schema/version")
    rate, channels, bits, samples = wav_header(pkg / feed["audio"]["file"])
    fps = feed["fps"]
    expect(bits == 16, "wav bits")
    expect(feed["audio"]["sampleRate"] == rate, "sampleRate vs WAV header")
    expect(feed["audio"]["channels"] == channels, "channels vs WAV header")
    expect(feed["audio"]["samples"] == samples, "samples vs WAV header")
    for key, name in (("audio", feed["audio"]["file"]), ("events", feed["events"]["file"])):
        h = hashlib.sha256((pkg / name).read_bytes()).hexdigest()
        expect(feed[key]["sha256"] == h, f"{key} sha256")
        expect(manifest["files"].get(name) == h, f"{name} sha256 vs manifest")

    # Frames: smallest F with start(F) >= samples, computed by the ceiling of a rational.
    frames = int(-(-Fraction(samples * fps, rate) // 1))
    while start(frames, rate, fps) < samples:
        frames += 1
    while frames > 1 and start(frames - 1, rate, fps) >= samples:
        frames -= 1
    expect(feed["frames"] == frames, f"frames {feed['frames']} != {frames}")
    covered = 0
    for f in range(frames):  # tiling: contiguous, no gaps, ends at the audio length
        a, b = start(f, rate, fps), min(start(f + 1, rate, fps), samples)
        expect(a == covered and b > a, f"frame {f} range [{a},{b})")
        covered = b
    expect(covered == samples, "frames do not cover the audio exactly")

    def check_cue(kind, i, cue, seconds):
        s = cue_sample(seconds, rate, samples)
        f = ((s + 1) * fps - 1) // rate  # the frame f with start(f) <= s < start(f + 1)
        expect(cue["sample"] == s, f"{kind}[{i}] sample {cue['sample']} != {s}")
        expect(cue["frame"] == f, f"{kind}[{i}] frame {cue['frame']} != {f}")
        expect(start(f, rate, fps) <= s < start(f + 1, rate, fps), f"{kind}[{i}] not inside its frame")
        expect(cue["seconds"] == seconds, f"{kind}[{i}] seconds")

    secs = events["sections"]
    expect(len(feed["sectionCues"]) == len(secs), "section cue count")
    points = [p["sample"] for p in manifest["alignment"]["points"] if p["kind"] == "section_start"]
    for i, (cue, sec) in enumerate(zip(feed["sectionCues"], secs)):
        check_cue("section", i, cue, sec["startSeconds"])
        expect(cue["label"] == sec["label"] and cue["presetSlot"] == i, f"section[{i}] label/slot")
        if i < len(points):
            expect(cue["sample"] == points[i], f"section[{i}] sample vs av_manifest alignment point")
    beats = events["beats"]
    expect(len(feed["beatCues"]) == len(beats), "beat cue count")
    for i, (cue, b) in enumerate(zip(feed["beatCues"], beats)):
        check_cue("beat", i, cue, b["seconds"])
        expect(cue["tick"] == b["tick"] and cue["energy"] == b["energy"] and cue["downbeat"] == b["downbeat"], f"beat[{i}] fields")

    if bad:
        for m in bad[:50]:
            print("MISMATCH", m)
        print(f"alignment FAILED: mismatches={len(bad)}")
        return 1
    print(f"alignment ok: frames={frames} section_cues={len(secs)} beat_cues={len(beats)} mismatches=0")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
