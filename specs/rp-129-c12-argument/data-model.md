# Data model: RP-129 (C12 node)

## Claim node (file `docs/lab/paper/argument-nodes/C12.md`)
| Field | Content | Source |
|---|---|---|
| Claim (final) | one sentence (research D1) | lit/C12.json `revised_claim` |
| Warrant | "claim, because R1..R4; together ..." | reason `revised_text` and `argument_note` (after RP-082..RP-085) |
| Qualifiers | home-field evidence (RPC, scheduling, anytime), LLM studies partly preprints, no music-tool measurement, no-resend trades availability | lit/C12.json `gaps`, notes |
| Strongest counterargument + response | register entry; concession on trade-off, rebuttal on scope | counterarguments.md §C12 |
| Experiments | none tests C12; X4 substrate only; §4 exploratory costs | experiments.md §2, §3 X4, §4 |
| Edges | qualifies C04, C05, C06; depends on C09, C10, C11 | argument-map.md dependency structure |
| Check | "review-round6-C12 — revise, applied; closed (adversarial-review.md, Round 2 (node checks)) [updated 2026-12-03]" | rp-002 FR-007 |

## Edge
`{from: C12, to: C04|C05|C06|C09|C10|C11, relation: qualifies|depends on, justification: one line, status: proposed}`

## Trace row (`trace.md`)
`sentence # | source type (link|register|experiment) | key or section | counted/merged`

## State
draft (after RP-082..RP-085) → written → checked (lead's adversarial check) → merged into argument-map.md (lead).
