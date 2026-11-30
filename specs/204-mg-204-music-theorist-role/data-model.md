# Data model: MG-204 Music theorist role

## ChordAnalysis

index (score chord index), bar (1-based score bar of the chord start), chord (score symbol), roman, function (tonic | predominant | dominant | chromatic), section (label), key ("G major"), diatonic.

## TheoryFinding

| Field | Rule |
|---|---|
| code | theory.secondary_dominant, theory.unresolved_secondary, theory.borrowed_chord, theory.non_diatonic, theory.retrogression, theory.static_harmony, theory.cadence, theory.cadence_goal_missed, theory.tonal_target, theory.tonal_target_met |
| severity | info, warning or error |
| bar, chordIndex, chord, roman, function, section, key | linked to the score chord |
| explanation | sentence naming the bar ("Bar N") and the chord symbol |
| exception, exceptionReason | set for explained exceptions |
| suggestion | chord symbol or empty |
| locked | the chord is locked: no suggestion, the explanation says so |

Ordering: bar, then chord index, then code.

## TheoryReview

chords, findings, warnings/errors/exceptions counts, summary, commentary (provider, optional), provenance, truncated.

## TheoryOptions

staticBars (default 8), expectTonicEnding (default true), maxFindings (default 500).
