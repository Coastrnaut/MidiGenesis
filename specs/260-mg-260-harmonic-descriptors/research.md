# Research: MG-260 Harmonic descriptors

| Requested | Baseline | Decision |
|---|---|---|
| chord-tone weighted duration | `harmony.chord_tone_ratio` (on-beat onsets, count) | add `harmony.chord_tone_duration` (time-weighted, all positions, overlap-clipped) |
| accented non-chord resolution | absent | add `harmony.accented_nct_resolution` (melody line, step resolution to a chord tone) |
| harmonic rhythm variance | `harmony.harmonic_rhythm_regularity` = 1 - CV(chord durations) | redundant (same statistic family); not added. Novel substitute: `harmony.change_rate` (changes per bar after merging repeats) |
| common-tone retention | absent (`voice_leading_smoothness` reads realized voicings) | add `harmony.common_tone_retention` (chord-map pitch-class sets) |
| chord progression entropy | absent | add `harmony.progression_entropy` over root motions (transposition invariant) |
| cadence coverage | `harmony.cadence_strength` (section ends on tonic root), `longform.final_resolution` | add `harmony.cadence_coverage`: any cadence formula at 4-bar phrase ends incl. half/deceptive/plagal |

Decisions:
- Intentional dissonance: `HarmonicSettings.tensions` (intervals 0..11 above the root) are chord tones for the two note-based descriptors; read from metadata `analysis.tensions` by default. Rationale: research register says dissonance may be intentional; settings make the metric honour a planned style instead of rewarding consonance.
- Root-motion entropy chosen over chord-identity bigram entropy: bounded alphabet (12), transposition invariant, meaningful for short maps.
- Cadence degrees: V=7, IV=5, I=0, vi=9 (major), VI=8 (minor); half = phrase ends on V.
- Sources: standard tonal-harmony cadence taxonomy (already used by theory::classifyCadence); MusPy/jSymbolic chord features (R04-R06) for vocabulary only.
