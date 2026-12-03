# Research decisions: RP-134 (C17 node)

## D1 Final wording
- **Decision**: "Explicit section-level plans give checkable full-song structure targets (section count and order,
  recurrence, boundary cadences, per-section tonal tension) that local generation does not reliably produce; whether
  they improve brief adherence for LLM-authored plans is untested." Adjusted to the reason texts in `lit/C17.json`
  after RP-105.
- **Alternatives**: keep "improve measurable full-song brief adherence" (rejected: no study measures it; circularity).

## D2 Warrant
- **Decision**: "C17, because local generators lose long-range repetition and drift (R1), so distant sections need
  coordination; repeated sections dominate popular songs and are salient (R2), so recurrence is a target worth
  planning; seams can be generated from both sides and checked against boundary conventions (R3); and tension can be
  a per-section target at fixed length (R4)." R1 gives the need, R2 the target, R3 and R4 the checkable fields.

## D3 Qualifiers
- R1: 0 counted direct links (StructureNet pending re-review); R2 correlational/perceptual; R3 null listener result,
  ambiguous boundaries, style-relative cadences; R4 tonal tension only, approximately separable at short lengths, two
  of three counted links from one group; plan-shaped metrics risk circularity (C13); no LLM-authored section-plan
  study.

## D4 Strongest counterargument
- **Decision**: emergence by architecture or scale (Museformer full-song, Music Transformer, NotaGen pending
  re-review). Response: concession that architecture narrows the gap; rebuttal in scope: for general-purpose LLMs
  without music training, plans give externally checkable targets; brief adherence remains untested.

## D5 Experiments
- No X experiment generates or scores section plans, full-song form, cross-section recurrence, seams or tension
  curves. Neighbouring: X2 (tempo/key/metre tied at ceiling; duration never scored in the structured arm, e.g. 77.8 s
  for a 180 s request), X3 (`energy` weak, thresholded, no velocity control in 8-bar previews; limits an energy
  section field), X6 (`melody.motif_recurrence` falls under shuffle 24/24: a recurrence metric is measurable, a
  construct check only), X1 (72/72, 60/60 repeatable realisation of a fixed plan). X4, X5, X7 do not bear.

## D6 Edges (proposed, for the lead's thesis step)
- depends on C01 (plan layer; C01 node: supports C15-C18);
- sibling of C02 (hierarchical plans; shares Dai et al. 2022, Museformer, Yin et al. — not independent);
- depends on C03 (engines realise sections; MorpheuS shared);
- qualified by C13 (structure metrics are diagnostics; circularity);
- supports C18 (album plans compose section plans);
- related to C16 (energy/expression parameters; X3 result).

## D7 Word budget
- About 250 words (hard limit 275) across the six fields (labels included, heading excluded); "Open items" (merged links not relied on, C01/C17 Dai 2021
  key, stale ledger baselines) and "Check: pending" sit outside the count, as in the C01 node.
