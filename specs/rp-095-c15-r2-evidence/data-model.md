# Data model: Evidence C15-R2 (RP-095)

Reuses `specs/rp-001-evidence-round2/data-model.md` (Reason, Link, Review verdict). Additions for this task:

## Link (merged, Richards 2016)
Fields kept from the scout candidate: `work_key, title, authors, year, venue, doi, arxiv, openalex, url, version,
access, locator, finding, entailment, context, limitations, directness, counterevidence, cache_sha256, cache_file,
source_url, verdict_proposed, revision, scout`.
Set or added: `revision: 3`, `merged_from: "scout-theory"`, `music_domain: true`, `directness: "indirect"`,
`entailment` limited to measurability, `limitations` stating no conditioning/development test,
`verified: {identity, hash_match, locator_read, date}`.
Validation: `access == "full_text"`; recomputed sha256 equals `cache_sha256`; work not already in C15-R2.

## Reason C15-R2 (after)
- `links`: Theme Transformer, MeloForm, SIARCT-CFP (counted, direct) + Richards (merged, uncounted).
- `contrary`: SIARCT-CFP Sec 4, Theme Transformer Sec VIII-C (unchanged).
- `argument_note`: <= 4 sentences; entailment from counted links; Richards only "(pending re-review)".

## Screening row
`work_key,title,year,stage=full_text,decision=include|exclude,reason,claim_reason=C15-R2`.

## Search-log line
`{"date","source","query","filters","returned","examined","notes"}`; `notes` starts with `RP-095`.

## State
candidate → verified (merged, unreviewed) → re-reviewed (lead) | candidate → dropped (logged).
