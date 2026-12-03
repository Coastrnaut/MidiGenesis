# Data model: Evidence C18-R2 (RP-107)

Reuses `specs/rp-001-evidence-round2/data-model.md` (Reason, Link, Review verdict). Additions for this task:

## Link (merged from a scout)
Fields kept from the scout candidate as given (identity, `access`, `locator`, `finding`, `entailment`, `context`,
`limitations`, `directness`, `counterevidence`, `cache_sha256`, `cache_file`, `source_url`, `url`, `version`,
`verdict_proposed`, `scout`). Set or added: `revision: 3`, `merged_from: "scout-theory"`, `music_domain: true`,
`verified: {identity, hash_match, locator_read, date}`; `directness` set per research.md D3 with the scout's value
noted in `verified` if changed.
Validation: `access == "full_text"`; recomputed sha256 equals `cache_sha256`; `work_key`/DOI absent from both C18-R2
lists before merging; not in both lists; no worker-written review verdict.

## Reason C18-R2 (after)
- `links`: 3 counted (Meredith, Krause et al., Janssen et al.) + verified Savage and Atkinson (direct) and Baker and
  Müllensiefen (indirect), both unreviewed.
- `contrary`: Krause et al., Meredith (unchanged internal limitations).
- `argument_note`: <= 4 sentences; names only counted or newly merged items.

## Screening row / Search-log line
As in the umbrella; `claim_reason=C18-R2`; search-log notes start with "RP-107".

## State
candidate → verified (merged, unreviewed) → re-reviewed (lead) | candidate → dropped (logged).
Closure report: "counted 3 + merged pending M".
