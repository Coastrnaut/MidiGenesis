# Data model: Evidence C13-R2 (RP-087)

Reuses `specs/rp-001-evidence-round2/data-model.md` (Reason, Link, Review verdict). Additions for this task:

## Link item (merged from a scout)
Scout fields kept as given; added `revision: 3`, `merged_from: "scout-eval"`, `music_domain`,
`verified: {identity, hash_match, locator_read, date}`. Validation: `access == "full_text"`; recomputed sha256 equals
`cache_sha256`; `work_key` absent from C13-R2 `links`, `contrary` and `removed_links` before merging.

## Existing link fix
McKay and Fujinaga (`ismir:2004-000240`): `directness` "direct" → "indirect"; `lead_fix` appended (review label).

## Reason C13-R2 (after)
- `links`: 3 counted (Yang and Lerch, MusPy, McKay and Fujinaga) + verified Kumar and Sarmento (unreviewed).
- `contrary`: empty. `removed_links`: Pop Music Transformer (unchanged).
- `argument_note`: <= 4 sentences; keeps joint-feature narrowing and encoding concession.

## Screening row
`work_key,title,year,stage=full_text,decision,reason,claim_reason=C13-R2` (2 rows: Kumar include; Pop Music Transformer
exclude, "reviewer removal (revision 2) stands; model-mediated").

## Search-log line
Per registry call; `notes` starts with `RP-087`.

## State
candidate → verified (merged, awaiting re-review) | candidate → excluded (logged).
