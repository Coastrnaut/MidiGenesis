# Data model: MG-225

- **ExpectancyBreakdown**: `proximity`, `registralDirection`, `intervallicDifference`, `registralReturn` (each 0..1), `total` = 0.4 P + 0.25 RD + 0.2 ID + 0.15 RR (0..1; equals P when there is no p2).
- **Variant** (enum): ImplicationRealization, LeapCompensation, PhraseArch, ControlledSurprise, RepetitionAvoidance.
- Thresholds: `kSurpriseThreshold` = 0.35, `kRealizationThreshold` = 0.6, `kLargeInterval` = 6 semitones.
- `kRealizationMean` = 0.77: measured mean expectancy the implication-realization variant reaches (tested signature; `beam_search_melody` measures about 0.75). That variant also forbids three equal pitches in a row.
- Shared generator rules: candidates within 12 semitones; the stepwise tonic close stays reachable in steps of at most 4 semitones; each variant re-checks its own rule on the finished line (`verify`) and returns `expect.infeasible` instead of a rule-breaking line.
- Errors: `expect.infeasible` (no tonic in register, or a hard rule has no admissible candidate).
