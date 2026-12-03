# Data model: Evidence C18-R4 (RP-109)

Reuses `specs/rp-001-evidence-round2/data-model.md` (Reason, Link, Review verdict). Additions for this task:

## Link (merged from a scout)
Fields kept from the scout candidate as given (identity, `access`, `locator`, `finding`, `entailment`, `context`,
`limitations`, `directness`, `counterevidence`, `cache_sha256`, `cache_file`, `source_url`, `url`, `version`,
`verdict_proposed`, `scout`). Set or added: `revision: 3`, `merged_from: "scout-music"`, `music_domain: true`,
`verified: {identity, hash_match, locator_read, date}`; for Choi et al., published identifiers only if verified
(research.md D4).
Validation: `access == "full_text"`; recomputed sha256 equals `cache_sha256`; `work_key`/DOI/arXiv ID absent from
both C18-R4 lists before merging; not in both lists; no worker-written review verdict.

## Reason C18-R4 (after)
- `links`: 3 counted (Yin et al., SSIMuse, Batlle-Roca et al.; all direct) + verified Choi et al. (direct) and Sturm
  and Maruri-Aguilar (indirect), both unreviewed.
- `contrary`: SSIMuse, Batlle-Roca et al. (unchanged internal limitations).
- `argument_note`: <= 4 sentences; names only counted or newly merged items.

## Screening row / Search-log line
As in the umbrella; `claim_reason=C18-R4`; search-log notes start with "RP-109".

## State
candidate → verified (merged, unreviewed) → re-reviewed (lead) | candidate → dropped (logged).
Closure report: "counted 3 + merged pending M".
