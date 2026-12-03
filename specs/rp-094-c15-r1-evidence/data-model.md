# Data model: Evidence C15-R1 (RP-094)

Reuses `specs/rp-001-evidence-round2/data-model.md` (Reason, Link, Review verdict). Additions for this task:

## Link (merged, MPB and Classical NCT)
Fields kept from the scout candidate (full schema): `work_key, title, authors, year, venue, doi, openalex, url,
access, locator, finding, entailment, context, limitations, counterevidence, directness, cache_file, cache_sha256,
source_url, verdict_proposed, scout` and any other field the candidate carries; registry values fill `openalex`.
Set or added: `revision: 3`, `merged_from: "scout-theory"`, `music_domain: true`, `directness: "indirect"` with the
scout label kept in a note, `verified: {identity, hash_match, locator_read, date}`.
Validation: `access == "full_text"`; recomputed sha256 equals `cache_sha256`; `work_key` not already in C15-R1.

## Contrary item (merged, Reed)
Contrary schema kept (`bearing` required); the candidate has no `limitations` field, so one read from the text is
added; `revision: 3`,
`merged_from: "scout-theory"`, `music_domain: true`.

## Reason C15-R1 (after)
- `links`: 4 existing (3 counted: Yeh, Choi direct; Dai indirect; Genchel uncounted) + up to 2 merged, uncounted.
- `contrary`: Yeh, MuseGAN, Genchel + Reed (if verified).
- `argument_note`: <= 4 sentences; entailment from counted links; merged items only "(pending re-review)".

## Screening row
`work_key,title,year,stage=full_text,decision=include|exclude,reason,claim_reason=C15-R1`.

## Search-log line
`{"date","source","query","filters","returned","examined","notes"}` per registry call; `notes` starts with `RP-094`.

## State
candidate → verified (merged, unreviewed) → re-reviewed (lead) | candidate → dropped (logged).
