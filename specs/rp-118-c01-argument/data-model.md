# Data model: Argument node C01 (RP-118)

Reuses `specs/rp-002-argument-nodes/data-model.md` (Claim node, Edge, Pillar, Adversarial check).

## Claim node C01 (file `docs/lab/paper/argument-nodes/C01.md`)
- heading `### C01 (RP-118) - Plan, then compile`
- `Claim (final)`: two clauses (primary adherence/checkability; secondary repeatability/locality)
- `Warrant`: "claim, because R1..R4"; states which reasons carry which clause
- `Qualifiers`: general-purpose LLMs; symbolic output; one 21-prompt preprint comparison; no compiler study; X1 one
  machine/build/seed
- `Strongest counterargument` + `Response` (rebuttal in scope, concessions)
- `Experiments`: X1 for; X2 limit; X3-X7 not bearing
- `Edges`: list of Edge
- `Open items` (outside the six fields, not counted): recommended split; pending re-review links
- `Check`: "pending (lead adversarial check)" (outside the six fields)

## Edge
`{to: C##, relation: supports|depends on|qualifies, justification: one line, provisional_status: confirmed|revised|dropped|new}`

## Trace row (quickstart only, not in the node)
`{statement, source_type: matrix|counterargument|experiment, source_ref}`

## Validation
6 fields; field bodies <= 250 words (hard 275); every statement has a trace row; no matrix-uncounted link used as
support; no music-quality wording.
