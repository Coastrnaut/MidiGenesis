# Research: key evidence for a phrase

- Decision: the key module gets one added field, `scores` (all 24 keys in their fixed order), which it computes already; it is not written to its JSON. Rationale: one formula in
  one place; no value changes. Alternative: a second correlation in the new unit; rejected, a test forbids a second copy.
- Decision: the third decides the mode. Rationale: the major and the minor key on one tonic differ first in their third; without it the notes do not say. Alternative: a threshold on
  the score distance; rejected, any number would be invented.
- Decision: ties use the frozen 1e-9 rule. Alternative: "nearly tied"; rejected, the distance is shown instead.
- Decision: the text says "accuracy not measured". Rationale: E52 has not run. Alternative: published accuracies of the profiles; rejected, they are for other music and procedures.
- Decision: section chords are named with the existing chord map reading (`voicedPassageFromComposition`) in the section's own key.
- Decision: `as` stays refused. Rationale: MG-876 is deferred by the owner because the source table cannot be read.
- Finding: the ask "estimateKey wraps the shipped mode byte-identically" is asserted already in `core.r6_key_shipped_equivalence`, for 806 songs in 2 modes.
