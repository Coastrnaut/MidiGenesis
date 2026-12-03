# Data model: Evidence C15-R3 (RP-096)

Reuses `specs/rp-001-evidence-round2/data-model.md` (Reason, Link, Review verdict). Additions for this task:

## Link (merged, Richards 2016 and van Balen 2013)
Fields kept from the scout candidate: `work_key, title, authors, year, venue, doi, arxiv, openalex, url, version,
access, locator, finding, entailment, context, limitations, directness, counterevidence, cache_sha256, cache_file,
source_url, verdict_proposed, revision, scout`.
Set or added: `revision: 3`, `merged_from: "scout-theory"`, `music_domain: true`, `directness: "indirect"`,
`verified: {identity, hash_match, locator_read, date}`; van Balen `limitations` states audio-only, correlational.
Validation: `access == "full_text"`; recomputed sha256 equals `cache_sha256`; work not already in C15-R3.

## Reason C15-R3 (after)
- `revised_text`: narrowed to the studied generator family (lead decision); `wording_log` gains the dated RP-096 entry.
- `links`: Dai, Jazz Transformer, MeloForm (counted, direct) + up to 2 merged, uncounted.
- `contrary`: Jazz Transformer Table 2 (unchanged).
- `argument_note`: <= 4 sentences; "one unconstrained generator"; merged items only "(pending re-review)".

## Screening row
`work_key,title,year,stage=full_text,decision=include|exclude,reason,claim_reason=C15-R3`.

## Search-log line
`{"date","source","query","filters","returned","examined","notes"}`; `notes` starts with `RP-096`.

## State
candidate → verified (merged, unreviewed) → re-reviewed (lead) | candidate → dropped (logged).
