# MGL timeline contract, version 1

API (`include/midigenesis/mgl/timeline.h`):

```text
TimelineResult buildTimeline(const Document&);
class MusicalTimeline {
  int ppq() const; Tick pickupTicks() const; int firstBar() const;          // 0 with pickup, else 1
  const std::vector<MeterSegment>& segments() const; std::optional<int> endBar() const;
  Result<Tick> barStart(int bar) const; Result<Tick> ticksPerBar(int bar) const; Result<Tick> ticksPerBeat(int bar) const;
  Result<Tick> positionToTick(const BeatPosition&) const;
  Result<BeatPosition> tickToPosition(Tick) const;
  Result<Tick> durationToTicks(const Duration&) const;
  Rational ticksToWholeNotes(Tick) const;
  int scoreBar(int mglBar) const; int mglBar(int scoreBar) const;
  TimeMap timeMap() const;                                                  // canonical score time map
};
```

Formulas (all exact rationals): `ticksPerBeat = 4·PPQ/den`, `ticksPerBar = num·ticksPerBeat`,
`tick(bar, beat) = barStart(bar) + (beat−1)·ticksPerBeat(bar)`; pickup bar 0 begins
`ticksPerBar(1) − pickupTicks` ticks into a virtual full bar of the first meter.
`durationTicks = value·4·PPQ`.

Diagnostic codes (`Result` errors use the same codes):

| Code | When | Path |
|---|---|---|
| `mgl.time.ppq` | PPQ outside 24..9600 | `/ppq` |
| `mgl.time.ppq_indivisible` | meter denominator does not divide 4·PPQ | `/meters/i/denominator` |
| `mgl.time.meter_bar` | meter at bar < 1, or meter bars not strictly increasing after sorting duplicates | `/meters/i/bar` |
| `mgl.time.pickup_too_long` | pickup ≥ bar 1 length | `/pickup` |
| `mgl.time.pickup_unrepresentable` | pickup not expressible as k/2^n meter | `/pickup` |
| `mgl.time.bar_range` | bar < first bar or > 1,000,000 | `/tempos/i/at/bar` |
| `mgl.time.beat_out_of_bar` | beat < 1 or beat ≥ numerator + 1 | `/tempos/i/at/beat` |
| `mgl.time.before_start` | position inside bar 0 before the pickup starts | `/tempos/i/at` |
| `mgl.time.inexact` | position or duration not on the tick grid (hint: lcm PPQ) | `/themes/i/rhythm/k`, `/pickup`, `/tempos/i/at/beat` |
| `mgl.time.beyond_end` | tempo/meter bar after the plan end (sum of section bars) | `/tempos/i/at/bar`, `/meters/i/bar` |
| `mgl.time.meter_range` | numerator outside 1..64 or denominator not a power of two ≤ 64 (guard so the score time map never throws) | `/meters/i/numerator`, `/meters/i/denominator` |
| `mgl.time.tempo_range` | BPM not finite or outside the MIDI-representable 4..60,000,000 (guard) | `/tempos/i/bpm` |
| `mgl.time.negative_tick` | `tickToPosition` with tick < 0 | — |

`endBar` (plan end) applies to validation of the plan's own statements (`mgl.time.beyond_end`);
the conversion functions are bounded only by bar 1,000,000, so callers may address bars after the
plan end (e.g. a tail or the end tick `barStart(endBar + 1)`).

Unpositioned TEMPO = tick 0; missing start tempo = 120 BPM; missing meter = 4/4 at bar 1; missing PPQ = 480.
