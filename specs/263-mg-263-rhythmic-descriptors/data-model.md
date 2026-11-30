# Data model: MG-263

`RhythmSettings { double swing = 0.5; }` — swing ratio: off-beat eighth position as a fraction of the
quarter note; valid 0 < swing < 1; 0.5 = straight. From metadata `analysis.swing` (invalid ignored).

Grid onset: unit = ppq / 4 ticks; deswung tick T' = barStart + q + x' (q = whole quarters in the bar,
x' = deswung remainder); G = floor(T' / unit + 0.5); bar = bar containing G * unit; slot = (G * unit -
barStart) / unit; level = metricLevel(num, den, slot).

Family `rhythm.ext`, category rhythm, version 1, kind descriptor.

| id | raw | units | normalized | unknown when | overlap | confidence |
|---|---|---|---|---|---|---|
| rhythm.onset_entropy | H of (meter, slot) histogram of distinct grid onsets (all tracks) | bits | raw / log2(max slots per bar among onset bars) | no notes | shared-input: rhythm.meter_coherence | min(1, onsets/64) |
| rhythm.ioi_median | median of IOIs between consecutive distinct grid onsets / 4 | quarter notes | min(1, raw/4) | < 2 distinct onsets | shared-input: rhythm.diversity | min(1, IOIs/64) |
| rhythm.duration_entropy | H of durations quantized to sixteenths, min 1, max 64 | bits | raw / 6 | no notes | shared-input: expression.articulation_variety | min(1, notes/64) |
| rhythm.lhl_syncopation | sum over tracks and consecutive distinct onsets (N, M) of max(0, strength(R) - strength(N)), R strongest slot strictly between; / pairs | level units per onset | min(1, raw/4) | no track with 2 distinct onsets | shared-input: rhythm.syncopation | min(1, pairs/64) |
| rhythm.pattern_similarity | mean over pairs of bars with equal slot count (first 256 non-empty bars) of 1 - Hamming / slots | share | raw | < 2 comparable bars | shared-input: rhythm.groove_consistency | min(1, bars/16) |
| rhythm.metric_accent_alignment | Pearson(summed velocity per distinct grid onset, -level) | -1..1 | (r+1)/2 | < 3 onsets or zero variance | shared-input: rhythm.accent_alignment | min(1, onsets/64) |

strength = -level. Median of an even count = mean of the two middle values.
