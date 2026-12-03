# Data model: Evidence C16-R2 (RP-099)

Reuses `specs/rp-001-evidence-round2/data-model.md` (Reason, Link, Review verdict). Additions for this task:

## Link (merged)
Fields kept from the scout candidate: `work_key, title, authors, year, venue, doi, arxiv, openalex, url, version,
access, locator, finding, entailment, context, limitations, directness, counterevidence, cache_sha256, cache_file,
source_url, verdict_proposed, revision, scout`.
Set or added: `revision: 3`, `merged_from: "scout-music"`, `music_domain: true`, `verdict_proposed` set to
"supports" or "partial" by the verdict rule (research.md R3), `verified: {identity, hash_match, locator_read, date}`.
Validation: `access == "full_text"`; recomputed sha256 equals `cache_sha256`; work not already in C16-R2 (the 2019
Makris paper, doi:10.1007/s00521-018-3708-6, is a different work).

## Link (found by the closure search, if any)
Same link schema as the umbrella; `revision: 3`, `found_by: "RP-099"` instead of `merged_from`, `music_domain`,
`verified`; uncounted until re-review like a merged link.

## Reason C16-R2 (after)
- `links`: 2 counted + 2 partial (unchanged) + Makris 2022 (merged, pending re-review) if verified.
- `contrary`: unchanged (MuseGAN, Makris 2019, JukeDrummer Sec 7).
- `argument_note`: <= 4 sentences; closure reported as "counted 2 + merged pending M".
- `no_direct_search` (optional): one-line string, only when no direct supporting link is merged.
- `revised_text`: unchanged.

## Screening row
`work_key,title,year,stage=full_text|abstract|title,decision=include|exclude,reason,claim_reason=C16-R2`.

## Search-log line
`{"date","source","query","filters","returned","examined","notes"}`; `notes` starts with `RP-099`.

## State
candidate → verified (merged, unreviewed) → re-reviewed (lead) | candidate → dropped (logged) → closure search.
