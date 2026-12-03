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
