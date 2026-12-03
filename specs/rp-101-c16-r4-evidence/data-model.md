# Data model: Evidence C16-R4 (RP-101)

Reuses `specs/rp-001-evidence-round2/data-model.md` (Reason, Link, Review verdict). Additions for this task:

## Link (merged: Nelias 2022, Srinivasamurthy 2017, Polak 2016/2017)
Fields kept from the scout candidate: `work_key, title, authors, year, venue, doi, arxiv, openalex, url, version,
access, locator, finding, entailment, context, limitations, directness, counterevidence, cache_sha256, cache_file,
source_url, verdict_proposed, revision, scout`.
Set or added: `revision: 3`, `merged_from: "scout-theory"`, `music_domain: true`,
`verified: {identity, hash_match, locator_read, date}`; `note` keeps the scout label when directness changes; Nelias
entailment states the within-style limit.
Validation: `access == "full_text"`; recomputed sha256 equals `cache_sha256`; work not already in C16-R4 (Nelias under
C16-R3 does not block).

## Reason C16-R4 (after)
- `links`: 3 counted (unchanged) + up to 3 merged (pending re-review).
- `contrary`: unchanged (Witek et al. 2014; Gouyon and Dixon Sec 5).
- `argument_note`: <= 4 sentences; closure "counted 3 + merged pending M".

## Screening row
`work_key,title,year,stage=full_text,decision=include|exclude,reason,claim_reason=C16-R4` (one per candidate).

## Search-log line
`{"date","source","query","filters","returned","examined","notes"}`; `notes` starts with `RP-101`.

## State
candidate → verified (merged, unreviewed) → re-reviewed (lead) | candidate → dropped (logged).
