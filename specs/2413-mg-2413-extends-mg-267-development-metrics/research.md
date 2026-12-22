# Research: MG-2413

- Decision: reuse `computeDevelopmentDescriptors` for every metric value (AC-1, AC-2 melodic, AC-3).
  Rationale: values equal the registry bit for bit; no second implementation can drift. Alternatives: recomputing in the
  view (rejected: a duplicate definition, decision 325 risk).
- Decision: rhythmic novelty computed in the view from `detail::melodyLineOf` onsets, with the MG-267 window rule on
  inter-onset intervals. Rationale: same line, same rule, exact tick equality. Alternative: a registry metric (rejected:
  no new registry rows in this id).
- Decision: shuffled copy = SplitMix64(267) Fisher-Yates over the melody-line pitches, identity rotated by one; the copy
  replaces the pitches of the matching notes (same track, same start, same pitch) in a copy of the song. Rationale:
  deterministic everywhere, the MG-267 control (same onsets, permuted pitch order).
- Decision: "above" = higher transformation diversity, or equal diversity and lower motif edit distance. Rationale:
  diversity is the MG-267 SC-002 separating direction; edit distance breaks ties in its documented direction.
- Decision: no CLI, schema or studio wiring here; one readable `text()` per view for the three surfaces. Rationale: keeps
  goldens and the interface index unchanged; wiring is a follow-up id.
