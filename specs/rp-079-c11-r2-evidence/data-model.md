# Data model: Evidence C11-R2 (RP-079)

Reuses `specs/rp-001-evidence-round2/data-model.md` and the merged-item shape in
`specs/rp-078-c11-r1-evidence/data-model.md`. Differences:

## Supporting link (merged)
As RP-078; `merged_from: "scout-llm"`, `music_domain: false`, `verified.by: "RP-079"`; ReasonIF's `entailment` may be
narrowed to what its locator shows (original kept in `entailment_scout`).

## Contrary item (merged)
- ToolBeHonest under C11-R2: `merged_from: "scout-contra"`.
- CoIn under C11-R3: `merged_from: "scout-llm"`, `target_reason_original: "C11-R2"`, `bearing` written from its finding
  (provider-reported hidden reasoning tokens cannot be verified by the client), `doi_unresolved` if applicable.

## Reason C11-R2 (after)
- `links`: JSONSchemaBench, Tran and Kiela (uncounted), Chen, Gao, + Verma, + ReasonIF (if kept).
- `contrary`: Gao (Fig. 4), + ToolBeHonest.
- `argument_note`: <= 4 sentences; budget clause "documented, not measured"; `argument_note_revision` 4.

## Screening rows
One per candidate, `claim_reason` = placement reason (C11-R2 or C11-R3), reason text starting `RP-079:`; CoIn's row
also tagged `RP-080` (reassignment).

## State
candidate → verified (merged, unreviewed) → re-reviewed (lead) | candidate → dropped (logged).
