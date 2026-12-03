# Data model: Evidence C01-R2 (RP-039)

Reuses `specs/rp-001-evidence-round2/data-model.md` and the contrary-item shape of
`specs/rp-038-c01-r1-evidence/data-model.md`.

## Contrary item (merged): Grammar-Aligned Decoding
All candidate fields kept; set `revision: 3`, `merged_from: "scout-contra"`, add `verified` {identity, hash_match,
locator_read, date}. Validation: `access == "full_text"`, sha256 of `docs/pdf/arxiv-2405.21047.pdf` equals
`a5cb8a14...bf32b4`, `directness == "indirect"`, not already in C01-R2.contrary.

## Reason C01-R2 (after)
- `links`: unchanged (ChatMusician direct; Synchromesh, PICARD indirect).
- `contrary`: ChatMusician, MuPT, Tam et al., + Grammar-Aligned Decoding.
- `argument_note`: <= 4 sentences; any system-design clause labelled as design.

## State
candidate → merged (unreviewed) → re-reviewed | candidate → dropped (logged).
