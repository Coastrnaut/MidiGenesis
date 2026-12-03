# Data model: Argument node C13 (RP-130)

Reuses `specs/rp-002-argument-nodes/data-model.md` (Node, Edge). Additions for this task:

## Node C13 (`docs/lab/paper/argument-nodes/C13.md`)
Six fields in order: `Claim (final)`, `Warrant`, `Qualifiers`, `Strongest counterargument` + `Response`,
`Experiments`, `Edges`; plus `Check: pending (lead)`. Validation: about 250 words or fewer; every sentence has a trace
row; no unreviewed link cited as support.

## Trace row (`specs/rp-130-c13-argument/trace.md`)
`field | statement (short) | source type (counted link | register entry | experiment) | source id (work_key, X#, register line) | locator`.

## Edge
`other claim | relation (qualifies | supports | jointly with) | reason (one clause) | checked against (file, field) | kept or dropped (reason)`.

## State
drafted (Phase B) → delivered to lead → adversarial check (lead) → merged into `argument-map.md` (lead).
