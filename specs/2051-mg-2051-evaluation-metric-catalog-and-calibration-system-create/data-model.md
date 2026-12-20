# Data Model: MG-2051

| Id | Units | Raw | Normalized | Unknown when |
|----|-------|-----|------------|--------------|
| texture.onset_alignment_excess | share (-1..1) | mean over ordered pairs of value - reference | (raw + 1) / 2 | song < 2 bars; no pair with >= 8 onsets each |
| texture.pitch_range_overlap | semitones / semitones (0..1) | mean pair overlap (joint span 0 -> 1) | raw | fewer than two pitched parts with notes |
| melody.late_song_surprise | bits | late IC (mean -log2 P over lead events in the last quarter of bars) | min(1, raw / 7) | fewer than 32 lead notes; no event in either quarter |
| form.hierarchy_depth | block sizes (0..5) | sizes with a non-adjacent repeated block | raw / 5 | fewer than 8 bars |

Confidence: onset alignment min(1, pairs / 6); overlap min(1, pairs / 6); surprise min(1, lead notes / 128); depth
min(1, bars / 32).
