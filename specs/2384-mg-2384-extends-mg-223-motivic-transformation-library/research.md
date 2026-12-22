# Research: MG-2384

## R1 Which builders "the eight forms", "contour builders" and "call/response" mean
- Decision: the 6 contour strategies (`contour_arch`, `contour_ascending`, `contour_descending`, `contour_flat`,
  `contour_inverted_arch`, `contour_wave`), the 3 phrase-pair strategies (`call_response`, `antecedent_consequent`,
  `question_answer`) and the 8 phrase forms of MG-224 (`phrase_sentence`, `phrase_contrasting_period`,
  `phrase_compound_period`, `phrase_rounded`, `phrase_sequence_to_cadence`, `phrase_antecedent_expansion`,
  `phrase_elision`, `phrase_truncation`).
- Rationale: R-IDEA-40402 lists exactly these groups (catalogue page lines 9-42, 259-298).
- Alternatives: the eight motif variants of the graph engine (base, +1, -1, inversion, ...): rejected, they are an
  internal list of MG-240 and not "forms listed by alias" in the source.

## R2 Retrograde formula
- Decision: onset' = span - onset - duration, notes re-sorted by onset; the figure stays valid (no overlap) because
  reversal keeps gaps.
- Alternatives: reverse pitch order only (as the old `Motif retrograde`): rejected, R-IDEA-30511 asks for the named
  operation found exactly in the output; time reversal is the textbook meaning, and pitch-only reversal is MG-223's
  pitch rotation family.

## R3 Masking representation
- Decision: one bool per note (true keeps); dropped notes are removed, span kept.
- Alternatives: a tick-grid mask: rejected, notes are the unit of the figure model and the lock guard.

## R4 Alias normalisation
- Decision: lower-case, then drop spaces, hyphens and underscores before comparing; the table is checked at test time
  for duplicate normalised words.
- Alternatives: exact match: rejected, the spec asks for plain words.

## R5 Reason codes
- Decision: reuse MG-223's `motif.invalid`, `motif.bad_param`, `motif.locked`; add `motif.unknown_builder`.
