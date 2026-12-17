# Research: Chord-aware generator output for splices

- **Decision**: reuse `gen::isStrongBeat` for strong beats. **Rationale**: the MG-621 chord snap already defines strong
  beats this way; one definition in the product. **Alternatives**: every beat (would force more chord tones than the
  snap and the harmony checks expect).
- **Decision**: run the strategy in the target context, then fit. **Rationale**: no transposition offset at all (the
  minor-key error came from transposing); strategies that read chords already follow them; the fit guarantees the rule
  for the rest. **Alternatives**: transpose fixture output by the right offset (still ignores chords).
- **Decision**: nearest pitch, ties down, at most 6 semitones, skip same-start duplicates. **Rationale**: the smallest
  change keeps contour and register; ties down match the existing `snapToScale` rule. **Alternatives**: the MG-621
  n-gram scoring (keeps recurrence but is harder to report and to reason about).
- **Decision**: estimate a triad per bar from the other pitched lanes when no CHORDS are declared. **Rationale**: version-1
  funk charts have no chord lines; the accept.py harmony check also uses what the other lanes sound. **Alternatives**:
  reading chart comments (not data).
- **Decision**: key from the declared KEY, else `analysis::estimateKey` (CLI only). **Rationale**: keeps the generators
  library free of analysis.
- **Decision**: Music's lowpc/harmcheck are private; the test states an equivalent rule (lowest pitched note at each
  strong-beat onset of the spliced lane is a tone of the bar chord). **Rationale**: development fixtures only.
