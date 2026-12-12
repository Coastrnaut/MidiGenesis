# Data Model: Onset-count melody chord-tone ratio metric

## MetricSpec (registry entry, existing type)

id `harmony.melody_onset_chord_tone_ratio`; category, family `literature`, version 1, kind descriptor, formula, units, direction, target range,
scope, confidence rule, unknown conditions, overlap, fixture, source (publication), card (filled by the registry).

## MetricValue (existing type)

id, raw, units, normalized value 0..1, confidence 0..1, unknown flag, explanation (counts or best segment).

## Inputs

Composition: tracks and notes (start, duration, pitch), chord map (start, duration, root, pitch classes), time map
(ppq, meters). Validation: notes with duration <= 0 ignored; drum tracks follow each metric's rule.

## Planted fixture

One C major chord (pcs 0,4,7) over one 4/4 bar; Lead track notes C4 (0, 240 ticks), E4 (240, 240), G4 (480, 240), D4 (720, 1200, sounding to the bar end and beyond inside a chord extended to 2 bars). Onset-count value 3/4 = 0.75; duration-weighted chord-tone time 720 / 1920 = 0.375, differs by 0.375 > 0.1. Unknown cases: no chords; chords but no pitched notes; melody notes all starting before the first chord.
