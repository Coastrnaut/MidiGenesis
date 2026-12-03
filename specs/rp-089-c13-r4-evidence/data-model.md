# Data model: Evidence C13-R4 (RP-089)

Reuses `specs/rp-001-evidence-round2/data-model.md` (Reason, Link, Review verdict). Additions for this task:

## Link item (merged from a scout or the missingness search)
Scout fields kept as given; added `revision: 3`, `merged_from: "scout-eval"` (or `"search-RP-089"` for a search hit),
`music_domain`, `verified: {identity, hash_match, locator_read, date}`. A search hit carries all umbrella link fields
plus `source_url` and `cache_sha256`. Validation: `access == "full_text"`; recomputed sha256 equals `cache_sha256`;
`work_key` absent from C13-R4 lists before merging.

## Reason C13-R4 (after)
- `links`: 3 counted (Agarwal, Sterne, Urbano 2011) + Urbano 2013, Yin et al., Madaan et al. (unreviewed) + any
  verified missingness hit.
- `contrary`: empty unless verification meets a contrary work.
- `missingness_gap`: one-line string if the search finds no verifiable music-domain work.
- `argument_note`: <= 4 sentences.

## Screening row
`work_key,title,year,stage,decision,reason,claim_reason=C13-R4` (3 scout rows + rows for screened search hits).

## Search-log line
Per registry call; `notes` starts with `RP-089` (and `missingness` for the bounded search).

## State
candidate → verified (merged, awaiting re-review) | candidate → dropped (logged); search → hit merged | gap recorded.
