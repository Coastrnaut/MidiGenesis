# Research: MG-508 Selective acceptance

Full note: docs/round3/research/mg-508-selective-acceptance.md (sources S901, S902).

- **Decision**: select by tracks and bar range, preview the assembled result before anything is written. **Rationale**:
  section-wise comping from takes is a familiar studio idiom (S901); a visible result prevents surprises. **Alternatives**:
  note-by-note picking (slow), whole candidate only (MG-388; too coarse).
- **Decision**: refuse unsafe partial patches instead of applying with a warning. **Rationale**: Git's patch mode warns that
  some partial edits cannot apply or produce confusing staged states (S902); musical dependencies (new tracks, chords,
  moves across the boundary) are detectable before writing. **Alternatives**: apply and warn; silently widen the selection.
- **Decision**: no merge parent for a partial acceptance. **Rationale**: a merge parent would make the three-way merge treat
  the whole candidate as merged, hiding the unaccepted rest. **Alternatives**: merge parent plus a "partial" flag (would
  need merge-base changes).
- **Decision**: chord dependency is conservative (any candidate chord change starting in the selected bars). **Rationale**:
  simple, explainable; the person can include chords. **Alternatives**: pitch-class compatibility analysis (unverified
  heuristic, more false negatives).
