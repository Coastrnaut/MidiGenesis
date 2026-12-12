# Data Model: Structureness indicator metric

## MetricSpec (registry entry, existing type)

id `form.structureness_short`, `form.structureness_mid`, `form.structureness_long`; category, family `literature`, version 1, kind descriptor, formula, units, direction, target range,
scope, confidence rule, unknown conditions, overlap, fixture, source (publication), card (filled by the registry).

## MetricValue (existing type)

id, raw, units, normalized value 0..1, confidence 0..1, unknown flag, explanation (counts or best segment).

## Inputs

Composition: tracks and notes (start, duration, pitch), chord map (start, duration, root, pitch classes), time map
(ppq, meters). Validation: notes with duration <= 0 ignored; drum tracks follow each metric's rule.

## Planted fixture

16-bar AABA, every bar one whole-bar note (Lead, 1920 ticks) on its own pitch class: A = pcs 0,4,7,11 ; B = pcs 2,5,9,1. SI-short = l 4, s 0, repetitions at 8 and 12 (sim 1), cov 8/16 -> 2/3. Shuffled: the same 16 bars as content sequence A0 A2 B1 A1 A3 B3 A0 A1 B0 A3 A2 B2 A1 A3 A0 A2 (only two aligned 2-bar repeats) -> SI-short = 2/9 (l 2, one repetition, coverage 1/8), lower than 2/3. form.repeated_block_coverage of AABA read and compared (planted failure: different value). Short song (3 bars): all three unknown.
