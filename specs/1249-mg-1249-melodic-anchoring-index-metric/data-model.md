# Data Model: Melodic anchoring index metric

## MetricSpec (registry entry, existing type)

id `harmony.melodic_anchoring_index`; category, family `literature`, version 1, kind descriptor, formula, units, direction, target range,
scope, confidence rule, unknown conditions, overlap, fixture, source (publication), card (filled by the registry).

## MetricValue (existing type)

id, raw, units, normalized value 0..1, confidence 0..1, unknown flag, explanation (counts or best segment).

## Inputs

Composition: tracks and notes (start, duration, pitch), chord map (start, duration, root, pitch classes), time map
(ppq, meters). Validation: notes with duration <= 0 ignored; drum tracks follow each metric's rule.

## Planted fixture

C major chord over 2 bars. Structural (on beats, 240 ticks): C4 at 0, E4 at 480, G4 at 960, D4 at 1440 -> 3 of 4 anchored = 0.75. Inflections (off-beat, 120 ticks, non-chord): F4 at 240, A4 at 720, B4 at 1200, D5 at 1680. All-note ratio 3/8 = 0.375 (planted failure differs).
