# Research: MG-268 Expressive descriptors

| Requested | Closest existing metric | Decision |
|---|---|---|
| velocity contour correlation | `expression.velocity_arc` (velocity vs a fixed 4-bar sine) | `expressive.velocity_contour_correlation`: Pearson(pitch, velocity) on the melody line |
| dynamic range | `expression.velocity_range` (note-level p95 - p5) | `expressive.dynamic_range`: range of per-bar mean velocity (macro dynamics) |
| articulation ratio | `expression.articulation_variety` (CV of gate ratios) | `expressive.articulation_ratio`: mean capped gate ratio (staccato vs legato level) |
| tempo deviation | `expression.microtiming` (off-grid onsets) | `expressive.tempo_deviation`: tick-weighted relative deviation of the tempo map |
| phrase-end timing | none | `expressive.phrase_end_lengthening`: phrase-final duration / mean other durations |
| accent consistency | `rhythm.accent_alignment`, `rhythm.metric_accent_alignment` (accents vs meter) | `expressive.accent_consistency`: eta squared of velocity by grid position (consistent pattern, whatever the meter) |

## Sources (register IDs)

- **S026 Friberg, Bresin & Sundberg 2006 (KTH rule system)** - phrasing, articulation (legato/staccato),
  final lengthening and accent rules as combinable performance rules. Used as the vocabulary of what to
  measure; Director Musices software not consulted; descriptors measure, never render.
- **S027 Todd 1992** - phrase-level crescendo/decrescendo arches; motivates bar-level dynamic range as
  distinct from note-level spread. Limitation: coupling is style specific.
- Limitations: MIDI velocity is an instrument-dependent control value, not perceived loudness; tempo maps
  in generated or imported MIDI may be absent (default tempo) - indistinguishable from a declared steady
  tempo, documented; phrase segmentation by rests misses legato phrase boundaries.

## Missing-data decision

Identical velocities everywhere carry no dynamic information (step sequencers write a constant). Reporting 0
range, 0 consistency or an undefined correlation would be misleading, so the three velocity-based
descriptors report unknown with the reason. Articulation, tempo and phrase-end timing do not read velocity.

## Worked values

Contour: pitches 60 64 67 72 67 64 60 with velocity = pitch -> r = 1; velocity = 132 - pitch -> r = -1.
Dynamic range: bars at 60, 80, 100 -> 40; alternating 40/120 per note -> 0 (baseline range 80/127).
Articulation: duration 240 at IOI 480 -> 0.5; duration 480 -> 1; 600 -> capped 1. Tempo 120 over the first
7680 ticks and 96 over the next 7680: mean 108, deviation 12/108 = 1/9 (96 BPM = exactly 625000 us per quarter). Phrases of 4 notes with durations
240 240 240 480 -> 2.0. Accents 60 120 60 120 in every bar -> 1; swapped every other bar -> 0.
