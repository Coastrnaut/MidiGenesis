# Research: MG-258 Pitch statistics

## Gap analysis against the baseline
| Requested | Baseline coverage | Decision |
|---|---|---|
| pitch range | `melody.range_usage` = melody-line range / 24 | add `pitch.range_semitones`: whole texture, raw semitones |
| pitch-class entropy | `melody.pitch_entropy` = count-based, melody line | add `pitch.class_entropy_weighted`: duration-weighted, all pitched tracks |
| pitch-class transition entropy | absent | add `pitch.class_transition_entropy` (conditional entropy, first order) |
| unique pitch count | absent | add `pitch.unique_count` |
| repeated-pitch ratio | absent (`stepwise_ratio` excludes repeats) | add `pitch.repeated_ratio` |
| register histogram distance | absent | add `pitch.register_shift_jsd` (between consecutive sections) + API `registerHistogramDistance(a,b)` |

## Decisions
- **Entropy**: H = -sum p log2 p; unknown only when there are no events (research register metric contract).
- **Transition entropy**: H(next|prev) = H(prev,next) - H(prev); transposition invariant; chosen over joint entropy because joint entropy double counts the marginal already measured by pitch-class entropy.
- **Histogram distance**: Jensen-Shannon divergence with log2 (bounded 0..1, symmetric, defined with empty bins), bins = octave bands (pitch div 12), duration weights, no smoothing (contract: "state binning/smoothing").
- **Normalizations**: range/60 (five octaves), entropies/log2 12, count/48 (four octaves of distinct pitches); JS and ratios already 0..1.
- **Oracle**: Python stdlib reimplementation from dumped note lists; compares raw values within 1e-9 and unknown flags. Alternatives: hard-coded expected values only (kept in QtTest too, but an oracle also covers the long reference song).
- Sources: R04 (MusPy pitch range / pitch-class entropy / used pitches), R05/R06 (jSymbolic pitch statistics) for naming; implementation independent.
