# Data model: Evidence C13-R3 (RP-088)

Reuses `specs/rp-001-evidence-round2/data-model.md` (Reason, Link, Review verdict). Additions for this task:

## Link or contrary item (merged from a scout)
Scout fields kept as given; added `revision: 3`, `merged_from: "scout-eval" | "scout-contra"`, `music_domain`,
`verified: {identity, hash_match, locator_read, date}`. A contrary item keeps its full identity fields and carries a
`bearing` (from the scout `bearing` or `entailment`). Validation: `access == "full_text"`; recomputed sha256 equals
`cache_sha256`; `work_key` absent from C13-R3 `links`, `contrary` and `removed_links` before merging; never in both
lists.

## Reason C13-R3 (after)
- `links`: 3 counted (Gao, Sequence Tutor, Pan) + Wu et al. 2026, PESQetarian, Beirami et al. (unreviewed).
- `contrary`: Sequence Tutor, Skalse et al. (existing) + Huang et al. 2025, NotaGen (unreviewed).
- `argument_note`: <= 4 sentences; keeps the strong-pressure qualifier; concedes NotaGen.

## Screening row
`work_key,title,year,stage=full_text,decision,reason,claim_reason=C13-R3` (5 rows).

## Search-log line
Per registry call; `notes` starts with `RP-088`.

## State
candidate → verified (merged, awaiting re-review) | candidate → dropped (logged).
