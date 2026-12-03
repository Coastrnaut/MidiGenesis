# Data model: Evidence C13-R1 (RP-086)

Reuses `specs/rp-001-evidence-round2/data-model.md` (Reason, Link, Review verdict). Additions for this task:

## Link item (merged from a scout)
Fields kept from the scout candidate as given (identity, `access`, `locator`, `finding`, `entailment`, `context`,
`limitations`, `directness`, `counterevidence`, `cache_sha256`, `cache_file`, `source_url`, `url`, `version`,
`verdict_proposed`, `claim_reason`). Set or added: `revision: 3`, `merged_from: "scout-eval"`,
`music_domain: true|false`, `verified: {identity, hash_match, locator_read, date}`.
Validation: `access == "full_text"`; recomputed sha256 equals `cache_sha256`; `work_key` absent from both C13-R1 lists
before merging; never in both `links` and `contrary`.

## Reason C13-R1 (after)
- `links`: 3 counted (Lerch et al. 2025, Yang and Lerch 2020, Theis et al. 2016) + verified Huang et al. 2025, Yin et
  al. 2023, Urbano et al. 2013 (unreviewed).
- `contrary`: Sequence Tutor, Jazz Transformer (unchanged).
- `argument_note`: <= 4 sentences; names only counted or newly merged items.

## Screening row
`work_key,title,year,stage=full_text,decision=include|exclude,reason,claim_reason=C13-R1`.

## Search-log line
`{"date","source","query","filters","returned","examined","notes"}` per registry call; `notes` starts with `RP-086`.

## State
candidate → verified (merged, awaiting re-review) → re-reviewed (lead) | candidate → dropped (logged).
