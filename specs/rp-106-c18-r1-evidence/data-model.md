# Data model: Evidence C18-R1 (RP-106)

Reuses `specs/rp-001-evidence-round2/data-model.md` (Reason, Link, Review verdict). Additions for this task:

## Link (merged from a scout)
Fields kept from the scout candidate as given (identity, `access`, `locator`, `finding`, `entailment`, `context`,
`limitations`, `directness`, `counterevidence`, `cache_sha256`, `cache_file`, `source_url`, `url`, `version`,
`verdict_proposed`, `scout`). Set or added: `revision: 3`, `merged_from: "scout-music"`, `music_domain: true`,
`verified: {identity, hash_match, locator_read, date}`.
Validation: `access == "full_text"`; recomputed sha256 equals `cache_sha256`; `work_key`/DOI absent from both C18-R1
lists before merging; never in both `links` and `contrary`; no worker-written review verdict.

## Reason C18-R1 (after)
- `links`: 4 counted (Kell and Tzanetakis, Flexer 2007, Mandel and Ellis, Nasrullah and Zhao) + verified Flexer and
  Schnitzer 2009 (unreviewed, direct, audio).
- `contrary`: Kim et al. 2006 (unchanged).
- `argument_note`: <= 4 sentences; names only counted or newly merged items; concedes production imprint and
  timbre-only scope.

## Screening row
`work_key,title,year,stage=full_text,decision=include|exclude,reason,claim_reason=C18-R1`.

## Search-log line
`{"date","source","query","filters","returned","examined","notes"}` per registry call, notes start with "RP-106".

## State
candidate → verified (merged, unreviewed) → re-reviewed (lead) | candidate → dropped (logged).
Closure report: "counted 4 + merged pending M".
