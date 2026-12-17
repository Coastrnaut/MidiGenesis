"""F16 (MG-3623): per-metric explanations. Synthetic reports and MIDI only, plus one fixture run of suggest."""
import copy
import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

folder = Path(sys.argv[1]).resolve()
here = Path(__file__).resolve().parents[1]
root = here.parents[2]
sys.path.insert(0, str(here))
import review_evidence as ev
import review_summary as rs

W = {"rhythm.meter_coherence": 1, "rhythm.syncopation": 2, "expression.microtiming": 2, "expression.velocity_range": 1,
     "melody.motif_recurrence": 2, "melody.stepwise_ratio": 1, "arrangement.role_separation": 1,
     "harmony.scale_alignment": 2, "harmony.chromaticism": 1, "melody.leap_recovery": 0}


def report(values, extra_known=(), unknown=None):
    """A suggest-shaped report whose CHART side has the 13 funk units (MIDI adds energy_arc_fit 0.5 at 2 units)."""
    out = {}
    for side, add in (("chart", {}), ("midi", {"longform.energy_arc_fit": (2, 0.5)})):
        weights = {k: w for k, w in W.items() if w and k in values}
        weights.update({k: w for k, (w, _) in add.items()})
        vals = dict(values, **{k: v for k, (_, v) in add.items()})
        total = sum(weights.values())
        terms = {k: dict(value=vals[k], weight=w/total, contribution=w*vals[k]/total) for k, w in weights.items()}
        out[side] = dict(score=sum(t["contribution"] for t in terms.values()), coverage=total/(20 if side == "chart" else 20),
                         terms=terms, known={k: 0 for k in list(vals)+list(extra_known)}, unknown=dict(unknown or {}))
    out["midi"]["melody"] = dict(weighted_terms_track="10 Scratch guitar", melody_source="fallback",
                                 melody_source_tracks=["11 Organ"], note="no Lead-role track")
    return out


base = {k: 0.5 for k, w in W.items() if w}
parent = report(base, extra_known=["melody.leap_recovery"])

# 147: a known term (leap recovery, weight 0) is lost while every weighted term and the coverage stay the same.
child = report(base, unknown={"melody.leap_recovery": "unknown: no leaps"})
e = ev.term_explanations(parent, child)
assert e["sides"]["chart"]["coverage"][0] == e["sides"]["chart"]["coverage"][1]
assert e["sides"]["chart"]["lost"] == ["melody.leap_recovery"] and not e["sides"]["chart"]["comparable"]
assert any("lost known term melody.leap_recovery (unknown: no leaps)" in r for r in e["refusals"]), e["refusals"]
assert e["audio"].startswith("not measured")

# 006: a tie made of two offsetting terms is reported as a tie with both terms named.
tied = dict(base)
tied["melody.stepwise_ratio"] += 0.02      # 1 unit up
tied["arrangement.role_separation"] -= 0.02  # 1 unit down
e = ev.term_explanations(parent, report(tied, extra_known=["melody.leap_recovery"]))
assert e["sides"]["chart"]["tie"] and e["sides"]["midi"]["tie"] and not e["refusals"]
moved = {r["metric"] for r in e["sides"]["chart"]["terms"] if abs(r["points"]) > 1e-9}
assert moved == {"melody.stepwise_ratio", "arrangement.role_separation"}
assert e["sides"]["chart"]["weakest"] == "arrangement.role_separation"
assert set(e["shared_sources"]["terms"]) >= moved and e["shared_sources"]["independent_votes"] is False

# The weakest change is the term with the lowest points, not the first moved term by name: here the alphabetically
# first moved term (arrangement.role_separation) gains and melody.stepwise_ratio loses.
mixed = dict(base)
mixed["arrangement.role_separation"] += 0.04
mixed["melody.stepwise_ratio"] -= 0.02
e = ev.term_explanations(parent, report(mixed, extra_known=["melody.leap_recovery"]))
assert e["sides"]["chart"]["weakest"] == "melody.stepwise_ratio", e["sides"]["chart"]["weakest"]
assert ev.term_explanations(parent, report(dict(base, **{"melody.stepwise_ratio": 0.6}),
                                           extra_known=["melody.leap_recovery"]))["sides"]["chart"]["weakest"] is None

# The four private gains: one velocity percentile unit is +0.06056935 CHART and +0.05249344 MIDI points.
up = dict(base, **{"expression.velocity_range": 64/127})
low = dict(base, **{"expression.velocity_range": 63/127})
e = ev.term_explanations(report(low), report(up))
v = e["velocity"]
assert v["units"] == 1 and v["reconciled"] and abs(v["chart_points_per_unit"] - 0.06056935190793) < 1e-12
assert abs(100*e["sides"]["midi"]["delta"] - 0.05249343832021) < 1e-12

# Melody naming and the plain lines.
lines = rs.explanation_lines(e)
assert "10 Scratch guitar" in lines[0] and "11 Organ" in lines[0] and "fallback" in lines[0]
assert any(l.startswith("velocity span 63 -> 64") for l in lines)


def smf(notes, ppq=480):
    """One-track SMF with 4/4 and the given (start, pitch, velocity) notes, each one 60 ticks long."""
    events = [(0, b"\xff\x58\x04\x04\x02\x18\x08")]
    for start, pitch, vel in notes:
        events += [(start, bytes([0x90, pitch, vel])), (start + 60, bytes([0x80, pitch, 0]))]
    events.sort(key=lambda e: e[0])
    data, now = b"", 0
    for tick, body in events:
        d, out = tick - now, [tick - now & 0x7F]
        d >>= 7
        while d:
            out.insert(0, 0x80 | d & 0x7F)
            d >>= 7
        data += bytes(out) + body
        now = tick
    data += b"\x00\xff\x2f\x00"
    return b"MThd" + struct.pack(">IHHH", 6, 1, 1, ppq) + b"MTrk" + struct.pack(">I", len(data)) + data


# A one-tick nudge off a beat moves the note off the sixteenth grid and raises its syncopation weakness 0.25 -> 0.9.
a = smf([(0, 60, 90), (480, 62, 90), (960, 64, 90)])
b = smf([(0, 60, 90), (481, 62, 90), (960, 64, 90)])
e = ev.term_explanations(parent, parent, a, b)
t = e["timing"]
assert t["moved"] == 1 and t["one_tick"] == 1 and t["one_tick_only"] and t["one_tick_off_grid"] == 1
assert abs(t["weakness_gain"] - 0.65) < 1e-12 and t["first"][0]["on_beat"] == [True, False]
assert ev.term_explanations(parent, parent, a, smf([(0, 60, 90)]))["timing"]["status"].startswith("note counts differ")

# The product report carries the melody source and unknown reasons (fixture, real binary).
with tempfile.TemporaryDirectory() as tmp:
    mid = Path(tmp)/"r.mid"
    cli = folder/"midigenesis.exe"
    src = root/"tests/fixtures/chart/funk-002.mgchart"
    subprocess.check_call([cli, "midi-export", src, "--out", mid, "--dialect", "funk", "--credit", "Pair A"])
    real = json.loads(subprocess.check_output([cli, "suggest", src, "--reference-midi", mid, "--dialect", "funk",
                                               "--lead", "CLAV", "--weights", "funk", "--json"]))
    m = real["midi"]["melody"]
    assert m["weighted_terms_track"] == real["track"] and m["melody_source"] in ("lead", "theme", "fallback", "none")
    assert all(r.startswith("unknown: ") for r in real["midi"]["unknown"].values()) and real["midi"]["unknown"]
    assert "melody.stepwise_ratio" in real["midi"]["explanations"]
    same = ev.term_explanations(real, copy.deepcopy(real))
    assert same["sides"]["chart"]["tie"] and not same["refusals"]
print("term_explanation_test: OK")
