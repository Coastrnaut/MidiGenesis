# Data model: RP-123 (C06 node)

## Claim node (file `docs/lab/paper/argument-nodes/C06.md`)
| Field | Content | Source |
|---|---|---|
| Claim (final) | one sentence (research D1) | lit/C06.json `revised_claim` |
| Warrant | "claim, because R1..R4; together ..." | reason `revised_text` and `argument_note` |
| Qualifiers | domains of evidence (code, reasoning, text; no music), oracle locations, verifier caveat, aesthetics untested | lit/C06.json `gaps`, notes |
| Strongest counterargument + response | register entry + partial concession | counterarguments.md §C06 |
| Experiments | X4, X6 as substrate/limit; revision arm blocked | experiments.md §1, §3 |
| Edges | depends on C05, C09; qualified by C13 | argument-map.md dependency structure |
| Check | recorded form "review-roundN-C06 — <state>; closed (adversarial-review.md, Round 2 (node checks))"; now review-round6-C06, pass (dated note 2026-12-03, T044: was "pending adversarial check (lead)") | rp-002 FR-007 |

## Edge
`{from: C06, to: C05|C09|C13, relation: depends on|qualified by, justification: one line, status: proposed}`

## State
draft (after RP-058..RP-061) → written (this feature) → checked (lead's adversarial check) → merged into
argument-map.md (lead).
