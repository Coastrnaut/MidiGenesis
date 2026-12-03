# Data model: Evidence C05-R1

Base schema: `specs/rp-001-evidence-round2/data-model.md` (reason, link, review, ledger task). This feature adds:

- **Merged link / contrary entry**: all candidate fields kept verbatim (work_key, title, authors, year, venue, doi,
  arxiv, openalex, url, version, access, locator, finding, entailment, context, limitations, directness,
  counterevidence, cache_sha256, cache_file, source_url, verdict_proposed, scout, target_reason, rebuttal_hint where
  present) plus `revision: 3` and `merged_from: "scout-hci" | "scout-contra"`. If the worker's own check changes a
  field (e.g. locator page), the corrected value replaces it and the change is noted in `limitations`.
- **Screening row** (`screening-C05.csv`): `work_key,title,year,stage,decision,reason,claim_reason` with stage
  `full_text`, claim_reason `C05-R1`; reasons name the failed check or the "why" test.
- **Search-log line** (`search-log-C05.jsonl`): `{date, source, query, filters, returned, examined, notes}` for each
  identity lookup.
- **wording_log entry** (claim level): string "2026-12-03 RP-054: propose ..." for the C05-R1 clause.

State: candidate → verified → merged (unreviewed) → counted or rejected by the lead's re-review; candidate → dropped
(logged).
