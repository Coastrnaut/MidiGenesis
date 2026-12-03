# Data model: Evidence C11-R1 (RP-078)

Reuses `specs/rp-001-evidence-round2/data-model.md` (Reason, Link, Review verdict). Additions for this task:

## Supporting link (merged)
Fields kept from the scout candidate: `work_key, title, authors, year, venue, doi, arxiv, openalex, url, version,
access, locator, finding, entailment, context, limitations, directness, counterevidence, cache_sha256, cache_file,
source_url, verdict_proposed, revision, scout`.
Set or added: `revision: 3`, `merged_from: "scout-llm"`, `music_domain: false`, `directness_scout` (only if changed),
`verified: {identity, hash_match, locator_read, date, by: "RP-078"}`.
Validation: `access == "full_text"`; recomputed sha256 equals `cache_sha256`; `work_key` not already in C11-R1.links.

## Contrary item (merged)
Fields kept from the candidate (incl. `bearing, target_reason, rebuttal_hint`); added `revision: 3`,
`merged_from: "scout-contra"`, `music_domain: false`, `verified`.

## Reason C11-R1 (after)
- `links`: HELM, Biderman, Kapoor (uncounted), OLMES, + HAL, + Zhu (if verified; counted only after re-review).
- `contrary`: Sclar, Tam, Mizrahi, OLMES, + Cai (if verified).
- `argument_note`: <= 4 sentences; names only counted links or merged items; `argument_note_revision` raised to 4.

## Screening row
`work_key,title,year,stage=full_text,decision=include|exclude,reason,claim_reason=C11-R1` (reason text starts `RP-078:`).

## Search-log line
`{"date","source","query","filters","returned","examined","notes","rp":"RP-078"}` per registry call.

## State
candidate → verified (merged, unreviewed) → re-reviewed (lead) | candidate → dropped (logged).
