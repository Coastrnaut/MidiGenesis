# Research: MG-2628

## How a pickup reaches the score
- Decision: detect it from the meter map. `MusicalTimeline::timeMap()` writes `setMeter(0, pickupNumerator, pickupDenominator)`
  then the real meter at score bar 1 (src/mgl/timeline.cpp). Projects and MIDI files carry exactly that map.
- Rationale: no new field in the score or the project format; works for .mgproj and .mid input alike.
- Alternatives: a pickup field in Composition (format change, rejected); a CLI option (forbidden by FR-008).

## Proving the reading is exact
- Decision: rebuild the timeline from a probe document (PICKUP + remaining meters) and compare meter lists exactly.
- Rationale: TimelineBuilder picks the pickup denominator from the first meter's denominator upward; a score written
  with another denominator (for example 2/16 for 1/8) would not rebuild the same map, so it stays on the old path.
- Alternatives: rule-of-thumb comparison of tick lengths only (rejected: could change the meter map on recompile).

## Ambiguity with a genuine short first bar
- Decision: a section at score bar 0 or a chord in bar 0 keeps the old path; otherwise the PICKUP reading is used.
- Rationale: both plans compile to the same notes, meters and tempos, so nothing is lost (spec Assumptions).

## Overflow lanes through MIDI (AC-1)
- Decision: extend the existing MG-665 check: compile the lane plan, write SMF with the existing writer, read it back
  with smfToComposition, fold tracks named `<name>_overlap*` onto `<name>`, compare sorted note tuples per track.
- Rationale: reuses the MG-665 fixture and comparison; planted lost/added note proves it is not vacuous.

## Planted fault for AC-2
- Decision: `DecompileOptions::readPickup` (default true). The core check runs the pickup fixture with false and
  requires the old shape (GAP_ filler, no PICKUP); the CLI test checks the CLI output shape, which fails if detection
  is reverted.
