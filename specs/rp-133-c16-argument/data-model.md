# Data model: Argument node C16 (RP-133)

Reuses `specs/rp-002-argument-nodes/data-model.md` (Claim node, Edge). Instance for C16:

## Claim node C16 (`docs/lab/paper/argument-nodes/C16.md`)
- Heading: `### C16 (RP-133) - <short title>`.
- Fields (six bullets, in order): **Claim (final)**, **Warrant**, **Qualifiers**, **Strongest counterargument** with
  **Response** (rebuttal and/or concession), **Experiments**, **Edges**.
- Outside the fields: **Open items** (pending merged items per reason as "counted N + merged pending M"; recommended
  wording changes for the lead) and **Check:** in the recorded form (now `review-round8-C16 — revise, fix applied; closed
  (adversarial-review.md, Round 2 (node checks))`; dated note 2026-12-03, convergence: was `pending (lead adversarial check)`).
- Validation: six field bodies <= 250 words (hard 275); support only from matrix-counted links; no quality or
  listening claim for MidiGenesis output.

## Edge
`{from: C16, to: Cxx, relation: supports | depends on | qualifies, justification: one line, status: confirmed |
revised | dropped | new}`. No pair used as support in both directions.

## Trace row
`{statement, source, counted: yes | register | experiment}`; kept in `research.md`.

## State
draft (after "proceed") → delivered (node file written) → checked (lead adversarial check) → merged into
`argument-map.md` (lead).
