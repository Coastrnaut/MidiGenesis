# Data model: Evidence C15-R4 (RP-097)

Reuses `specs/rp-001-evidence-round2/data-model.md` (Reason, Link, Review verdict). Additions for this task:

## Link (merged, Sci Rep 2025; Ragert only if its own results bear)
Fields kept from the scout candidate: `work_key, title, authors, year, venue, doi, arxiv, openalex, url, version,
access, locator, finding, entailment, context, limitations, directness, counterevidence, cache_sha256, cache_file,
source_url, verdict_proposed, revision, scout`.
Set or added: `revision: 3`, `merged_from: "scout-theory"`, `music_domain: true`,
`verified: {identity, hash_match, locator_read, own_finding, date}`. Sci Rep: `directness: "direct"` (proposed),
`limitations` states the exploratory edge-voice analysis. Ragert (if merged): `directness: "indirect"`.
Validation: `access == "full_text"`; recomputed sha256 equals `cache_sha256`; support from the work's own results;
work not already in C15-R4.

## Reason C15-R4 (after)
- `links`: DeepBach, Fischer, McAdams (counted; 1 direct) + up to 2 merged, uncounted.
- `contrary`: none (absence recorded in `gaps`).
- `argument_note`: <= 4 sentences; collision concession kept; merged items only "(pending re-review)".

## Screening row
`work_key,title,year,stage=full_text,decision=include|exclude,reason,claim_reason=C15-R4`.

## Search-log line
`{"date","source","query","filters","returned","examined","notes"}`; `notes` starts with `RP-097`.

## State
candidate → verified (merged, unreviewed) → re-reviewed (lead) | candidate → dropped (logged).
