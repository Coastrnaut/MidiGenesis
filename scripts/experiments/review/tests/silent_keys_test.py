"""Research 2026-12-16: silent_new counts candidate notes the kit cannot sound whose matching parent (or O) note
sounded (schema mg.kit.keymap/1). Blocking by default (owner decision 140); a receipt clears its cell."""
from pathlib import Path
import json
import struct
import tempfile
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import review_evidence as ev


def track(name, notes):
    """One MTrk chunk: a track-name meta event, then each (tick, key) as a 1-tick note on channel 1."""
    events = [(0, b"\xff\x03" + bytes([len(name)]) + name.encode())]
    for tick, key in notes:
        events += [(tick, bytes([0x90, key, 100])), (tick + 1, bytes([0x80, key, 0]))]
    data, now = b"", 0
    for tick, body in sorted(events, key=lambda e: e[0]):
        d, out = tick - now, [(tick - now) & 0x7F]
        d >>= 7
        while d:
            out.insert(0, 0x80 | d & 0x7F)
            d >>= 7
        data += bytes(out) + body
        now = tick
    data += b"\x00\xff\x2f\x00"
    return b"MTrk" + struct.pack(">I", len(data)) + data


def smf(fx, pad):
    return b"MThd" + struct.pack(">IHHH", 6, 1, 2, 480) + track("23 FX hits", fx) + track("09 Pad", pad)


KEYMAP = {"schema": "mg.kit.keymap/1", "note": "synthetic two-lane map, no kit data",
          "lanes": {"23 FX hits": {"keys": [60]}, "09 Pad": {"shift": -12, "ranges": [[40, 72]], "probed": [[30, 90]]}}}
parent = smf([(0, 60), (480, 60)], [(0, 60), (480, 50)])          # pad triggers 48 and 38 (38 already silent)
child = smf([(0, 28), (481, 60)], [(0, 104), (480, 49)])         # FX 60 -> 28; pad 60 -> 104 (trigger 92, unknown)
u = ev.silent_new(KEYMAP, child, parent)
assert u["silent_new"] == 1 and u["lanes"] == {"23 FX hits": 1} and u["first"][0]["trigger"] == 28
assert u["unknown_new"] == 1 and u["by_reference"] == {"parent": 1} and u["blocking"] and u["refused"]
assert u["rule"].startswith("owner decision 140") and len(u["keymap_sha256"]) == 64
# An MG-3608 receipt proving the moved cell audible clears it.
assert ev.silent_new(KEYMAP, child, parent, proven=[("23 FX hits", 28, 100, None, None, None),
                                                     ("09 Pad", 104, 100, None, None, None)])["refused"] is False
assert ev.silent_new(KEYMAP, child, parent, report_only=True)["refused"] is False
# A note that was already silent in the parent (pad 50 -> 49, trigger 38 -> 37) is not newly silent.
assert ev.silent_new(KEYMAP, smf([(0, 60)], [(0, 49)]), smf([(0, 60)], [(0, 50)]))["silent_new"] == 0
# ...unless it sounded in O; the count is a union, each reference counted separately too.
o = smf([(0, 60)], [(0, 62)])
r = ev.silent_new(KEYMAP, smf([(0, 60)], [(0, 49)]), smf([(0, 60)], [(0, 50)]), o)
assert r["silent_new"] == 1 and r["by_reference"] == {"parent": 0, "original": 1}
assert ev.silent_new(KEYMAP, parent, parent)["silent_new"] == 0
# A note with no clear counterpart (added, or an ambiguous chord) needs review; it is never counted as 0.
added = ev.silent_new(KEYMAP, smf([(0, 60), (480, 60), (960, 28)], [(0, 60), (480, 50)]), parent)
assert added["unresolved_new"] == 1 and added["unresolved_lanes"] == {"23 FX hits": 1} and "needs_review" in added["codes"]
assert added["silent_new"] == 0
# Decision 140: a count above 0 is a broken-output refusal; --silent-report-only is for diagnostics.
report = {"chart": {"score": .9, "coverage": .65, "terms": {}, "known": {}}, "midi": {"score": .8, "coverage": .75,
          "terms": {}, "known": {}}}
e = ev.term_explanations(report, report, parent, child, keymap=KEYMAP, silent_report_only=True)
assert e["silent_new"] == 1 and not e["refusals"]
e = ev.term_explanations(report, report, parent, child, keymap=KEYMAP)
assert e["refusals"] == ["silent_new: broken output, 1 newly silent notes {'23 FX hits': 1}",
                         "needs_probe: 1 notes on keys the kit map has not probed {'09 Pad': 1}"]
assert ev.silent_new(KEYMAP, child, parent)["codes"] == ["silent_new", "needs_probe"]
assert ev.silent_new(KEYMAP, child, parent)["pairing"].startswith("event ids")
# Unknown alone blocks under its own code; a lane the map does not list is unknown on a key the reference never plays.
only = ev.silent_new({"schema": "mg.kit.keymap/1", "lanes": {"23 FX hits": {"keys": [60]}}}, smf([(0, 60)], [(0, 47)]),
                     smf([(0, 60)], [(0, 48)]))
assert only["codes"] == ["needs_probe"] and only["unknown_lanes"] == {"09 Pad": 1} and only["silent_new"] == 0
# Steps are attributed along the recorded parent chain, never by step number.
recs = {"t-s003": {"parent": "t-s001"}, "t-s001": {"parent": None}, "t-s002": {"parent": "t-s001"}}
assert ev.step_chain(recs, "t-s003") == ["t-s001", "t-s003"]
files = {"O": parent, "t-s001": parent, "t-s003": child, "t-s002": parent}
rows = ev.silent_by_step(KEYMAP, recs, "t-s003", files.get)
assert [(r["step"], r["parent"], r["silent_new"]) for r in rows] == [("t-s001", "O", 0), ("t-s003", "t-s001", 1)]
for broken in ({"a": {"parent": "b"}, "b": {"parent": "a"}}, {"a": {"parent": "zz"}}):
    try:
        ev.step_chain(broken, "a")
    except ValueError:
        pass
    else:
        raise AssertionError("broken chain accepted")
# MG-4847: a lane is found by its exact name, its exact code or its number, never by words, and no lane of a map of the
# other dialect is used (its numbers mean other instruments).
FUNK = ["09 Synth bass", "11 Chord chops guitar", "20 Tenor sax"]
assert ev.keymap_lane({"GTR": {}, "BASS": {}}, "11 Chord chops guitar", FUNK) == "GTR"
assert ev.keymap_lane({"BASS": {}, "Bass": {}, "SAX": {}}, "09 Synth bass", FUNK) is None
assert ev.keymap_lane({"11 Made-up guitar": {}, "9 Guitar": {}}, "11 Chord chops guitar", FUNK) == "11 Made-up guitar"
assert ev.keymap_lane({"11 One": {}, "011 Two": {}}, "11 Chord chops guitar", FUNK) is None
assert ev.keymap_lane({"09 Picked bass": {}, "11 Sequenced synth bass": {}}, "11 Chord chops guitar", FUNK) is None
assert ev.keymap_lane({"FX": {}}, "23 FX hits", ["23 FX hits"]) is None
for bad in ({"lanes": {"FX": {"keys": [60]}}}, dict(KEYMAP, lanes={"FX": {"keys": [128]}}),
            dict(KEYMAP, lanes={"Pad": {"ranges": [[72, 40]]}}), dict(KEYMAP, lanes={"Pad": {"range": [[1, 2]]}})):
    try:
        ev.silent_new(bad, child, parent)
    except ValueError:
        pass
    else:
        raise AssertionError("bad keymap accepted: %r" % bad)
# MG-3608 key receipts (stubbed CLI): only status "proven" clears a cell; the written key is what is asked.
class Done:
    def __init__(self, doc):
        self.returncode, self.stdout, self.stderr = 0, json.dumps(doc).encode(), b""
asked = []
def stub(args, **_):
    keys = json.loads(Path(args[args.index("--keys") + 1]).read_text(encoding="utf-8"))
    asked.append(keys)
    rows = [dict(c, status="proven" if c["track"] == "23 FX hits" else "refused", receipts=[], reason="no receipt")
            for c in keys["cells"]]
    return Done({"outcome": "refused", "keys": rows})
r = ev.silent_with_receipts(KEYMAP, child, parent, title="T1", receipts="receipts", studio="studio.exe", runner=stub)
assert asked[0]["schema"] == "mg.audibility.keys/1" and {c["key"] for c in asked[0]["cells"]} == {28, 104}
FIELDS = {"title", "track", "key", "velocity", "mix_sha256", "shift", "cc7", "cc11", "keyswitch"}
assert all(set(c) == FIELDS for c in asked[0]["cells"]), asked[0]["cells"]          # every field present, nulls allowed
pad = next(c for c in asked[0]["cells"] if c["track"] == "09 Pad")
assert pad["title"] == "T1" and pad["shift"] == -12 and pad["mix_sha256"] is None and pad["keyswitch"] is None
assert r["silent_new"] == 0 and r["unknown_new"] == 1 and r["codes"] == ["needs_probe"] and r["refused"]
assert r["receipts"]["proven"] == 1 and r["receipts"]["refused"][0]["track"] == "09 Pad"
assert ev.silent_with_receipts(KEYMAP, child, parent)["receipts"] == "none supplied"
# Event ids and pairing (mirror of `midigenesis events pair`): an octave move, a +1-tick nudge, an ambiguous chord,
# an added and a removed note.
A = smf([(0, 60), (480, 62), (960, 64), (960, 67), (1440, 69)], [(0, 48)])
B = smf([(0, 72), (481, 62), (960, 65), (960, 68), (1920, 71)], [(0, 48)])
ea, eb = ev.note_events(A), ev.note_events(B)
assert len({e["id"] for e in ea}) == len(ea) and ev.note_events(A) == ea                        # deterministic
pairs, left_a, left_b = ev.pair_events(ea, eb)
kinds = {(ea[i]["pitch"], eb[j]["pitch"]): k for j, (i, k) in pairs.items()}
assert kinds == {(60, 72): "register", (62, 62): "onset", (48, 48): "exact"}, kinds
assert sorted(ea[i]["pitch"] for i in left_a) == [64, 67, 69] and sorted(eb[j]["pitch"] for j in left_b) == [65, 68, 71]
assert ev.pair_events(ea, eb, tolerance=0)[0].get(1) is None                                   # no nudge at tolerance 0
# Group bound: a chord moved off the kit with no unique counterparts is newly silent when the parent's chord at that
# onset had no silent note and the same size; otherwise it needs review.
CH = {"schema": "mg.kit.keymap/1", "lanes": {"09 Pad": {"ranges": [[40, 80]]}}}
before = smf([(0, 60)], [(0, 60), (0, 64), (0, 67)])
after = smf([(0, 60)], [(0, 85), (0, 88), (0, 90)])               # 64 -> 88 pairs by pitch class; 2 have no pair
g = ev.silent_new(CH, after, before)
assert g["silent_new"] == 3 and g["unresolved_new"] == 0 and g["resolved_by_group_bound"] == 2
h = ev.silent_new(CH, after, smf([(0, 60)], [(0, 60), (0, 64)]))  # the parent chord is smaller: needs review
assert h["silent_new"] == 1 and h["unresolved_new"] == 2 and h["blocking_total"] == 3
assert h["split"] == {"09 Pad": {"silent": 1, "unresolved": 2, "unknown": 0}}
moved = ev.silent_new(CH, smf([(0, 60)], [(1, 85), (1, 88), (1, 90)]), before)   # the chord also moved by 1 tick
assert moved["silent_new"] == 3 and moved["unresolved_new"] == 0
# Decision 141: lengths against O's shortest note per lane (smf notes last 1 tick; build longer ones by hand).
def lens(lead):
    events = [(0, b"\xff\x03\x04Lead")]
    for tick, key, length in lead:
        events += [(tick, bytes([0x90, key, 90])), (tick + length, bytes([0x80, key, 0]))]
    data, now = b"", 0
    for tick, body in sorted(events, key=lambda e: e[0]):
        d, out = tick - now, [(tick - now) & 0x7F]
        d >>= 7
        while d:
            out.insert(0, 0x80 | d & 0x7F)
            d >>= 7
        data += bytes(out) + body
        now = tick
    data += b"\x00\xff\x2f\x00"
    return b"MThd" + struct.pack(">IHHH", 6, 1, 1, 480) + b"MTrk" + struct.pack(">I", len(data)) + data
O = lens([(0, 60, 48), (480, 62, 96)])
L = ev.length_check(lens([(0, 60, 48), (481, 62, 47), (960, 64, 30)]), O)
assert L["lanes"]["Lead"] == {"o_min": 48, "cand_min": 30, "below": 1, "exempt_one_tick": 1, "cleared": 0}
assert L["codes"] == ["needs_length_probe"] and L["refused"]
assert L["cells"] == [dict(track="Lead", key=64, velocity=90, gate_ticks=30, cc7=None, cc11=None, shift=None)]
assert not ev.length_check(lens([(0, 60, 48), (960, 64, 30)]), O, proven=[("Lead", 64, 90, None, None, 30)])["refused"]
assert ev.length_check(O, O)["below"] == 0 and not ev.length_check(L and lens([(0, 60, 20)]), O, True)["refused"]
cells = []
def gate_stub(args, **_):
    doc = json.loads(Path(args[args.index("--keys") + 1]).read_text(encoding="utf-8"))
    cells.extend(doc["cells"])
    return Done({"outcome": "ok", "keys": [dict(c, status="proven") for c in doc["cells"]]})
with tempfile.TemporaryDirectory() as tmp:
    setup = Path(tmp)/"setup.json"
    setup.write_text(json.dumps({"mix_sha256": "ab" * 32}), encoding="utf-8")
    proven, _ = ev.audibility_cells(L["cells"], "T1", "r", "s.exe", setup, runner=gate_stub)
assert proven == {("Lead", 64, 90, None, None, 30)}
assert cells[0]["gate_ticks"] == 30 and cells[0]["mix_sha256"] == "ab" * 32 and set(cells[0]) == FIELDS | {"gate_ticks"}
# cc7 and cc11 come from the controller values in effect at the note's attack.
cc = b"\x00\xff\x03\x04Lead\x00\xb0\x07\x64\x00\xb0\x0b\x50\x00\x90\x40\x5a\x10\x80\x40\x00\x00\xb0\x07\x20\x00\x90\x41\x5a\x10\x80\x41\x00\x00\xff\x2f\x00"
notes = ev.note_events(b"MThd" + struct.pack(">IHHH", 6, 1, 1, 480) + b"MTrk" + struct.pack(">I", len(cc)) + cc)
assert [(n["cc7"], n["cc11"]) for n in notes] == [(100, 80), (32, 80)]
# Decision 144 edit size (reporting only): one register move, one nudge, a 3-note ambiguous chord change counted
# as the larger of added and removed, and the doubled pad note with a velocity change.
E = ev.edit_size(smf([(0, 60), (480, 62), (960, 64), (960, 67)], [(0, 48)]),
                 smf([(0, 72), (481, 62), (960, 65), (960, 68), (960, 71)], [(0, 48)]))
assert E["paired_changed"] == 2 and E["pitch"] == 1 and E["onset"] == 1 and E["added"] == 3 and E["removed"] == 2
assert E["notes_changed"] == 5 and E["lanes_touched"] == ["23 FX hits"]
print("silent_keys_test: OK")
