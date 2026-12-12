# Data Model: Measured swing ratio metric

## MetricSpec (registry entry, existing type)

id `rhythm.measured_swing_ratio`; category, family `literature`, version 1, kind descriptor, formula, units, direction, target range,
scope, confidence rule, unknown conditions, overlap, fixture, source (publication), card (filled by the registry).

## MetricValue (existing type)

id, raw, units, normalized value 0..1, confidence 0..1, unknown flag, explanation (counts or best segment).

## Inputs

Composition: tracks and notes (start, duration, pitch), chord map (start, duration, root, pitch classes), time map
(ppq, meters). Validation: notes with duration <= 0 ignored; drum tracks follow each metric's rule.

## Planted fixture

Lead track: 4 bars of straight eighths (240-tick IOI), swung with gen::swingNotes (MG-1063 eighth-pair swing)(notes, timeMap, 0.66) -> off-beats at 317; compositionToSmf -> writeSmf -> readSmf -> smfToComposition; measured 317/163 = 1.9448, |x - 2| < 0.1. Straight song with metadata analysis.swing = 0.66 -> exactly 1.0. Swung song with analysis.swing = 0.5 -> still ~1.945. Three eighth pairs only -> unknown.
