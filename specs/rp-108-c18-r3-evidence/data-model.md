# Data model: Evidence C18-R3 (RP-108)

Reuses `specs/rp-001-evidence-round2/data-model.md` (Reason, Link, Review verdict). Additions for this task:

## Link or contrary item (merged from a scout)
Fields kept from the scout candidate as given (identity, `access`, `locator`, `finding`, `entailment` or `bearing`,
`context`, `limitations`, `directness`, `counterevidence`, `cache_sha256`, `cache_file`, `source_url`, `url`,
`version`, `verdict_proposed`, `target_reason`, `rebuttal_hint`, `scout`). Set or added: `revision: 3`,
`merged_from: "scout-theory" | "scout-contra"`, `music_domain: true`, `verified: {identity, hash_match, locator_read,
date}`; for Vall et al. `also_offered_by: "scout-theory"`.
Validation: `access == "full_text"`; recomputed sha256 equals `cache_sha256`; `work_key`/DOI absent from both C18-R3
lists before merging; a newly merged work is never in both lists; no worker-written review verdict.

## Reason C18-R3 (after)
- `links`: 3 counted (Neto et al. 2024, Bittner et al., Neto et al. 2025) + verified Schweiger et al. (indirect,
  unreviewed).
- `contrary`: Neto et al. 2025 (two entries), Kell and Tzanetakis (unchanged) + verified Vall et al. (unreviewed).
- `argument_note`: <= 4 sentences; names only counted or newly merged items.

## Screening row / Search-log line
As in the umbrella; one row per distinct work (2), `claim_reason=C18-R3`; search-log notes start with "RP-108".

## State
candidate → verified (merged, unreviewed) → re-reviewed (lead) | candidate → dropped (logged).
Closure report: "counted 3 + merged pending M".
