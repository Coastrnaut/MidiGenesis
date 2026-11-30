#!/usr/bin/env python3
"""MG-295 self-test of the independent SMF reader (tests/oracles/smf_reader_independent.py) on hand-built bytes:
running status, note-on velocity 0 as note-off, meta and SysEx lengths, multi-byte delta times, and corrupt files
that must be rejected. Also checks the lane interpolation and keyswitch expectation helpers on small cases."""
import importlib.util
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("smf_reader_independent", HERE.parent / "oracles" / "smf_reader_independent.py")
R = importlib.util.module_from_spec(spec)
spec.loader.exec_module(R)

failures = []


def check(name, cond):
    if not cond:
        failures.append(name)


def chunk(cid, body):
    return cid + len(body).to_bytes(4, "big") + body


def smf(*tracks, fmt=1, division=480):
    return chunk(b"MThd", fmt.to_bytes(2, "big") + len(tracks).to_bytes(2, "big") + division.to_bytes(2, "big")) + b"".join(chunk(b"MTrk", t) for t in tracks)


EOT = b"\x00\xff\x2f\x00"
# delta 0 note-on C4 v100; running status: delta 0x83 0x60 (480) note-on vel 0 (= off); delta 0 CC7=100 ...
track = (b"\x00\x90\x3c\x64" + b"\x83\x60\x3c\x00" + b"\x00\xb0\x07\x64" + b"\x00\xe0\x00\x40" + b"\x00\xd0\x10"
         + b"\x00\xf0\x03\x7e\x00\x09" + b"\x00\xff\x03\x04Lead" + b"\x00\xc0\x05" + b"\x81\x00\x80\x3c\x40" + EOT)
# the last note-off has no note-on: reader must refuse it in note_spans but parse it
data = smf(b"\x00\xff\x51\x03\x07\xa1\x20" + EOT, track)
f = R.parse_smf(data)
check("division", f["division"] == 480)
check("two tracks", len(f["tracks"]) == 2)
ev = f["tracks"][1]
check("note on", ev[0] == {"tick": 0, "kind": "note_on", "ch": 0, "key": 60, "vel": 100})
check("running status vel0 is note off at 480", ev[1]["kind"] == "note_off" and ev[1]["tick"] == 480)
check("cc", ev[2]["kind"] == "cc" and ev[2]["num"] == 7 and ev[2]["value"] == 100)
check("bend centre", ev[3]["kind"] == "bend" and ev[3]["value"] == 0)
check("pressure", ev[4]["kind"] == "pressure" and ev[4]["value"] == 16)
check("sysex", ev[5]["kind"] == "sysex" and ev[5]["data"] == b"\x7e\x00\x09")
check("name", ev[6]["kind"] == "meta" and ev[6]["data"] == b"Lead")
check("program", ev[7]["kind"] == "program" and ev[7]["value"] == 5)
check("two-byte delta", ev[8]["tick"] == 480 + 128)
check("tempo", R.tempo_list(f["tracks"][0]) == [(0, 500000)])
try:
    R.note_spans(ev)
    check("unmatched note-off rejected", False)
except R.SmfError:
    pass
check("spans", R.note_spans(ev[:2]) == [(0, 480, 60, 100)])

corrupt = {
    "bad magic": b"MThx" + data[4:],
    "truncated chunk": data[:-3],
    "five-byte vlq": smf(b"\x81\x81\x81\x81\x01\x90\x3c\x64" + EOT),
    "missing data byte": smf(b"\x00\x90\x3c"),
    "no running status": smf(b"\x00\x3c\x64" + EOT),
    "no end of track": smf(b"\x00\x90\x3c\x64"),
    "data after eot": smf(EOT + b"\x00\x90\x3c\x64"),
    "track count": chunk(b"MThd", b"\x00\x01\x00\x03\x01\xe0") + chunk(b"MTrk", EOT),
    "smpte": smf(EOT, division=0xE728),
}
for name, raw in corrupt.items():
    try:
        R.parse_smf(raw)
        failures.append("corrupt accepted: " + name)
    except R.SmfError:
        pass

check("round half away +", R.round_half_away(5, 2) == 3)
check("round half away -", R.round_half_away(-5, 2) == -3)
check("round down", R.round_half_away(4, 3) == 1)
lane = {"points": [{"tick": 0, "value": 0}, {"tick": 4, "value": 3}], "interpolation": "linear", "resolution_ticks": 1}
check("linear lane", R.lane_events(lane, 480, [(0, 4, 4)]) == [(0, 0), (1, 1), (2, 2), (4, 3)])  # t=3 -> 2 dropped
check("bar ticks 3/4", R.bar_to_tick(2, [(0, 3, 4)], 480) == 2880)
amap = {"lead_ticks": 30, "length_ticks": 30, "velocity": 100,
        "entries": {"normal": {"mode": "keyswitch", "pitch": 24}, "staccato": {"mode": "keyswitch", "pitch": 25}}}
ks, cc, clamped, mixed = R.expected_articulation([(0, 60, 1), (480, 62, 1), (960, 64, 0), (960, 70, 1)], amap)
check("keyswitch expectation", ks == [(0, 30, 25, 100), (930, 960, 24, 100)] and clamped == 1 and mixed == 1 and cc == [])

if failures:
    for f_ in failures:
        print("FAIL " + f_)
    sys.exit(1)
print("smf_reader_selftest: OK (%d corrupt inputs rejected)" % len(corrupt))
