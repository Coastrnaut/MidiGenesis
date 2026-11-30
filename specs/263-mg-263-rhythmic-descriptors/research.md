# Research: MG-263 Rhythmic descriptors

| Requested | Closest baseline | Decision |
|---|---|---|
| onset entropy | `rhythm.meter_coherence` (on-beat share), `rhythm.diversity` (IOI entropy) | add `rhythm.onset_entropy`: entropy of bar positions (sixteenth slots) of distinct onsets |
| inter-onset histogram | `rhythm.diversity` = entropy of per-track IOI bins (spread) | histogram exposed as API; registered scalar `rhythm.ioi_median` (location, quarter notes); entropy would duplicate diversity |
| duration entropy | `expression.articulation_variety` (gate-ratio CV, pitched) | add `rhythm.duration_entropy` over sixteenth-quantized durations, all notes |
| syncopation estimate | `rhythm.syncopation` = mean(1 - fixed weight) per note | add `rhythm.lhl_syncopation`: relational (note followed by silence/hold over a stronger position), meter aware |
| onset-pattern similarity | `rhythm.groove_consistency` = Jaccard of consecutive bars | add `rhythm.pattern_similarity`: 1 - Hamming/slots over all bar pairs of equal length |
| metric accent alignment | `rhythm.accent_alignment` = on-beat vs off-beat mean velocity | add `rhythm.metric_accent_alignment`: Pearson of summed onset velocity vs hierarchical strength |

Decisions:

- **Syncopation** — Decision: per-track LHL-style relational measure (S019 as summarised by S023; S022 compares several syncopation measures). Long silences crossing a bar line count as syncopation of the last onset (rest-on-downbeat semantics). Rationale: captures anticipation patterns the per-note baseline cannot. Alternatives: weighted note-to-beat distance (S022) — simpler but less hierarchy-aware.
- **Hierarchy** — 4 -> [2,2], 2 -> [2], 3 -> [3], 6/9/12 over 8 -> [n/3, 3], other numerators -> [n]; then beat to sixteenths by halves (16/den sixteenths per beat). Rationale: standard metrical trees for simple, compound and additive meters with equal pulses.
- **Swing** — piecewise-linear deswing within each quarter note (declared ratio). Rationale: deterministic, invertible, documented; swing detection deferred (no reliable cue in symbolic data without assumptions).
- **Grid** — sixteenth notes, rounding floor(x + 0.5). Finer microtiming belongs to `expression.microtiming`.
- **Accent** — summed velocity per onset (stacked instruments accent), strength = -level.
- **Targets** — syncopation advisory band is mid-range (Witek et al. 2014, S020, inverted U); never "higher is better".
