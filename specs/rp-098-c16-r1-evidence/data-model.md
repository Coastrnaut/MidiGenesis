# Data model: Evidence C16-R1 (RP-098)

Reuses `specs/rp-001-evidence-round2/data-model.md` (Reason, Link, Review verdict). Additions for this task:

## Link (merged)
Fields kept from the scout candidate: `work_key, title, authors, year, venue, doi, arxiv, openalex, url, version,
access, locator, finding, entailment, context, limitations, directness, counterevidence, cache_sha256, cache_file,
source_url, verdict_proposed, revision, scout`.
Set or added: `revision: 3`, `merged_from: "scout-music"`, `music_domain: true`,
`verified: {identity, hash_match, locator_read, date}`; a `note` keeps the scout label if directness changes.
Validation: `access == "full_text"`; recomputed sha256 equals `cache_sha256`; `work_key` (and arXiv/DOI) not already
in C16-R1.links.

## Reason C16-R1 (after)
- `links`: 3 counted (unchanged) + BEAT (merged, pending re-review) if verified.
- `contrary`: unchanged (Syncopation and the Score, Theme Transformer, Pop Music Transformer Sec 5.3).
- `argument_note`: <= 4 sentences; names only counted links or merged items; closure reported as
  "counted 3 + merged pending M".

## Screening row
`work_key,title,year,stage=full_text,decision=include|exclude,reason,claim_reason=C16-R1`.

## Search-log line
`{"date","source","query","filters","returned","examined","notes"}` per registry call; `notes` starts with `RP-098`.

## State
candidate → verified (merged, unreviewed) → re-reviewed (lead) | candidate → dropped (logged).
