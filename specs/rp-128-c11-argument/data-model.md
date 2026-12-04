# Data model: Argument node C11 (RP-128)

Reuses `specs/rp-002-argument-nodes/data-model.md` (Claim node, Edge, Pillar, Adversarial check).

## Claim node C11 (file `docs/lab/paper/argument-nodes/C11.md`)
- heading `### C11 (RP-128) - Provider-neutral comparison layer`
- `Claim (final)`: design-rationale wording (research D1)
- `Warrant`: "claim, because R1..R4"; each reason removes one named confound
- `Qualifiers`: no evaluation of the layer itself; fixed format is a treatment; budget differences documented only;
  tokenizer-dependent usage; pinned versions; client-side control only
- `Strongest counterargument` + `Response` (scoped rebuttal, concessions)
- `Experiments`: none confirmatory; X1 precondition; RQ11 blocked; P1a exploratory
- `Edges`: list of Edge
- `Open items` (outside the six fields, not counted): pending re-review links (HAL, Zhu, Verma, ReasonIF, Cai,
  ToolBeHonest, CoIn); latency gap in C11-R3
- `Check`: recorded form "review-round7-C11 — revise, fixes applied; closed (adversarial-review.md, Round 2 (node
  checks))" (outside the six fields; dated note 2026-12-03, convergence: was "pending (lead adversarial check)")

## Edge
`{to: C##, relation: supports|depends on|qualifies, justification: one line, provisional_status: confirmed|revised|dropped|new}`

## Trace row (quickstart only, not in the node)
`{statement, source_type: matrix|counterargument|experiment, source_ref}`

## Validation
6 fields; field bodies <= 250 words (hard 275); every statement has a trace row; no matrix-uncounted link used as
support; no "better model" or "layer evaluated" wording.
