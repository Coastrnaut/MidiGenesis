# Research: MG-1985

- Decision: reuse `mg::theory::labelSpan` for chord root and quality, apply cadence rules locally. Rationale: the
  labeller is the frozen, tested chord reading; its `roman` is limited to the frozen vocabulary, which has no V of V,
  so a half cadence approached by the secondary dominant would be `unknown` there. Alternatives: change the frozen
  checker (rejected: frozen evidence), run `checkCadencesRealisedWithKey` per key region (rejected: same vocabulary
  limit and its phrase ends sit at the arrival chord, not at section ends).
- Decision: beat windows. Rationale: the frozen segmentation is beat based too; one beat is the smallest window that
  holds a chord in common styles. Alternative: whole-bar windows (rejected: a bar often holds two chords at a cadence).
- Decision: key in force from `Composition::key`/`keyDeclared` and `keyChanges` (bar based); estimate with
  `analysis::estimateKeyWith` NotesOnly when nothing is declared.
