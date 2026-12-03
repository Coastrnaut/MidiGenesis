# Research: Cross-track album metrics (MG-630)

## R1 Motif matching method
- Decision: exact chromatic interval-sequence matching of four forms (prime, inversion = negated intervals,
  retrograde = reversed negated intervals, retrograde inversion = reversed intervals) at any transposition, on the
  top note per onset of each non-drum track.
- Rationale: P0 (`docs/lab/ep-pilot/build.py` `find_motif`, REPORT.md section 6 item 3) found the album motifs in
  every track with this search; MGL TRANSPOSE and INVERT are chromatic (`src/mgl/motif.cpp`: p+n and 2a-p), so plan
  transforms are matched exactly.
- Alternatives: diatonic degree matching via MG-615 `MotifDef.degrees` (rejected for v1: depends on each track's
  key/scale and misses chromatic inversions); edit-distance / ornament-tolerant matching (rejected: false positives on
  scalar lines and no reference oracle); matching only MG-615 tags (rejected: tags name the played THEME/PHRASE such as
  HOOK, not the bible motif inside it, and miss engine-made restatements).

## R2 Rhythm tolerance
- Decision: rhythm never accepts or rejects a hit. Each hit is labelled exact (same inter-onset ticks as the motif at
  the score PPQ), scaled (all inter-onset times share one factor, e.g. AUGMENT 2) or free.
- Rationale: P0 was rhythm-invariant and still found motifs; the label tells the person how literal a restatement is.

## R3 Minimum motif length
- Decision: motifs with fewer than 3 pitched notes are reported `too_short` and not searched.
- Rationale: 1-2 intervals match almost any line. The fixture motifs have 9 notes (8 intervals).

## R4 Reuse of MG-615
- Decision: each hit records the played-theme id (`Note::motifId`) of its first note, so a person sees that BEACON
  was found inside the HOOK phrase. Identity of the bible motif comes from the album bible name.

## R5 Curves
- Decision: curves energy (combined), plan_energy, tempo, density (notes per second) from MG-629 readings in album
  order; descriptors: differences, direction string (u/d/= with 1e-9), first peak, first trough, range, direction
  changes (sign changes between consecutive non-flat steps). Absent values stay absent; steps touching them are absent
  and shown as '?'.
- Rationale: matches the P0 album checks (energy/density alternation) and S1112 (arcs from track features).

## R6 Catalogue placement
- Decision: a separate album list `albumMetricSpecs()` (schema `mg.album.metrics/1`).
- Rationale: the per-song registry computes per composition and pins counts in other tests.

## Hand-computed oracle (fixture EP, album.json order)
| track | plan bars | bar-weighted ENERGY | tempo |
|---|---|---|---|
| first-light (04) | 60 | 31.0/60 = 0.516667 | 84 |
| squall-line (03) | 96 | 74.8/96 = 0.779167 | 124 |
| ignition (01) | 96 | 78.8/96 = 0.820833 | 116 |
| long-watch (02) | 68 | 31.6/68 = 0.464706 | 92 |

Tempo curve: differences +40, -8, -24; direction "udd"; peak position 2 (1-based), trough 1; range 40; 1 direction change.
Plan-energy curve: differences +0.2625, +0.041667, -0.356127; "uud"; peak 3, trough 4; range 0.356127; 1 change.

Recompute: bar-weighted ENERGY = sum over sections of (section ENERGY, 0.5 when absent) x bars / total bars, from the
four plans in `tests/fixtures/album/`; tempo = the plan's first tempo. Tolerance: every value, difference and range
above matches to 1e-6 (absolute); directions, peak, trough and change count match exactly. The energy and density
curves of the fixture EP are checked against the MG-629 readings of the same compiled plans (1e-12), not against
hand values; their hand-computed oracle is the synthetic album below.

## Hand-computed oracle (synthetic 3-track album)
Album order: track A (notes/s 2.0, plan ENERGY 0.6, mean velocity 80, tempo 120), track B (4.0, 0.8, 100, 90),
track C without a song version (planned energy 0.82, tempo 116).

| curve | values | differences | directions | peak / trough (1-based) | range |
|---|---|---|---|---|---|
| energy | (0.6 + 2/32 + 80/127)/3 = 0.430807; (0.8 + 4/32 + 100/127)/3 = 0.570801; 0.82 | +, + | "uu" | 3 / 1 | 0.82 - 0.430807 |
| plan_energy | 0.6, 0.8, absent | +0.2, absent | "u?" | - | - |
| tempo | 120, 90, 116 | -30, +26 | "du" (1 change) | 1 / 2 | 30 |
| density | 2.0, 4.0, absent | +2.0, absent | "u?" | 2 / 1 | 2.0 |

Tolerance: energy values and range 1e-9, all other values 1e-6; directions, peaks, troughs exact.

## Motif oracle (fixture EP, per motif and track)
Track numbers are the fixture file numbers (01 ignition, 02 long-watch, 03 squall-line, 04 first-light); the album
order is first-light, squall-line, ignition, long-watch. Both bible motifs have 9 notes (status `searched`). "> 0"
means at least one hit of that form or rhythm label; exact counts are not part of the oracle because engine-made
restatements add hits.

| motif | track | expected hits | forms (> 0) | rhythm labels (> 0) | example / MG-615 tags |
|---|---|---|---|---|---|
| BEACON | 01 ignition | > 0 | prime, inversion | exact | tags HOOK, BRIDGE_LINE |
| BEACON | 02 long-watch | 0 (searched) | - | - | - |
| BEACON | 03 squall-line | > 0 | inversion | - | tag HOOK3 |
| BEACON | 04 first-light | > 0 | prime | scaled | a prime hit transposed +5 with scaled rhythm (BEACON up 5, augmented x2); tag ANTHEM |
| TIDE | 01 ignition | > 0 | prime | - | - |
| TIDE | 02 long-watch | > 0 | prime | exact, scaled | a hit transposed -3; tags HOOK2, EBB_LINE |
| TIDE | 03 squall-line | > 0 | prime | - | stated up 2 in the plan |
| TIDE | 04 first-light | > 0 | prime | - | stated up 5 in the plan |

Expected summary: BEACON recurring in 3 tracks (spread 0.75), TIDE in 4 (spread 1.0), 2 recurring motifs, motif
track coverage 1.0. With track 04 (first in album order) treated as having no song version, BEACON still recurs (01 and
03, 2 tracks), 04 is reported not searched and its energy curve value is its planned energy 0.52 (density absent).
