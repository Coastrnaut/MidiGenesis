# Data model: Evidence C16-R3 (RP-100)

Reuses `specs/rp-001-evidence-round2/data-model.md` (Reason, Link, Review verdict). Additions for this task:

## Link (merged: Nelias 2022)
Fields kept from the scout candidate: `work_key, title, authors, year, venue, doi, arxiv, openalex, url, version,
access, locator, finding, entailment, context, limitations, directness, counterevidence, cache_sha256, cache_file,
source_url, verdict_proposed, revision, scout`.
Set or added: `revision: 3`, `merged_from: "scout-theory"`, `music_domain: true`,
`verified: {identity, hash_match, locator_read, date}`; `note` keeps the scout label if directness changes.

## Contrary item (merged: Datseris 2019, Senn 2016)
Same kept fields plus `bearing`; empty `entailment`/`bearing`/`limitations` filled from the text read.
Datseris: `merged_from: "scout-theory"`. Senn: `merged_from: "scout-contra"`, `note` naming scout-theory as duplicate
source and both cache files.
Validation (all): `access == "full_text"`; recomputed sha256 equals `cache_sha256`; work not already in C16-R3.

## Reason C16-R3 (after)
- `links`: 3 counted (unchanged) + Nelias (pending re-review).
- `contrary`: Cancino-Chacón Sec 3.1.1 + Datseris + Senn.
- `argument_note`: <= 4 sentences; closure "counted 3 + merged pending M".

## Screening row
`work_key,title,year,stage=full_text,decision=include|exclude,reason,claim_reason=C16-R3` (one per work).

## Search-log line
`{"date","source","query","filters","returned","examined","notes"}`; `notes` starts with `RP-100`.

## State
candidate → verified (merged, unreviewed) → re-reviewed (lead) | candidate → dropped (logged).
