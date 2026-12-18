"""RG7 register guard (owner ruling "Guard, accept <90") and the report-only playable ranges, on synthetic MIDI; then,
when Music's private store is on this machine, the ruling's fixtures (read in place, nothing copied)."""
import json
from pathlib import Path
import struct
import sys

here = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(here))
import review_evidence as ev


def track(name, notes, channel=0):
    events = [(0, b"\xff\x03" + bytes([len(name)]) + name.encode())]
    for tick, key in notes:
        events += [(tick, bytes([0x90 | channel, key, 100])), (tick + 1, bytes([0x80 | channel, key, 0]))]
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


def smf(*tracks):
    return b"MThd" + struct.pack(">IHHH", 6, 1, len(tracks), 480) + b"".join(tracks)


def song(ep, organ, kick):
    return smf(track("14 Electric piano", [(i * 480, k) for i, k in enumerate(ep)]),
               track("15 Organ", [(i * 480, k) for i, k in enumerate(organ)]),
               track("01 Kick", [(i * 480, k) for i, k in enumerate(kick)], 9))


O = song([45, 47, 49, 52], [48, 50, 52], [36, 36])
r = ev.register_check(O, O)
assert r["codes"] == [] and not r["blocking"] and "01 Kick" not in r["lanes"]          # O passes; drum lanes exempt
# EP up an octave: median +12, two notes above 52 + 7: both codes. Organ inside [41, 59], median +7: passes.
cand = song([57, 59, 61, 64], [55, 57, 59], [80, 80])
r = ev.register_check(cand, O)
assert r["flagged"] == ["14 Electric piano"] and r["codes"] == ["register_median_shift", "register_out_of_range"]
assert r["lanes"]["14 Electric piano"]["shift"] == 12 and r["lanes"]["14 Electric piano"]["out"] == 2 and r["blocking"]
assert r["lanes"]["15 Organ"]["shift"] == 7 and r["lanes"]["15 Organ"]["codes"] == []
# One note 8 above O's maximum: out of range with a small median shift.
r = ev.register_check(song([45, 47, 49, 60], [48, 50, 52], [36]), O)
assert r["lanes"]["14 Electric piano"]["codes"] == ["register_out_of_range"]
# The owner's settings: report_only keeps the codes but never blocks; a wider margin clears the out-of-range note.
r = ev.register_check(cand, O, dict(report_only=True))
assert r["codes"] and not r["blocking"]
assert ev.register_check(song([45, 47, 49, 60], [48, 50, 52], [36]), O, dict(margin=8))["codes"] == []
# Playable ranges are a report: EP and organ known, an unlisted lane is "unknown".
p = ev.playable_range(smf(track("14 Electric piano", [(0, 110)]), track("22 Zither", [(0, 60)])))
assert p["lanes"]["14 Electric piano"]["outside"] == 1 and p["lanes"]["22 Zither"] == "unknown"

# Missing lanes are named, never skipped silently (report only): O's organ gone, a new zither in the candidate.
r = ev.register_check(smf(track("14 Electric piano", [(0, 45)]), track("22 Zither", [(0, 60)])), O)
assert r["missing_lanes"] == dict(o_only=["15 Organ"], cand_only=["22 Zither"]) and "01 Kick" not in str(r["missing_lanes"])
# Decision 154: the harmony rules (HD1, pcset30, bass_line) block by default; each has its own report_only switch.
OFF = dict(report_only=True, pcset30_report_only=True, bass_line_report_only=True)
O2 = smf(track("13 Clavinet", [(i * 480, k) for i, k in enumerate([48, 52, 55, 60])]),
         track("21 Strings", [(i * 480, k) for i, k in enumerate([60, 64, 67, 72])]))
C2 = smf(track("13 Clavinet", [(i * 480, k) for i, k in enumerate([45, 48, 52, 57])]),
         track("21 Strings", [(i * 480, k) for i, k in enumerate([60, 64, 67, 72])]))
h = ev.harmony_drift(C2, O2)
assert h["flagged"] == ["13 Clavinet"] and h["blocking"] and h["lanes"]["13 Clavinet"]["moved"] == 4
assert h["rules"]["HD1"] == dict(codes=["harmony_same_interval"], lanes=["13 Clavinet"], blocking=True)   # HD1 fails
assert not ev.harmony_drift(C2, O2, rule=OFF)["blocking"] and ev.harmony_drift(O2, O2)["rules"]["HD1"]["lanes"] == []
assert not ev.harmony_drift(C2, O2, rule=dict(OFF, report_only=True))["rules"]["HD1"]["blocking"]
# HD1 passes when moves are mixed: strings up 2, 1, 4, 4 (50%, not over half) though every pitch class is new, so
# pcset30 fails there (4/4 new) and passes on one new class of four (25%).
C6 = smf(track("13 Clavinet", [(i * 480, k) for i, k in enumerate([48, 52, 55, 60])]),
         track("21 Strings", [(i * 480, k) for i, k in enumerate([62, 65, 71, 76])]))
C7 = smf(track("13 Clavinet", [(i * 480, k) for i, k in enumerate([48, 52, 55, 60])]),
         track("21 Strings", [(i * 480, k) for i, k in enumerate([60, 64, 67, 74])]))
h6, h7 = ev.harmony_drift(C6, O2), ev.harmony_drift(C7, O2)
assert h6["rules"]["HD1"]["lanes"] == [] and h6["rules"]["pcset30"] == dict(codes=["harmony_pcset"], lanes=["21 Strings"],
                                                                            blocking=True) and h6["blocking"], h6["rules"]
assert not ev.harmony_drift(C6, O2, rule=dict(pcset30_report_only=True))["blocking"]
assert h7["lanes"]["21 Strings"]["new_pc_share"] == 0.25 and not h7["blocking"] and h7["codes"] == [], h7["rules"]
assert h6["missing_lanes"] == dict(o_only=[], cand_only=[])
assert ev.harmony_drift(smf(track("21 Strings", [(0, 60)])), O2)["missing_lanes"]["o_only"] == ["13 Clavinet"]
assert h["lanes"]["13 Clavinet"]["chord_tone_share_o"] == 1.0 and h["lanes"]["21 Strings"]["codes"] == []
assert ev.harmony_drift(C2, O2, rule=dict(report_only=False))["blocking"]
# Harmcheck v2 view: at each onset the clavinet's pitch class is not in O's set for the lane there (A vs C, C vs E,
# E vs G, A vs C): 4 of 4 new; pcset30 makes harmony_pcset blocking, report only otherwise.
assert h["lanes"]["13 Clavinet"]["new_pc"] == 4 and "harmony_pcset" in h["lanes"]["13 Clavinet"]["codes"]
assert ev.harmony_drift(C2, O2, rule=dict(pcset30=True))["blocking"]
# bass_line: O's lowest notes (the bass) must keep their pitch class in the same lane; the strings above may change.
O5 = smf(track("09 Synth bass", [(0, 36), (480, 43)]), track("21 Strings", [(0, 60), (480, 64)]))
assert ev.harmony_drift(smf(track("09 Synth bass", [(0, 48), (480, 43)]), track("21 Strings", [(0, 62), (480, 65)])),
                        O5)["bass_line"]["09 Synth bass"]["codes"] == []                  # an octave keeps the class
bl = ev.harmony_drift(smf(track("09 Synth bass", [(0, 38), (480, 43)]), track("21 Strings", [(0, 60), (480, 64)])),
                      O5)["bass_line"]["09 Synth bass"]
assert bl["changed"] == 1 and bl["codes"] == ["bass_line_changed"]
assert ev.harmony_drift(smf(track("09 Synth bass", [(0, 38), (480, 43)]), track("21 Strings", [(0, 60), (480, 64)])),
                        O5)["rules"]["bass_line"]["blocking"]                               # bass_line fails (C to D, off key)
assert not ev.harmony_drift(smf(track("09 Synth bass", [(0, 38), (480, 43)]), track("21 Strings", [(0, 60), (480, 64)])),
                            O5, rule=dict(bass_line_report_only=True))["rules"]["bass_line"]["blocking"]
# bass_snap uses the pitch-class distance: -11 (E to F) and -13 (F to E), an octave plus a 1-semitone in-key snap,
# pass; +-3 fails. The strings spell C major so the inferred scale is complete.
scale_run = [(i * 480, k) for i, k in enumerate([60, 62, 64, 65, 67, 69, 71])]
for start, move, ok in ((40, -11, True), (41, -13, True), (40, 3, False), (40, -3, False)):
    ob = smf(track("09 Synth bass", [(0, start), (480, 43)]), track("21 Strings", scale_run))
    cb = smf(track("09 Synth bass", [(0, start + move), (480, 43)]), track("21 Strings", scale_run))
    row = ev.harmony_drift(cb, ob)["lanes"]["09 Synth bass"]
    assert (row["bass_bad_moves"] == 0) == ok, (move, row)
    # The lowest part (bass_line) allows the same +-1/+-2 in-key snap and nothing else (decision 154).
    r = ev.harmony_drift(cb, ob)
    assert r["rules"]["bass_line"]["blocking"] != ok and (r["bass_line"]["09 Synth bass"]["snaps"] == 1) == ok, (move, r)
# Legato (decision 154, both blocking by default): a chop lane (13) note held longer than O's flags legato_stretch
# (rule legato); a lane held over 1.25x O's flags legato_ratio (rule held_ratio).
def held(name, notes):
    events = [(0, b"\xff\x03" + bytes([len(name)]) + name.encode())]
    for tick, key, length in notes:
        events += [(tick, bytes([0x90, key, 100])), (tick + length, bytes([0x80, key, 0]))]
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
OL = smf(held("13 Clavinet", [(0, 60, 60), (480, 62, 60)]), held("21 Strings", [(0, 64, 400)]))
CL = smf(held("13 Clavinet", [(1, 60, 200), (480, 62, 60)]), held("21 Strings", [(0, 64, 600)]))
lg = ev.legato_check(CL, OL)
assert lg["lanes"]["13 Clavinet"]["longer_than_o"] == 1 and lg["lanes"]["13 Clavinet"]["largest_stretch"] == 140
assert lg["lanes"]["21 Strings"]["codes"] == ["legato_ratio"] and lg["blocking"] and ev.legato_check(OL, OL)["codes"] == []
assert not ev.legato_check(CL, OL, dict(stretch_report_only=True, ratio_report_only=True))["blocking"]
# legato fails alone: one clav note 10 ticks longer (lane held x1.08); passes when the clav notes are not longer.
r = ev.legato_check(smf(held("13 Clavinet", [(0, 60, 70), (480, 62, 60)]), held("21 Strings", [(0, 64, 400)])), OL)
assert r["rules"]["legato"] == dict(codes=["legato_stretch"], lanes=["13 Clavinet"], blocking=True), r["rules"]
assert r["rules"]["held_ratio"]["lanes"] == [] and r["blocking"]
assert not ev.legato_check(smf(held("13 Clavinet", [(0, 60, 70), (480, 62, 60)]), held("21 Strings", [(0, 64, 400)])),
                           OL, dict(stretch_report_only=True))["blocking"]
# held_ratio fails at 1.5x (strings 600 vs 400) and passes at 1.2x (480); the shorter clav note passes legato.
r = ev.legato_check(smf(held("13 Clavinet", [(0, 60, 60), (480, 62, 50)]), held("21 Strings", [(0, 64, 600)])), OL)
assert r["rules"]["held_ratio"] == dict(codes=["legato_ratio"], lanes=["21 Strings"], blocking=True), r["rules"]
assert r["rules"]["legato"]["lanes"] == [] and not ev.legato_check(smf(held("13 Clavinet", [(0, 60, 60), (480, 62, 50)]),
    held("21 Strings", [(0, 64, 600)])), OL, dict(ratio_report_only=True))["blocking"]
r = ev.legato_check(smf(held("13 Clavinet", [(0, 60, 60), (480, 62, 50)]), held("21 Strings", [(0, 64, 480)])), OL)
assert r["codes"] == [] and not r["blocking"] and r["missing_lanes"] == dict(o_only=[], cand_only=[])
assert ev.legato_check(smf(held("13 Clavinet", [(0, 60, 60)])), OL)["missing_lanes"]["o_only"] == ["21 Strings"]
# A diatonic move (C major: every note up two degrees, mixed semitone steps) flags harmony_same_degree.
O3 = smf(track("13 Clavinet", [(i * 480, k) for i, k in enumerate([48, 50, 52, 53, 55, 57, 59])]),
         track("21 Strings", [(i * 480, 60) for i in range(7)]))
C3 = smf(track("13 Clavinet", [(i * 480, k) for i, k in enumerate([52, 53, 55, 57, 59, 60, 62])]),
         track("21 Strings", [(i * 480, 60) for i in range(7)]))
d = ev.harmony_drift(C3, O3)["lanes"]["13 Clavinet"]
assert "harmony_same_degree" in d["codes"] and d["moved_views"]["degree"] == dict(shift=2, share=1.0), d
# One moved note in a long lane is a nudge, not a transposition.
C4 = smf(track("13 Clavinet", [(i * 480, k) for i, k in enumerate([48, 50, 52, 53, 55, 57, 60])]),
         track("21 Strings", [(i * 480, 60) for i in range(7)]))
assert "harmony_same_degree" not in ev.harmony_drift(C4, O3)["codes"]   # (its one lowest-part change is bass_line's)
assert ev.harmony_drift(C2, O2, "13 Clavinet")["flagged"] == [] and ev.harmony_drift(O2, O2)["flagged"] == []

MW = Path("C:/GIT/MidiGenesis-tmp/funk/music-work")
if (MW / "ledger/store").is_dir():
    P = {d["id"]: d for d in json.loads((MW / "a8-hookcap/parents.json").read_text())}
    P.update({d["id"]: d for d in json.loads((MW / "ledger/parents-v3titles.json").read_text())})
    raw = lambda step: (MW / "ledger/store" / step[:3] / step / "song.mid").read_bytes()
    o = lambda step: Path(P[step[:3]]["midi"]).read_bytes()
    for step in ("076-s007", "089-s009", "117-s011", "133-s016"):
        assert ev.register_check(raw(step), o(step))["blocking"], step
    ep = ev.register_check(raw("133-s016"), o("133-s016"))["lanes"]["14 Electric piano"]
    assert (ep["out"], ep["shift"]) == (2, 9), ep
    assert "14 Electric piano" in ev.register_check(raw("076-s007"), o("076-s007"))["flagged"]
    assert "15 Organ" in ev.register_check(raw("089-s009"), o("089-s009"))["flagged"]
    for step in ("057-s005", "124-s002", "119-s001", "129-s009", "189-s008"):
        assert ev.register_check(raw(step), o(step))["codes"] == [], step
    assert not [t for t in P if ev.register_check(Path(P[t]["midi"]).read_bytes(), Path(P[t]["midi"]).read_bytes())["codes"]]
    hd = ev.harmony_drift(raw("095-s003"), o("095-s003"))["flagged"]
    assert {"18 Alto sax", "13 Clavinet", "09 Synth bass"} <= set(hd), hd
    # Music's hand-found whole-lane diatonic moves flag; 057-s005 and 169-s002 stay clean.
    for step, want in (("124-s002", {"08 Electric bass, finger and slap"}), ("119-s001", {"13 Clavinet", "17 Trumpet"}),
                       ("129-s009", {"17 Trumpet"}), ("189-s008", {"13 Clavinet", "19 Trombone"})):
        assert want <= set(ev.harmony_drift(raw(step), o(step))["flagged"]), step
    # 037-s002's clavinet moves are mostly exact octaves (pitch class kept): octave_moves, no degree flag; its 8
    # re-voiced lowest-part notes are bass_line's (Music revoked 037-s002 for them).
    cl = ev.harmony_drift(raw("037-s002"), o("037-s002"))["lanes"]["13 Clavinet"]
    assert cl["codes"] == ["bass_line_changed"] and cl["octave_moves"] > cl["moved"] and cl["revoice_share"] is not None, cl
    # Music's harmcheck v2 numbers (ledger/harmcheck.py) are reproduced.
    assert ev.harmony_drift(raw("124-s002"), o("124-s002"))["lanes"]["08 Electric bass, finger and slap"]["new_pc"] == 405
    assert ev.harmony_drift(raw("129-s009"), o("129-s009"))["lanes"]["17 Trumpet"]["new_pc"] == 196
    assert ev.harmony_drift(raw("037-s002"), o("037-s002"))["lanes"]["09 Synth bass"]["new_pc"] == 62
    # Legato fixtures (Music: 169-s002 CLAV x6.17, brass pad x2.10, EP x1.38; the strict steps are clean).
    lg = ev.legato_check(raw("169-s002"), o("169-s002"))
    assert {"13 Clavinet", "14 Electric piano", "23 Brass pad"} <= set(lg["flagged"]), lg["flagged"]
    assert round(lg["lanes"]["13 Clavinet"]["ratio"], 2) == 6.17
    for step in ("057-s005", "076-s008", "103-s006", "133-s018", "137-s025", "148-s006"):
        assert ev.legato_check(raw(step), o(step))["codes"] == [], step
    for step, lead in (("057-s005", "15 Organ"), ("169-s002", "22 Mono synth lead")):
        assert ev.harmony_drift(raw(step), o(step), lead)["flagged"] == [], step   # the lead lane is skipped
    # bass_line (a31's lowpc.py counts: 057 591 lowest, 0 changed, 4 snaps; 169 675, 0, 60): 137-s024's clavinet
    # (keys 34/36 from tick 22803) and 037-s002's clavinet (8 notes from tick 95902) flag.
    bl = ev.harmony_drift(raw("057-s005"), o("057-s005"), "15 Organ")["bass_line"]
    assert [sum(v[k] for v in bl.values()) for k in ("lowest", "changed", "snaps")] == [591, 0, 4]
    bl = ev.harmony_drift(raw("169-s002"), o("169-s002"), "22 Mono synth lead")["bass_line"]
    assert [sum(v[k] for v in bl.values()) for k in ("lowest", "changed", "snaps")] == [675, 0, 60]
    bl = ev.harmony_drift(raw("137-s024"), o("137-s024"), "20 Tenor sax")["bass_line"]["13 Clavinet"]
    assert bl["codes"] == ["bass_line_changed"] and bl["first_tick"] == 22803 and set(bl["keys"]) == {34, 36}
    bl = ev.harmony_drift(raw("037-s002"), o("037-s002"), "25 Talking synth")["bass_line"]["13 Clavinet"]
    assert (bl["changed"], bl["first_tick"]) == (8, 95902)
    print("register_test: private fixtures checked (%d O)" % len(P))
print("register_test: OK")
