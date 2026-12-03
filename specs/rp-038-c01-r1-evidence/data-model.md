# Data model: Evidence C01-R1 (RP-038)

Reuses `specs/rp-001-evidence-round2/data-model.md` (Reason, Link, Review verdict). Additions for this task:

## Contrary item (merged)
Fields kept from the scout candidate: `work_key, title, authors, year, venue, doi, arxiv, openalex, url, version,
access, locator, finding, entailment, bearing, context, limitations, directness, counterevidence, cache_sha256,
cache_file, source_url, target_reason, verdict_proposed, rebuttal_hint, scout`.
Set or added: `revision: 3`, `merged_from: "scout-contra"`, `verified: {identity, hash_match, locator_read, date}`.
Validation: `access == "full_text"`; recomputed sha256 equals `cache_sha256`; `work_key` not already in
C01-R1.contrary.

## Reason C01-R1 (after)
- `links`: unchanged (3 counted, 1 direct).
- `contrary`: Text2midi + NotaGen (if verified).
- `argument_note`: <= 4 sentences; names only counted links or contrary items.

## Screening row
`work_key,title,year,stage=full_text,decision=include|exclude,reason,claim_reason=C01-R1`.

## Search-log line
`{"date","source","query","filters","returned","examined","notes"}` per registry call.

## State
candidate → verified (merged, unreviewed) → re-reviewed (lead) | candidate → dropped (logged).
