# Data model: Argument node C04 (RP-121)

Reuses `specs/rp-002-argument-nodes/data-model.md` (Claim node, Edge, Adversarial check).

## Node C04 (file `docs/lab/paper/argument-nodes/C04.md`)
| Field | Content | Source |
|---|---|---|
| Claim (final) | 1-2 sentences | `lit/C04.json` revised_claim |
| Warrant | "C04, because R1 ...; R2 ...; R3 ...; R4 ... Together ..." | final reason texts and notes |
| Qualifiers | text/code/robot analogues; no budget-matched music test; R4 concurrent only | reasons, gaps |
| Strongest counterargument + response | budget-matched parity; concession | `counterarguments.md` § C04 |
| Experiments | none with an LLM; RQ04 blocked; X4 scope limit | `experiments.md` |
| Edges | C05, C07 (depends on); C12, C13 (qualified by) | `argument-map.md` + claim texts |
| Check | recorded form "review-roundN-C04 — <state>; closed (adversarial-review.md, Round 2 (node checks))"; now "review-round6-C04 — pass; closed ..." (dated note 2026-12-03, T040: was "pending (lead, adversarial-review.md round 2)") | umbrella contract |

Validation: <= ~250 words for the six fields; each statement traceable; no music-quality claim.

## Trace record (feature notes)
`{sentence, source_type (matrix|counterargument|experiment), source_id}`.
