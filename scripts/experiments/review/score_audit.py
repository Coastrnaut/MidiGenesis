"""Independent audit of the CHART and MIDI scores (F15, MG-3622).

This file never imports the product scorer. It rebuilds the weight table from the documented profile, recomputes
the composite from the term values, and recomputes seven terms straight from the MIDI bytes with its own reader.
It then compares every value with what `midigenesis suggest --json` reported. Official scoring is unchanged: this is
a second calculation, used to find disagreements, never to replace the product score.

Usage: python -I score_audit.py SUGGEST.json --midi REFERENCE.mid [--lead-track NAME]
"""
import argparse
import json
from pathlib import Path
import struct
import sys

TOLERANCE = 1e-12  # the largest arithmetic difference accepted as rounding; larger ones are reported
GOAL = 0.90
FLOOR = 1e-9

# The documented weight table (src/analysis/analysis.cpp commonWeights and the rnb profile), written out here so that
# a change in the product table shows up as a disagreement instead of being copied silently.
COMMON = {"harmony.scale_alignment": 2, "harmony.chord_tone_ratio": 2, "harmony.cadence_strength": 1,
          "melody.motif_recurrence": 2, "melody.stepwise_ratio": 1, "rhythm.meter_coherence": 1,
          "arrangement.role_separation": 1, "longform.energy_arc_fit": 2, "longform.theme_recurrence": 1,
          "longform.final_resolution": 1, "expression.velocity_range": 1}
EXTRA = {"rnb": {"expression.microtiming": 2, "rhythm.syncopation": 2, "harmony.chromaticism": 1}}
DERIVED = {"funk": "rnb"}
# MG-3636 industrial (research proposal 1.4, option A): 11 units; zero-weight terms are reported, never scored.
OVERRIDE = {"industrial": {"harmony.scale_alignment": 1, "harmony.chord_tone_ratio": 1, "harmony.cadence_strength": 0,
                           "longform.final_resolution": 0, "expression.velocity_range": 0,
                           "arrangement.section_contrast": 1}}
# Lanes a profile analyses as unpitched sound lanes (fixed list, never from the data).
SOUND_LANES = {"industrial": ("07 Metal hits", "08 Big impacts")}


def weight_units(profile):
    """Unnormalised weight units of a profile (funk is derived from rnb)."""
    if profile in OVERRIDE:
        units = dict(COMMON, **OVERRIDE[profile])
        return {k: w for k, w in units.items() if w > 0}
    base = DERIVED.get(profile, profile)
    if base not in EXTRA:
        raise ValueError("no independent weight table for profile " + profile)
    units = dict(COMMON)
    units.update(EXTRA[base])
    return units


def composite(values, units):
    """Composite over the known weighted terms: sum(w*v)/sum(w known); coverage = known/total weight."""
    total = sum(units.values())
    known = {k: w for k, w in units.items() if k in values}
    known_units = sum(known.values())
    rows = []
    for metric in sorted(known):
        w = known[metric]
        rows.append(dict(metric=metric, value=values[metric], units=w, share=w / known_units,
                         contribution=w * values[metric] / known_units))
    score = sum(r["contribution"] for r in rows) if known_units else None
    return dict(score=score, coverage=known_units / total, known_units=known_units, total_units=total,
                unknown=sorted(set(units) - set(known)), terms=rows)


def strict_gain(after, before, floor=FLOOR):
    """True only when after - before is strictly above the floor, on unrounded values. Equality fails."""
    return after - before > floor


def above_goal(score, goal=GOAL):
    """True only when the score is strictly above the goal, unrounded. A score equal to 0.90 fails."""
    return score > goal


def midi_relation(chart_units, chart_score, midi_only):
    """MIDI composite from the CHART composite when the shared terms match: (U*chart + sum(w*v) midi-only)/(U + W)."""
    extra_units = sum(w for w, _ in midi_only.values())
    extra = sum(w * v for w, v in midi_only.values())
    return (chart_units * chart_score + extra) / (chart_units + extra_units)


# ---- a small Standard MIDI File reader, independent of src/midi ----

def _vlq(data, i):
    value = 0
    while True:
        b = data[i]
        i += 1
        value = (value << 7) | (b & 0x7F)
        if b < 0x80:
            return value, i


def read_smf(raw):
    """Return (ppq, tracks, meters). Each track: dict(name, notes=[(start, end, pitch, velocity, channel)])."""
    if raw[:4] != b"MThd":
        raise ValueError("not a Standard MIDI File")
    length, _, count, ppq = struct.unpack(">IHHH", raw[4:14])
    if ppq & 0x8000:
        raise ValueError("SMPTE division unsupported")
    pos, tracks, meters = 8 + length, [], []
    for _ in range(count):
        if raw[pos:pos + 4] != b"MTrk":
            raise ValueError("missing MTrk chunk")
        size = struct.unpack(">I", raw[pos + 4:pos + 8])[0]
        data, i, tick, status = raw[pos + 8:pos + 8 + size], 0, 0, 0
        pos += 8 + size
        name, held, notes = "", {}, []
        while i < len(data):
            delta, i = _vlq(data, i)
            tick += delta
            if data[i] & 0x80:
                status = data[i]
                i += 1
            if status == 0xFF:
                kind = data[i]
                n, i = _vlq(data, i + 1)
                body = data[i:i + n]
                i += n
                if kind == 3 and not name:
                    name = body.decode("latin-1")
                elif kind == 0x58:
                    meters.append((tick, body[0], 2 ** body[1]))
                continue
            if status in (0xF0, 0xF7):
                n, i = _vlq(data, i)
                i += n
                continue
            hi, ch = status & 0xF0, status & 0x0F
            width = 1 if hi in (0xC0, 0xD0) else 2
            a = data[i]
            b = data[i + 1] if width == 2 else 0
            i += width
            if hi == 0x90 and b > 0:
                held.setdefault((ch, a), []).append((tick, b))
            elif hi == 0x80 or (hi == 0x90 and b == 0):
                if held.get((ch, a)):
                    start, vel = held[(ch, a)].pop(0)
                    notes.append((start, tick, a, vel, ch))
        notes.sort()
        tracks.append(dict(name=name, notes=notes))
    return ppq, tracks, sorted(meters)


def _top_line(notes):
    top = {}
    for start, _, pitch, _, _ in notes:
        top[start] = max(top.get(start, -1), pitch)
    return [top[t] for t in sorted(top)]


def recompute_terms(raw, lead_track, sound_lanes=()):
    """Seven funk terms recomputed from the MIDI bytes. Drums = channel 10. One meter only (else not recomputed)."""
    ppq, tracks, meters = read_smf(raw)
    out, notes_by = {}, {}
    if len({(n, d) for _, n, d in meters}) > 1:
        return dict(values={}, skipped="meter changes: timing terms not recomputed independently")
    num, den = (meters[0][1], meters[0][2]) if meters else (4, 4)
    beat = ppq * 4 // den
    bar = beat * num
    pitched = [t for t in tracks if t["notes"] and all(n[4] != 9 for n in t["notes"]) and t["name"] not in sound_lanes]
    every = [n for t in tracks for n in t["notes"]]
    notes = [n for t in pitched for n in t["notes"]]
    if len(notes) >= 4:
        vel = sorted(n[3] for n in notes)
        p5, p95 = vel[len(vel) * 5 // 100], vel[min(len(vel) - 1, len(vel) * 95 // 100)]
        out["expression.velocity_range"] = (p95 - p5) / 127
        off = sum(1 for n in notes if n[0] % max(1, beat // 4))
        out["expression.microtiming"] = min(1.0, 2 * off / len(notes))
    if len(every) >= 4:
        weak = on = 0
        for n in every:
            pos = n[0] % bar
            w = 1.0 if pos == 0 else .75 if pos % beat == 0 else .5 if pos % (beat // 2) == 0 \
                else .25 if pos % (beat // 4) == 0 else .1
            weak += 1 - w
            on += pos % beat == 0
        out["rhythm.syncopation"] = weak / len(every)
        out["rhythm.meter_coherence"] = on / len(every)
    medians = []
    for t in pitched:
        p = sorted(n[2] for n in t["notes"])
        medians.append(p[len(p) // 2])
    if len(medians) >= 2:
        pairs = [(a, b) for i, a in enumerate(medians) for b in medians[i + 1:]]
        out["arrangement.role_separation"] = sum(abs(a - b) for a, b in pairs) / len(pairs) / 24
    lead = [t for t in tracks if t["name"] == lead_track]
    if len(lead) == 1:
        line = _top_line(lead[0]["notes"])
        iv = [b - a for a, b in zip(line, line[1:])]
        if len(iv) >= 4:
            moves = sum(1 for x in iv if x)
            out["melody.stepwise_ratio"] = sum(1 for x in iv if 1 <= abs(x) <= 2) / moves if moves else 0.0
            grams = {}
            for i in range(len(iv) - 3):
                g = tuple(iv[i:i + 4])
                grams[g] = grams.get(g, 0) + 1
            total = sum(grams.values())
            out["melody.motif_recurrence"] = sum(n for n in grams.values() if n > 1) / total if total else 0.0
    return dict(values=out, skipped=None, meter=[num, den], ppq=ppq, pitched_tracks=len(pitched))


def audit(report, raw=None, lead_track=None, tolerance=TOLERANCE):
    """Compare one `suggest --json` report with the independent calculation. Returns a JSON-ready record."""
    units = weight_units(report["weights"])
    record = dict(schema="mg.score.audit/1", weights=report["weights"], tolerance=tolerance,
                  source_sha256=report.get("source_sha256"), midi_sha256=report.get("midi_sha256"),
                  sides={}, differences=[])
    for side in ("chart", "midi"):
        product = report[side]
        values = {k: product["terms"][k]["value"] for k in product["terms"]}
        mine = composite(values, units)
        for row in mine["terms"]:
            theirs = product["terms"][row["metric"]]
            for key, own in (("weight", row["share"]), ("contribution", row["contribution"])):
                if abs(theirs[key] - own) > tolerance:
                    record["differences"].append(dict(side=side, metric=row["metric"], field=key,
                                                      product=theirs[key], independent=own))
        error = abs(mine["score"] - product["score"])
        cov_error = abs(mine["coverage"] - product["coverage"])
        if error > tolerance or cov_error > tolerance:
            record["differences"].append(dict(side=side, field="score", product=product["score"],
                                              independent=mine["score"], coverage=[product["coverage"], mine["coverage"]]))
        record["sides"][side] = dict(mine, product_score=product["score"], absolute_error=error,
                                     above_goal=above_goal(product["score"]))
    chart, midi = record["sides"]["chart"], record["sides"]["midi"]
    shared = {r["metric"] for r in chart["terms"]}
    midi_values = {r["metric"]: r["value"] for r in midi["terms"]}
    chart_values = {r["metric"]: r["value"] for r in chart["terms"]}
    if all(abs(midi_values.get(k, -1) - v) <= tolerance for k, v in chart_values.items()):
        only = {k: (units[k], v) for k, v in midi_values.items() if k not in shared}
        predicted = midi_relation(chart["known_units"], chart["product_score"], only)
        record["relation"] = dict(status="shared terms match", midi_only={k: dict(units=w, value=v) for k, (w, v) in only.items()},
                                  formula="MIDI = (%g*CHART + %s) / %g" % (chart["known_units"],
                                  "+".join("%g*%r" % (w, v) for w, v in only.values()) or "0",
                                  chart["known_units"] + sum(w for w, _ in only.values())),
                                  predicted_midi=predicted, error=abs(predicted - midi["product_score"]),
                                  independent_votes=False,
                                  note="One measurement that moves both scores is one source of evidence, not two.")
    else:
        record["relation"] = dict(status="shared terms differ", independent_votes=None)
    if raw is not None:
        own = recompute_terms(raw, lead_track or report.get("track"), SOUND_LANES.get(report["weights"], ()))
        record["recomputed"] = own
        midi_known = report["midi"].get("known", {})
        for metric, value in own["values"].items():
            reported = midi_values.get(metric, midi_known.get(metric))
            if reported is None or abs(reported - value) > tolerance:
                record["differences"].append(dict(side="midi", metric=metric, field="value",
                                                  product=reported, independent=value))
    record["agrees"] = not record["differences"]
    return record


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("suggest", type=Path)
    parser.add_argument("--midi", type=Path)
    parser.add_argument("--lead-track")
    args = parser.parse_args()
    report = json.loads(args.suggest.read_bytes())
    raw = args.midi.read_bytes() if args.midi else None
    result = audit(report, raw, args.lead_track)
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    import review_evidence  # canonical JSON runs in mg_evidence review-serve (MG-3618, F11)
    print(review_evidence.canonical(result, "spaced"))
    return 0 if result["agrees"] else 3


if __name__ == "__main__":
    sys.exit(main())
