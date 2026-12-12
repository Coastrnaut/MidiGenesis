# Data Model: Cross-track beat synchronisation and dispersion metrics

## MetricSpec (registry entry, existing type)

id `rhythm.cross_track_beat_sync`, `rhythm.cross_track_beat_dispersion`; category, family `literature`, version 1, kind descriptor, formula, units, direction, target range,
scope, confidence rule, unknown conditions, overlap, fixture, source (publication), card (filled by the registry).

## MetricValue (existing type)

id, raw, units, normalized value 0..1, confidence 0..1, unknown flag, explanation (counts or best segment).

## Inputs

Composition: tracks and notes (start, duration, pitch), chord map (start, duration, root, pitch classes), time map
(ppq, meters). Validation: notes with duration <= 0 ignored; drum tracks follow each metric's rule.

## Planted fixture

Piano and Strings tracks (no kick, no bass), 8 quarter notes each at the same beats -> CBS 1, CBD 0, groove.kick_bass_alignment unknown. Variant half: Strings on every other beat -> CBS 4/8 = 0.5. Variant late: Strings 30 ticks late -> CBS 1, CBD 15/480 = 0.03125. One-track song: both unknown.
