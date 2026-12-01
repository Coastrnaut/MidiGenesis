# Research: MG-440 Motif lane

## R1 Repetition as transformation equivalence (S573)

- **Decision**: An occurrence is related to its motif by one exact transformation. Transposition is measured in scale
  steps (diatonic). Inversion, retrograde and their combination are also recognised, and rhythm may be scaled by an
  integer factor. If no transformation matches, the relation is unknown.
- **Rationale**: Meredith, Lemström and Wiggins (S573) model repeated patterns in multidimensional point sets, such as
  onset × pitch, as translation-equivalent sets. Their work is the basis of the SIA family of pattern-discovery
  algorithms. Only the bibliographic record was verified, so we cite it for the framing of "same pattern under an exact
  transformation" and make no claim about their algorithms or results. We do not discover patterns. We compare tagged
  occurrences with the stored definition, which is exact and needs no search.
- **Alternatives**:
  - Similarity scores (fuzzy matching). Rejected: an approximate match would present a guess as a relation, and the
    acceptance gate requires labelled unknowns.
  - Discovering untagged repetitions. Not part of this feature.

## R2 Scale steps rather than semitones

- **Decision**: Compare in scale steps of the key in force at the occurrence. The stored motifs (MG-033) are degree
  sequences that are realised in the key, so this is the only exact comparison.
- **Alternatives**: Semitone intervals. Rejected: diatonic transpositions would then show as "unknown".

## R3 Ambiguity

- **Decision**: Use a fixed preference order, and list the other relations that also match.
